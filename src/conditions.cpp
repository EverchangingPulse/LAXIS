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
[[noreturn]] void native_pair::rethrow_cleanup_condition(Runtime& ru