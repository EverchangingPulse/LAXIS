#include "lisp.hpp"
#include <exception>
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
struct CatchClause {
    std::string type;
    std::string binding;
    List body;
};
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
    return fields;
}
void Runtime::notify_condition(const Value& condition, Environment& env) {
    for (auto group = handlers_; group; group = group->previous) {
        DynamicBinding<HandlerGroup> hide(handlers_, group->previous);
        for (const auto& [type, handler] : group->bindings)
            if (matches(type, condition)) invoke(handler, List{condition}, env);
    }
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
        if (pending) {
            try { std::rethrow_exception(pending); }
            catch (const ConditionError& original) {
                auto fields = condition_fields(cleanup_failure.condition());
                if (nil(fields[4])) {
                    fields[4] = original.condition();
                    throw ConditionError(std::move(fields), this);
                }
            } catch (...) {}
        }
        throw;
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
Value Runtime::eval_restart_case(const List& forms, Environment& env) {
    if (forms.size() < 3) throw Error("restart-case requires an expression and clauses");
    RestartGroup group{restarts_, List(forms.begin() + 2, forms.end())};
    std::unordered_set<std::string> names;
    for (const auto& clause : group.clauses) {
        auto parts = list(clause);
        if (parts.size() < 3) throw Error("invalid restart clause");
        if (!names.insert(type_name(symbol(parts[0]))).second) throw Error("duplicate restart");
        std::unordered_set<std::string> params;
        for (const auto& parameter : list(parts[1]))
            if (!params.insert(symbol(parameter)).second) throw Error("duplicate restart parameter");
    }
    std::optional<RestartTransfer> selected;
    {
        DynamicBinding<RestartGroup> active(restarts_, &group);
        try { return eval(forms[1], env); }
        catch (const RestartTransfer& transfer) {
            if (transfer.target != &group) throw;
            selected = transfer;
        }
    }
    auto parts = list(group.clauses[selected->index]);
    auto params = list(parts[1]);
    ScopeChain scopes(*this);
    auto& local = scopes.push(&env);
    for (std::size_t i = 0; i < params.size(); ++i) local.define(symbol(params[i]), selected->args[i]);
    return sequence(parts, 2, local);
}
void Runtime::install_conditions(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind) {
    bind("condition", [](Runtime&, Environment&, const List& a) -> Value {
        if (a.size() < 2 || a.size() > 4) throw Error("condition requires type, message, optional data and cause");
        return make_condition(a[0], a[1], a.size() > 2 ? a[2] : Value(Nil{}), a.size() > 3 ? a[3] : Value(Nil{}));
    });
    bind("ex-info", [](Runtime&, Environment&, const List& a) -> Value {
        if (a.size() < 2 || a.size() > 3) throw Error("ex-info requires message, data and optional cause");
        return make_condition(Symbol{":exception-info"}, a[0], a[1], a.size() == 3 ? a[2] : Value(Nil{}));
    });
    bind("condition?", [](Runtime&, Environment&, const List& a) -> Value { count(a, 1); return condition_value(a[0]); });
    for (const auto& [name, index] : std::vector<std::pair<std::string, std::size_t>>{
        {"condition-type", 1}, {"ex-message", 2}, {"ex-data", 3}, {"ex-cause", 4}, {"condition-trace", 5}}) {
        bind(name, [index](Runtime&, Environment&, const List& a) -> Value { count(a, 1); return condition_fields(a[0])[index]; });
    }
    bind("stack-trace", [](Runtime& rt, Environment&, const List& a) -> Value {
        if (a.empty()) return rt.capture_trace();
        count(a, 1); return condition_fields(a[0])[5];
    });
    bind("throw", [](Runtime& rt, Environment& env, const List& a) -> Value {
        count(a, 1); rt.raise_condition(a[0], env);
    });
    bind("signal", [](Runtime& rt, Environment& env, const List& a) -> Value {
        count(a, 1); rt.notify_condition(rt.trace_condition(a[0]), env); return Nil{};
    });
    bind("error", [](Runtime& rt, Environment& env, const List& a) -> Value {
        count(a, 1);
        rt.raise_condition(condition_value(a[0]) ? a[0] : make_condition(Symbol{":error"}, a[0], Nil{}, Nil{}), env);
    });
    bind("compute-restarts", [](Runtime& rt, Environment&, const List& a) -> Value {
        count(a, 0); List result;
        for (auto group = rt.restarts_; group; group = group->previous)
            for (const auto& clause : group->clauses) result.push_back(car(clause));
        return result;
    });
    bind("find-restart", [](Runtime& rt, Environment&, const List& a) -> Value {
        count(a, 1); auto name = type_name(symbol(a[0]));
        for (auto group = rt.restarts_; group; group = group->previous)
            for (const auto& clause : group->clauses)
                if (type_name(symbol(car(clause))) == name) return car(clause);
        return Nil{};
    });
    bind("invoke-restart", [](Runtime& rt, Environment&, const List& a) -> Value {
        if (a.empty()) throw Error("invoke-restart requires a name");
        auto name = type_name(symbol(a[0]));
        for (auto group = rt.restarts_; group; group = group->previous) {
            for (std::size_t i = 0; i < group->clauses.size(); ++i) {
                auto parts = list(group->clauses[i]);
                if (type_name(symbol(parts[0])) != name) continue;
                auto params = list(parts[1]);
                if (params.size() != a.size() - 1) throw Error("incorrect restart argument count");
                throw RestartTransfer{group, i, List(a.begin() + 1, a.end())};
            }
        }
        throw Error("no active restart: " + name);
    });
}
}
