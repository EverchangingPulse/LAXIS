#pragma once
#include "native-pair-bindings.hpp"

namespace lisp::native_pair {
enum ForwardGuardSlot : unsigned {
    ForwardArgument, ForwardObjectTest, ForwardClassTest, ForwardStateKey, ForwardStateMatch,
    ForwardValueKey, ForwardState, ForwardCompare, ForwardResult, ForwardNil, ForwardSlots
};
struct ForwardGuardPlan {
    Value outer, object_test, class_branch, class_eq, class_read, expected_class;
    Value state_branch, state_eq, state_read, value_read, state_key, state_match, value_key;
};

inline std::optional<ForwardGuardPlan> native_forward_guard(const Value& signature,const Value& source) {
    if (!is_list(signature) || !is_list(source) || has_lexical_context(signature) || has_lexical_context(source))
        return {};
    const auto params=list(signature), outer=list(source);
    if (params.size()!=1 || !std::holds_alternative<Symbol>(params[0].data) ||
        outer.size()!=4 || outer[0]!=Value(Symbol{"if"}) || !std::holds_alternative<Nil>(outer[3].data) ||
        outer[1]!=Value(List{Symbol{"object?"},params[0]}) || !is_list(outer[2])) return {};
    const auto& argument=params[0];
    const auto name=symbol(argument);
    if (name.empty() || name.front()=='&' || name=="if" || name=="eq?" || name=="object?" ||
        name=="class-of" || name=="raw-slot")
        return {};
    const auto class_branch=list(outer[2]);
    if (class_branch.size()!=4 || class_branch[0]!=Value(Symbol{"if"}) ||
        !std::holds_alternative<Nil>(class_branch[3].data) || !is_list(class_branch[1]) || !is_list(class_branch[2]))
        return {};
    const auto class_eq=list(class_branch[1]);
    if (class_eq.size()!=3 || class_eq[0]!=Value(Symbol{"eq?"}) ||
        class_eq[1]!=Value(List{Symbol{"class-of"},argument}) ||
        !std::holds_alternative<Symbol>(class_eq[2].data) || class_eq[2]==argument)
        return {};
    const auto state_branch=list(class_branch[2]);
    if (state_branch.size()!=4 || state_branch[0]!=Value(Symbol{"if"}) ||
        !std::holds_alternative<Nil>(state_branch[3].data) || !is_list(state_branch[1]) || !is_list(state_branch[2]))
        return {};
    const auto state_eq=list(state_branch[1]), raw_value=list(state_branch[2]);
    if (state_eq.size()!=3 || state_eq[0]!=Value(Symbol{"eq?"}) || !is_list(state_eq[1]))
        return {};
    const auto raw_state=list(state_eq[1]);
    const auto quoted=[](const Value& value)->std::optional<Value> {
        if (!is_list(value)) return {};
        const auto form=list(value);
        if (form.size()!=2 || form[0]!=Value(Symbol{"quote"}) ||
            !std::holds_alternative<Symbol>(form[1].data)) return {};
        return form[1];
    };
    const auto read=[&](const List& raw)->std::optional<Value> {
        if (raw.size()!=3 || raw[0]!=Value(Symbol{"raw-slot"}) || raw[1]!=argument)
            return {};
        return quoted(raw[2]);
    };
    auto state_key=read(raw_state), state_match=quoted(state_eq[2]), value_key=read(raw_value);
    if (!state_key || !state_match || !value_key) return {};
    return ForwardGuardPlan{source,outer[1],outer[2],class_branch[1],class_eq[1],class_eq[2],
        class_branch[2],state_branch[1],state_eq[1],state_branch[2],
        std::move(*state_key),std::move(*state_match),std::move(*value_key)};
}
}
