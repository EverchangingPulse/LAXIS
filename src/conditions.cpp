#include "lisp.hpp"
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"
#include <exception>
#include <algorithm>
#include <unordered_set>

namespace lisp {
namespace {
constexpr std::size_t tail_limit = 32;
constexpr std::size_t trace_limit = 192;

template<class T> class DynamicBinding {
    T*& slot_;
    T* previous_;
public:
    DynamicBinding(T*& slot, T* value) : slot_(slot), previous_(slot) { slot_ = value; }
    ~DynamicBinding() { slot_ = previous_; }
    DynamicBinding(const DynamicBinding&) = delete;
    DynamicBinding& operator=(const DynamicBinding&) = delete;
};

bool tagged(const Value& value, std::string_view tag) {
    auto name = std::get_if<Symbol>(&value.data);
    return name && name->name() == tag;
}
bool nil(const Value& value) { return std::holds_alternative<Nil>(value.data); }
std::string type_name(std::string name) {
    if (name.starts_with(":")) name.erase(0, 1);
    return name;
}
bool condition_value(const Value& value) {
    if (!std::holds_alternative<Pair>(value.data) || !tagged(car(value), "%condition") || !is_list(value)) return false;
    auto fields = list(value);
    return fields.size() == 6 && std::holds_alternative<Symbol>(fields[1].data) &&
        std::holds_alternative<Text>(fields[2].data) && is_list(fields[5]);
}
List condition_fields(const Value& value) {
    if (!condition_value(value)) throw Error("expected condition");
    return list(value);
}
std::string text_value(const Value& value) {
    if (auto text = std::get_if<Text>(&value.data)) return *text->storage;
    throw Error("expected text");
}
void count(const List& args, std::size_t expected) {
    if (args.size() != expected) throw Error("incorrect argument count");
}
Value make_condition(const Value& type, const Value& message, const Value& data, const Value& cause) {
    symbol(type);
    text_value(message);
    if (!nil(cause) && !condition_value(cause)) throw Error("expected condition or nil cause");
    return List{Symbol{"%condition"}, type, message, data, cause, Nil{}};
}
using native_pair::ConditionCall;
template<ConditionCall Call, class Arguments>
Value condition_operation(const Arguments& args) {
    if constexpr (Call==ConditionCall::Make) {
        if (args.size()<2 || args.size()>4) throw Error("condition requires type, message, optional data and cause");
        return make_condition(args[0],args[1],args.size()>2?args[2]:Value(Nil{}),args.size()>3?args[3]:Value(Nil{}));
    } else if constexpr (Call==ConditionCall::ExInfo) {
        if (args.size()<2 || args.size()>3) throw Error("ex-info requires message, data and optional cause");
        return make_condition(Symbol{":exception-info"},args[0],args[1],args.size()==3?args[2]:Value(Nil{}));
    } else {
        if (args.size()!=1) throw Error("incorrect argument count");
        if constexpr (Call==ConditionCall::Predicate) return condition_value(args[0]);
        else if constexpr (Call==ConditionCall::Type) return condition_fields(args[0])[1];
        else if constexpr (Call==ConditionCall::Message) return condition_fields(args[0])[2];
        else if constexpr (Call==ConditionCall::Data) return condition_fields(args[0])[3];
        else if constexpr (Call==ConditionCall::Trace) return condition_fields(args[0])[5];
        else {
            static_assert(Call==ConditionCall::Cause);
            return condition_fields(args[0])[4];
        }
    }
}
struct ConditionOperands {
    std::span<const Value* const> values;
    std::size_t size() const { return values.size(); }
    const Value& operator[](std::size_t index) const { return *values[index]; }
};
bool matches(const std::string& requested, const Value& condition) {
    auto actual = type_name(symbol(condition_fields(condition)[1]));
    auto name = type_name(requested);
    return name == actual || name == "condition" || name == "default" ||
        (name == "error" && actual != "condition" && actual != "warning") ||
        (name == "arithmetic-error" && actual == "division-by-zero") ||
        (name == "runtime-error" && (actual == "unbound-symbol" || actual == "type-error" || actual == "arity-error" || actual == "assertion-error" || actual == "division-by-zero" || actual == "arithmetic-error" || actual == "host-exception"));
}
List origin_fields(const std::shared_ptr<const SourceOrigin>& origin) {
    if (!origin) return List{std::string("<unknown>"), std::int64_t(0), std::int64_t(0)};
    return List{origin->source, std::int64_t(origin->line), std::int64_t(origin->column)};
}
std::string display_location(const List& row, std::size_t index) {
    if (row.size() <= index + 2) return "<unknown>";
    auto source = std::get_if<Text>(&row[index].data);
    auto line = std::get_if<std::int64_t>(&row[index + 1].data);
    auto column = std::get_if<std::int64_t>(&row[index + 2].data);
    if (!source || !line || !column) return "<unknown>";
    if (!*line) return *source->storage;
    return *source->storage + ":" + std::to_string(*line) + ":" + std::to_string(*column);
}
std::string format_condition(const Value& condition) {
    auto fields = condition_fields(condition);
    std::string result = symbol(fields[1]) + ": " + text_value(fields[2]);
    for (unsigned depth = 0; depth < 8; ++depth) {
        if (!nil(fields[3])) {
            auto data = repr(fields[3]);
            if (data.size() > 4096) data = data.substr(0, 4096) + "...";
            result += "\nData: " + data;
        }
        auto frames = list(fields[5]);
        if (!frames.empty()) result += "\nLisp stack trace (innermost first):";
        for (const auto& frame : frames) {
            if (!is_list(frame)) continue;
            auto row = list(frame);
            if (row.size() != 8 || !std::holds_alternative<Text>(row[0].data) ||
                !std::holds_alternative<Text>(row[4].data)) continue;
            result += "\n  at " + text_value(row[0]) + " (" + display_location(row, 1) + ")";
            auto kind = text_value(row[4]);
            if (kind != "call") result += " [" + kind + "]";
            if (display_location(row, 5) != "<unknown>") result += " defined at " + display_location(row, 5);
        }
        if (nil(fields[4]) || !condition_value(fields[4])) break;
        fields = condition_fields(fields[4]);
        result += "\nCaused by: " + symbol(fields[1]) + ": " + text_value(fields[2]);
    }
    return result;
}
struct ErrorEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
struct CatchClause {
    std::string type;
    std::string binding;
    List body;
};
}

template<native_pair::ConditionCall Call>
Value native_pair::ConditionEntry<Call>::operator()(Runtime&, Environment&, const List& args) const {
    return condition_operation<Call>(args);
}
template<> Value native_pair::RuntimeObservationEntry<native_pair::RuntimeObservation::StackTrace>::operator()(
    Runtime& rt,Environment&,const List& args) const {
    if (args.empty()) return NativePairTraceAccess::capture_stack_trace(rt);
    count(args, 1);
    return condition_fields(args[0])[5];
}
Value native_pair::native_condition_call(ConditionCall call,std::span<const Value* const> args) {
    const ConditionOperands operands{args};
    switch (call) {
        case ConditionCall::Make: return condition_operation<ConditionCall::Make>(operands);
        case ConditionCall::ExInfo: return condition_operation<ConditionCall::ExInfo>(operands);
        case ConditionCall::Predicate: return condition_operation<ConditionCall::Predicate>(operands);
        case ConditionCall::Type: return condition_operation<ConditionCall::Type>(operands);
        case ConditionCall::Message: return condition_operation<ConditionCall::Message>(operands);
        case ConditionCall::Data: return condition_operation<ConditionCall::Data>(operands);
        case ConditionCall::Cause: return condition_operation<ConditionCall::Cause>(operands);
        case ConditionCall::Trace: return condition_operation<ConditionCall::Trace>(operands);
        case ConditionCall::Count: break;
    }
    throw Error("invalid native condition operation");
}

ConditionError::ConditionError(Value condition, const Runtime* owner)
    : Error(format_condition(condition)), condition_(std::move(condition)), owner_(owner) {}

Runtime::TraceScope::TraceScope(Runtime& runtime)
    : runtime_(runtime), previous_(runtime.trace_) { runtime_.trace_ = this; }
Runtime::TraceScope::~TraceScope() { runtime_.trace_ = previous_; }
void Runtime::TraceScope::expression(const Value& form) {
    expression_.name.clear();
    if (auto name = std::get_if<Symbol>(&form.data)) expression_.name = name->name();
    else if (std::holds_alternative<Pair>(form.data)) {
        auto head = car(form);
        if (auto name = std::get_if<Symbol>(&head.data)) expression_.name = name->name();
    }
    if (expression_.name.empty()) expression_.name = "<expression>";
    expression_.origin = form.origin;
    expression_.kind = "expression";
}
void Runtime::TraceScope::enter(const Function& function, const Value& call) {
    if (!function_.name.empty()) {
        function_.kind = "tail-call";
        if (tail_.size() < tail_limit) tail_.push_back(std::move(function_));
        else { tail_[omitted_ % tail_limit] = std::move(function_); ++omitted_; }
    }
    auto name = function.debug_name;
    if (name.empty() && std::holds_alternative<Pair>(call.data)) {
        auto head = car(call);
        if (auto id = std::get_if<Symbol>(&head.data)) name = id->name();
    }
    function_ = TraceFrame{name.empty() ? "<lambda>" : name,
        call.origin ? call.origin : expression_.origin, function.definition_origin, "call"};
}
void Runtime::TraceScope::repeat_identical_tail(const Function& function, const Value& call,
                                                std::size_t count) {
    // At 33 identical transitions the ring cannot still contain older call sites.
    // Mark the rest omitted without rebuilding already-identical frames.
    const auto replay=std::min(count,tail_limit+1);
    for (std::size_t i=0;i<replay;++i) enter(function,call);
    omitted_+=count-replay;
}
void Runtime::TraceScope::replay_binary_tail(const Function& function,const Value& first,
                                              const Value& second,std::uint64_t history,std::size_t count) {
    static_assert(tail_limit+1<=64);
    const auto replay=std::min(count,tail_limit+1);
    for (auto i=replay;i!=0;--i) enter(function,((history>>(i-1))&1) ? second : first);
    // The replay fills the complete live tail ring. Preserve both the
    // previously discarded count and the chronological order of its survivors.
    const auto skipped=count-replay;
    const auto shift=skipped%tail_limit;
    if (shift) std::rotate(tail_.begin(),tail_.end()-shift,tail_.end());
    omitted_+=skipped;
}
Value Runtime::capture_trace() const {
    List result;
    auto add = [&](const TraceFrame& frame) {
        if (frame.name.empty() || result.size() >= trace_limit) return;
        auto at = origin_fields(frame.origin);
        auto def = origin_fields(frame.definition);
        result.emplace_back(List{frame.name, at[0], at[1], at[2], frame.kind, def[0], def[1], def[2]});
    };
    for (auto scope = trace_; scope && result.size() < trace_limit; scope = scope->previous_) {
        add(scope->expression_);
        add(scope->function_);
        for (std::size_t i = 0; i < scope->tail_.size() && result.size() < trace_limit; ++i) {
            auto index = (scope->omitted_ + scope->tail_.size() - 1 - i) % scope->tail_.size();
            add(scope->tail_[index]);
        }
        if (scope->omitted_) add(TraceFrame{std::to_string(scope->omitted_) + " earlier tail calls omitted", {}, {}, "truncated"});
    }
    if (result.size() == trace_limit) {
        result.pop_back();
        add(TraceFrame{"older frames omitted", {}, {}, "truncated"});
    }
    return result;
}
Value Runtime::trace_condition(const Value& condition, bool append) const {
    auto fields = condition_fields(condition);
    if (nil(fields[5])) fields[5] = capture_trace();
    else if (append) {
        auto frames = list(fields[5]);
        auto outer = list(capture_trace());
        frames.insert(frames.end(), outer.begin(), outer.end());
        fields[5] = std::move(frames);
    }
    if (debug_trace_) {
        auto frames = list(fields[5]);
        bool has_branch = false;
        for (const auto& frame : frames) {
            if (!is_list(frame)) continue;
            auto row = list(frame);
            if (row.size() > 4 && row[0] == Value(std::string("<bytecode branch>")) && row[4] == Value(std::string("branch"))) {
                has_branch = true;
                break;
            }
        }
        if (!has_branch) {
            bool added = false;
            for (auto context = debug_trace_; context && frames.size() < trace_limit; context = context->previous) {
                if (*context->next_instruction == 0) continue;
                auto origin = context->lookup(context->ranges, *context->next_instruction - 1);
                if (!origin) continue;
                auto at = origin_fields(origin);
                frames.emplace_back(List{std::string("<bytecode branch>"), at[0], at[1], at[2], std::string("branch"), std::string("<unknown>"), std::int64_t(0), std::int64_t(0)});
                added = true;
            }
            if (added) fields[5] = std::move(frames);
        }
    }
    return fields;
}
namespace {
template<class Group,class Dispatch>
void notify_condition_walk(Group*& active,const Value& condition,Dispatch dispatch) {
    for (auto group=active;group;group=group->previous) {
        DynamicBinding<Group> hide(active,group->previous);
        for (const auto& [type,handler]:group->bindings)
            if (matches(type,condition)) dispatch(handler,condition);
    }
}
Value error_condition(const Value& value) {
    return condition_value(value) ? value : make_condition(Symbol{":error"},value,Nil{},Nil{});
}
}
void Runtime::notify_condition(const Value& condition, Environment& env) {
    notify_condition_walk(handlers_,condition,[&](const Value& handler,const Value& payload) {
        invoke(handler,List{payload},env);
    });
}
Value native_pair::SignalEntry::operator()(Runtime& rt,Environment& env,const List& a) const {
    count(a,1);
    rt.notify_condition(rt.trace_condition(a[0]),env);
    return Nil{};
}
Value native_pair::SignalEntry::warning_then(Runtime& rt,Environment& env,const Value& message,std::int64_t tail) {
    // Constructing and dispatching a warning is real; no handler receives a
    // synthetic origin/trace because this native slice declines active groups.
    if (rt.handlers_) throw Error("native signal requires no active condition handlers");
    if (rt.has_transformers_) {
        const auto fn=rt.lookup_transformer("do",env);
        if (fn && !fn->symbol_macro) throw Error("native signal requires unshadowed do syntax");
    }
    if (!canonical_signal(env)) throw Error("compiled signal requires canonical signal binding");
    if (!canonical_condition_call(env,ConditionCall::Make)) throw Error("compiled signal requires canonical condition binding");
    auto warning=ConditionEntry<ConditionCall::Make>{}(rt,env,List{Symbol{":warning"},message});
    SignalEntry{}(rt,env,List{std::move(warning)});
    return tail;
}
void Runtime::raise_condition(const Value& condition, Environment& env) {
    auto traced = trace_condition(condition);
    notify_condition(traced, env);
    throw ConditionError(std::move(traced), this);
}
void Runtime::raise_runtime_error(const std::exception& failure, Environment& env) {
    if (auto typed = dynamic_cast<const TypedError*>(&failure))
        raise_condition(make_condition(Symbol{typed->type()}, std::string(failure.what()), typed->data(), Nil{}), env);
    auto type = dynamic_cast<const Error*>(&failure) ? ":runtime-error" : ":host-exception";
    raise_condition(make_condition(Symbol{type}, std::string(failure.what()), Nil{}, Nil{}), env);
}

struct ThrowEntry {
    Value operator()(Runtime& rt,Environment& env,const List& a) const {
        count(a,1);
        NativePairTraceAccess::raise_from_throw(rt,env,a[0]);
    }
};
void NativePairTraceAccess::raise_from_throw(Runtime& rt,Environment& env,const Value& value) {
    rt.raise_condition(value,env);
}
[[noreturn]] void native_pair::rethrow_cleanup_condition(Runtime& runtime,const ConditionError& cleanup_failure,
                                                        const std::exception_ptr& pending) {
    if (pending) {
        try { std::rethrow_exception(pending); }
        catch (const ConditionError& original) {
            auto fields=condition_fields(cleanup_failure.condition());
            if (nil(fields[4])) {
                fields[4]=original.condition();
                throw ConditionError(std::move(fields),&runtime);
            }
        } catch (...) {}
    }
    throw;
}
bool NativePairTraceAccess::matches_compiled_condition(const std::string& type,const Value& condition) {
    return matches(type,condition);
}

Value Runtime::eval_try(const List& forms, Environment& env, bool handler_case) {
    if (forms.size() < 2) throw Error("try requires a body");
    List body, cleanup;
    std::vector<CatchClause> catches;
    bool clauses_started = false, finally_seen = false;
    for (std::size_t i = 1; i < forms.size(); ++i) {
        bool clause = handler_case && i > 1;
        if (!handler_case && std::holds_alternative<Pair>(forms[i].data)) {
            auto head = car(forms[i]);
            clause = tagged(head, "catch") || tagged(head, "finally");
        }
        if (!clause) {
            if (clauses_started) throw Error("try body must precede catch and finally");
            body.push_back(forms[i]);
            continue;
        }
        if (finally_seen) throw Error("finally must be last");
        clauses_started = true;
        auto parts = list(forms[i]);
        if (!handler_case && !parts.empty() && tagged(parts[0], "finally")) {
            if (parts.size() < 2) throw Error("finally requires a body");
            cleanup.assign(parts.begin() + 1, parts.end());
            finally_seen = true;
            continue;
        }
        auto offset = handler_case ? 0u : 1u;
        if (parts.size() < offset + 3) throw Error("invalid catch clause");
        auto type = symbol(parts[offset]);
        std::string binding;
        if (handler_case) {
            auto params = list(parts[offset + 1]);
            if (params.size() > 1) throw Error("handler-case accepts zero or one condition parameter");
            if (!params.empty()) binding = symbol(params[0]);
        } else binding = symbol(parts[offset + 1]);
        catches.push_back({type, binding, List(parts.begin() + offset + 2, parts.end())});
    }
    if (body.empty()) throw Error("try requires a body");
    Value result;
    std::exception_ptr pending;
    try {
        try {
            result = sequence(body, 0, env);
        } catch (const ConditionError& failure) {
            bool handled = false;
            for (const auto& clause : catches) {
                if (!matches(clause.type, failure.condition())) continue;
                ScopeChain scopes(*this);
                auto& local = scopes.push(&env);
                if (!clause.binding.empty()) local.define(clause.binding, failure.condition());
                result = sequence(clause.body, 0, local);
                handled = true;
                break;
            }
            if (!handled) throw;
        }
    } catch (...) { pending = std::current_exception(); }
    try { sequence(cleanup, 0, env); }
    catch (const ConditionError& cleanup_failure) {
        native_pair::rethrow_cleanup_condition(*this,cleanup_failure,pending);
    }
    if (pending) std::rethrow_exception(pending);
    return result;
}
Value Runtime::eval_handler_bind(const List& forms, Environment& env) {
    if (forms.size() < 3) throw Error("handler-bind requires bindings and body");
    HandlerGroup group{handlers_, {}};
    for (const auto& binding : list(forms[1])) {
        auto parts = list(binding);
        count(parts, 2);
        auto name = symbol(parts[0]);
        auto handler = eval(parts[1], env);
        if (!std::holds_alternative<std::shared_ptr<Function>>(handler.data)) throw Error("expected handler function");
        group.bindings.emplace_back(name, std::move(handler));
    }
    DynamicBinding<HandlerGroup> active(handlers_, &group);
    return sequence(forms, 2, env);
}
namespace {
void validate_restart_clauses(const List& clauses) {
    std::unordered_set<std::string> names;
    for (const auto& clause : clauses) {
        auto parts = list(clause);
        if (parts.size() < 3) throw Error("invalid restart clause");
        if (!names.insert(type_name(symbol(parts[0]))).second) throw Error("duplicate restart");
        std::unordered_set<std::string> params;
        for (const auto& parameter : list(parts[1]))
            if (!params.insert(symbol(parameter)).second) throw Error("duplicate restart parameter");
    }
}
template<class Transfer,class Group,class Frames,class Body,class Clause>
Value run_restart_case(Group*& current,Group group,Frames& frames,Environment& env,
                       Body body,Clause clause) {
    validate_restart_clauses(group.clauses);
    std::optional<Transfer> selected;
    {
        DynamicBinding<Group> active(current,&group);
        try { return body(); }
        catch (const Transfer& transfer) {
            if (transfer.target!=&group) throw;
            selected=transfer;
        }
    }
    const auto parts=list(group.clauses[selected->index]);
    const auto params=list(parts[1]);
    auto& local=frames.push(&env);
    for (std::size_t i=0;i<params.size();++i)
        local.define(symbol(params[i]),selected->args[i]);
    return clause(parts,local);
}
struct InvokeRestartEntry {
    Value operator()(Runtime& rt,Environment&,const List& args) const {
        NativePairTraceAccess::invoke_restart(rt,args);
    }
};
struct ComputeRestartsEntry {
    Value operator()(Runtime& rt,Environment&,const List& args) const {
        count(args,0);
        return NativePairTraceAccess::compute_restarts(rt);
    }
};
struct FindRestartEntry {
    Value operator()(Runtime& rt,Environment&,const List& args) const {
        count(args,1);
        return NativePairTraceAccess::find_restart(rt,args[0]);
    }
};
template<class Entry>
const Function* canonical_condition_entry(const Environment& root,const char* name) {
    const auto at=root.bindings.find(name);
    if (at==root.bindings.end()) return nullptr;
    const auto* binding=std::get_if<std::shared_ptr<Function>>(&at->second.data);
    if (!binding || !*binding) return nullptr;
    const auto& fn=**binding;
    if (fn.debug_name!=name || !fn.native.target<Entry>() ||
        !fn.body.empty() || fn.replacement || fn.macro || fn.operative || fn.symbol_macro || fn.generic ||
        fn.evaluates_code || fn.evaluates_in_closure || fn.applies_function || fn.calls_function)
        return nullptr;
    return &fn;
}
}
bool native_pair::canonical_throw(const Environment& env) {
    return canonical_condition_entry<ThrowEntry>(env,"throw")!=nullptr;
}
Value NativePairTraceAccess::compute_restarts(const Runtime& rt) {
    List result;
    for (auto group=rt.restarts_;group;group=group->previous)
        for (const auto& clause:group->clauses) result.push_back(car(clause));
    return result;
}
Value NativePairTraceAccess::find_restart(const Runtime& rt,const Value& target) {
    const auto name=type_name(symbol(target));
    for (auto group=rt.restarts_;group;group=group->previous)
        for (const auto& clause:group->clauses)
            if (type_name(symbol(car(clause)))==name) return car(clause);
    return Nil{};
}
Value NativePairTraceAccess::inspect_restart(Runtime& rt,Environment& env,const Value& form) {
    // The origin decoder has checked that this is a single literal clause and
    // either a parameterless query or a find query with a quoted name.
    const auto fields=list(form);
    const auto query=list(fields[1]);
    const bool find=query.size()==2;
    const bool canonical=find ? canonical_condition_entry<FindRestartEntry>(env,"find-restart")!=nullptr
                              : canonical_condition_entry<ComputeRestartsEntry>(env,"compute-restarts")!=nullptr;
    if (!canonical || has_call_transformer(rt,env,form))
        throw Error("compiled restart inspection requires canonical scope and query");
    Runtime::RestartGroup group{rt.restarts_,List{fields[2]}};
    validate_restart_clauses(group.clauses);
    DynamicBinding<Runtime::RestartGroup> active(rt.restarts_,&group);
    return find ? find_restart(rt,list(query[1])[1]) : compute_restarts(rt);
}
void NativePairTraceAccess::invoke_restart(Runtime& rt,const List& a) {
    if (a.empty()) throw Error("invoke-restart requires a name");
    auto name = type_name(symbol(a[0]));
    for (auto group = rt.restarts_; group; group = group->previous) {
        for (std::size_t i = 0; i < group->clauses.size(); ++i) {
            auto parts = list(group->clauses[i]);
            if (type_name(symbol(parts[0])) != name) continue;
            auto params = list(parts[1]);
            if (params.size() != a.size() - 1) throw Error("incorrect restart argument count");
            throw Runtime::RestartTransfer{group, i, List(a.begin() + 1, a.end())};
        }
    }
    throw Error("no active restart: " + name);
}
Value NativePairTraceAccess::transfer_restart(Runtime& rt,Environment& env,const Value& form) {
    if (rt.handlers_ || !canonical_condition_entry<InvokeRestartEntry>(env,"invoke-restart")
        || has_call_transformer(rt,env,form)) {
        // Already owned by this runtime: propagating a native refusal must not
        // dispatch a Lisp handler indirectly.
        throw ConditionError(rt.trace_condition(make_condition(
            Symbol{":runtime-error"},std::string("compiled restart transfer requires canonical scope and no active handlers"),
            Nil{},Nil{})),&rt);
    }
    const auto fields=list(form);
    const auto invocation=list(fields[1]);
    const auto name=list(invocation[1])[1];
    Runtime::ScopeChain frames(rt);
    return run_restart_case<Runtime::RestartTransfer>(rt.restarts_,Runtime::RestartGroup{rt.restarts_,List{fields[2]}},
        frames,env,[&]() -> Value { return InvokeRestartEntry{}(rt,env,List{name,invocation[2]}); },
        [](const List& parts, Environment& local) { return local.get(symbol(parts[2])); });
}
Value NativePairTraceAccess::run_literal_handler_restart(Runtime& rt,Environment& env,const Value& form) {
    require_native_context(rt);
    const auto seq=list(form);
    const auto entry=list(car(seq[1]));
    const auto closure=list(entry[1]);
    const auto scope=list(seq[2]);
    const auto error=list(scope[1]);
    const auto call=list(closure[2]);
    const auto* raise=canonical_literal_error(env);
    const auto* transfer=canonical_condition_entry<InvokeRestartEntry>(env,"invoke-restart");
    const bool project_trace=std::holds_alternative<Pair>(call[2].data);
    if (project_trace && (!native_pair::canonical_condition_call(env,native_pair::ConditionCall::Trace)
                          || has_call_transformer(rt,env,call[2])))
        throw_native_macro_refusal(rt);
    if (rt.handlers_ || !raise || !transfer)
        throw_native_macro_refusal(rt);
    for (const auto* invocation:{&form,&entry[1],&seq[2],&scope[1],&closure[2]})
        if (has_call_transformer(rt,env,*invocation)) throw_native_macro_refusal(rt);

    Runtime::TraceScope enclosing(rt);
    enclosing.expression(form);
    const auto handler=rt.make_function(closure[1],closure,2,env);
    const auto fn=std::get<std::shared_ptr<Function>>(handler.data);
    Runtime::HandlerGroup group{rt.handlers_,{{symbol(entry[0]),handler}}};
    DynamicBinding<Runtime::HandlerGroup> installed(rt.handlers_,&group);
    Runtime::TraceScope restart(rt);
    restart.expression(seq[2]);
    Runtime::ScopeChain frames(rt);
    return run_restart_case<Runtime::RestartTransfer>(rt.restarts_,Runtime::RestartGroup{rt.restarts_,List{scope[2]}},
        frames,env,[&]() -> Value {
            Runtime::TraceScope raised(rt);
            raised.expression(scope[1]);
            raised.enter(*raise,scope[1]);
            auto condition=rt.trace_condition(error_condition(error[1]));
            // The real notification walker selects the handler, hides the
            // active group and restores it while the restart transfer unwinds.
            notify_condition_walk(rt.handlers_,condition,[&](const Value& active,const Value& payload) {
                if (active!=handler || rt.handlers_) throw_native_macro_refusal(rt);
                Runtime::TraceScope callback(rt);
                callback.expression(closure[2]);
                callback.enter(*fn,entry[1]);
                Runtime::ScopeChain scope_chain(rt);
                auto& local=scope_chain.push(fn->closure);
                local.define(fn->params[0],payload);
                callback.enter(*transfer,closure[2]);
                const auto argument=project_trace
                    ? native_pair::ConditionEntry<native_pair::ConditionCall::Trace>{}(
                        rt,local,List{local.get(symbol(list(call[2])[1]))})
                    : call[2];
                InvokeRestartEntry{}(rt,local,List{list(call[1])[1],argument});
            });
            throw ConditionError(std::move(condition),&rt);
        },[](const List& parts,Environment& local) { return local.get(symbol(parts[2])); });
}
Value Runtime::eval_restart_case(const List& forms, Environment& env) {
    if (forms.size() < 3) throw Error("restart-case requires an expression and clauses");
    ScopeChain frames(*this);
    return run_restart_case<RestartTransfer>(restarts_,RestartGroup{restarts_,List(forms.begin()+2,forms.end())},
        frames,env,[&]() { return eval(forms[1],env); },
        [&](const List& parts, Environment& local) { return sequence(parts,2,local); });
}
Value ErrorEntry::operator()(Runtime& rt,Environment& env,const List& a) const {
    count(a,1);
    // Keep the normal primitive on the shared condition routine, including
    // normal handler and restart behavior.
    NativePairTraceAccess::raise_error_value(rt,env,a[0]);
}

const Function* canonical_literal_error(const Environment& root) {
    for (auto* lexical=&root;lexical;lexical=lexical->parent)
        if (lexical->bindings.contains("error"))
            return canonical_condition_entry<ErrorEntry>(*lexical,"error");
    return nullptr;
}

void NativePairTraceAccess::throw_native_macro_refusal(Runtime& rt) {
    throw ConditionError(rt.trace_condition(make_condition(Symbol{":runtime-error"},
        std::string("compiled macro expansion requires canonical bindings and no unsupported transformer or handlers"),
        Nil{},Nil{})),&rt);
}
void NativePairTraceAccess::raise_error_value(Runtime& rt,Environment& env,const Value& value) {
    rt.raise_condition(error_condition(value),env);
}

void NativePairTraceAccess::finish_literal_error(Runtime& rt,Environment& env,const Function* primitive,
                                                  const std::exception_ptr& failure) {
    try { std::rethrow_exception(failure); }
    catch (const DeferredLiteralError& deferred) {
        const auto deny = [&](const char* message) {
            // Already owned by this runtime: do not notify interpreted
            // callbacks indirectly while propagating this native refusal.
            throw ConditionError(rt.trace_condition(make_condition(
                Symbol{":runtime-error"},std::string(message),Nil{},Nil{})),&rt);
        };
        if (!primitive) deny("compiled literal error requires canonical error binding");
        if (rt.handlers_ || rt.restarts_)
            deny("compiled literal error does not support active handlers or restarts");
        raise_error_value(rt,env,deferred.message);
    }
    std::terminate();
}

Value NativePairTraceAccess::run_literal_throw_catch(Runtime& rt,Environment& env,const Value& form) {
    using namespace native_pair;
    require_native_context(rt);
    const auto all=list(form);
    const bool handler_case=symbol(all[0])=="handler-case";
    const auto raised=list(all[1]);
    const auto clause=list(all[2]);
    const auto& body=clause[handler_case?2:3];
    const auto& params=clause[handler_case?1:2];
    const auto type=symbol(clause[handler_case?0:1]);
    const bool literal_result=std::holds_alternative<std::int64_t>(body.data);
    const auto observe=!literal_result && symbol(car(body))=="ex-data" ? ConditionCall::Data : ConditionCall::Trace;

    // Clauses are parsed, not invoked. Guard only the calls that will run,
    // before constructing or notifying any condition.
    const auto* raise_fn=handler_case ? canonical_literal_error(env)
                                      : canonical_condition_entry<ThrowEntry>(env,"throw");
    if (rt.handlers_ || !raise_fn || (!handler_case && !canonical_condition_call(env,ConditionCall::ExInfo))
        || (!literal_result && !canonical_condition_call(env,observe)))
        throw Error(handler_case ? "compiled handler-case requires canonical bindings and no active condition handlers"
                                 : "compiled throw/catch requires canonical bindings and no active condition handlers");
    const auto reject_transformer=[&](const Value& call) {
        if (has_call_transformer(rt,env,call))
            throw Error(handler_case ? "compiled handler-case refuses active call transformers"
                                     : "compiled throw/catch refuses active call transformers");
    };
    reject_transformer(form);
    reject_transformer(all[1]);
    if (!handler_case) reject_transformer(raised[1]);
    if (!literal_result) reject_transformer(body);

    Runtime::TraceScope attempt(rt);
    attempt.expression(form);
    try {
        Runtime::TraceScope call(rt);
        call.expression(all[1]);
        if (handler_case) {
            call.enter(*raise_fn,all[1]);
            ErrorEntry{}(rt,env,List{raised[1]});
        } else {
            const auto info=list(raised[1]);
            auto condition=ConditionEntry<ConditionCall::ExInfo>{}(rt,env,List{info[1],info[2]});
            call.enter(*raise_fn,all[1]);
            ThrowEntry{}(rt,env,List{std::move(condition)});
        }
    } catch (const ConditionError& failure) {
        if (!matches(type,failure.condition())) throw;
        Runtime::ScopeChain scopes(rt);
        auto& local=scopes.push(&env);
        if (literal_result) return body;
        const auto name=symbol(handler_case ? car(params) : params);
        local.define(name,failure.condition());
        const List args{local.get(name)};
        if (observe==ConditionCall::Data)
            return ConditionEntry<ConditionCall::Data>{}(rt,local,args);
        return ConditionEntry<ConditionCall::Trace>{}(rt,local,args);
    }
    std::terminate();
}
void Runtime::install_conditions(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind) {
    using native_pair::ConditionEntry;
    bind("condition",ConditionEntry<ConditionCall::Make>{});
    bind("ex-info",ConditionEntry<ConditionCall::ExInfo>{});
    bind("condition?",ConditionEntry<ConditionCall::Predicate>{});
    bind("condition-type",ConditionEntry<ConditionCall::Type>{});
    bind("ex-message",ConditionEntry<ConditionCall::Message>{});
    bind("ex-data",ConditionEntry<ConditionCall::Data>{});
    bind("ex-cause",ConditionEntry<ConditionCall::Cause>{});
    bind("condition-trace",ConditionEntry<ConditionCall::Trace>{});
    bind("stack-trace",native_pair::RuntimeObservationEntry<native_pair::RuntimeObservation::StackTrace>{});
    bind("throw",ThrowEntry{});
    bind("signal",native_pair::SignalEntry{});
    bind("error", ErrorEntry{});
    bind("compute-restarts", ComputeRestartsEntry{});
    bind("find-restart", FindRestartEntry{});
    bind("invoke-restart", InvokeRestartEntry{});
}
}
