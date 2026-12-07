#pragma once
#include "native-pair-bindings.hpp"
#include <algorithm>

namespace lisp::native_pair {
enum PendingRegionSlot : unsigned {
    PendingResult=FinallyRawSlots, PendingDone, PendingTrue,
    PendingSetupKey, PendingSetupData, PendingSetupOut,
    PendingThunkKey, PendingThunk, PendingValue,
    PendingKey1, PendingKey2, PendingKey3, PendingNil, PendingData3,
    PendingWrite1, PendingWrite2, PendingWrite3, PendingReturn, PendingSlots
};
struct PendingRegionPlan {
    Value lexical, setup, protection, body, call, read, output;
    std::array<Value,3> writes, keys;
    Value setup_key, setup_data, thunk_key, data3;
    SharedRawFinally cleanup;
};

inline std::optional<PendingRegionPlan> protected_pending_region(const Value& signature,const Value& source) {
    if (has_lexical_context(signature) || has_lexical_context(source) || !is_list(signature) || !is_list(source))
        return {};
    const auto params=list(signature), outer=list(source);
    if (params.size()!=1 || !std::holds_alternative<Symbol>(params[0].data) ||
        outer.size()!=5 || outer[0]!=Value(Symbol{"let"}) ||
        !std::all_of(outer.begin()+1,outer.end(),[](const auto& form){ return is_list(form); }))
        return {};
    const auto bindings=list(outer[1]), setup=list(outer[2]), protection=list(outer[3]);
    const auto output=list(outer[4]);
    if (bindings.size()!=2 || !is_list(bindings[0]) || !is_list(bindings[1]) ||
        protection.size()!=3 || protection[0]!=Value(Symbol{"try"}) ||
        !is_list(protection[1]) || !is_list(protection[2])) return {};
    const auto result=list(bindings[0]), done=list(bindings[1]);
    const auto body=list(protection[1]), finally=list(protection[2]);
    if (result.size()!=2 || done.size()!=2 || !std::holds_alternative<Unit>(result[1].data) ||
        done[1]!=Value(false) || result[0]==done[0] || body.size()!=7 ||
        body[0]!=Value(Symbol{"let"}) || !is_list(body[1]) ||
        finally.size()!=2 || finally[0]!=Value(Symbol{"finally"}) ||
        output!=List{Symbol{"list"},result[0],done[0]})
        return {};
    const auto body_bindings=list(body[1]);
    if (body_bindings.size()!=1 || !is_list(body_bindings[0])) return {};
    const auto value=list(body_bindings[0]);
    if (value.size()!=2 || !is_list(value[1])) return {};
    const auto call=list(value[1]);
    if (call.size()!=1 || !is_list(call[0])) return {};
    const auto read=list(call[0]);
    const auto ordinary=[](const Value& value) {
        const auto* id=std::get_if<Symbol>(&value.data);
        if (!id) return false;
        const auto& name=id->name();
        return !name.empty() && name.front()!='&' && name!="let" && name!="try" && name!="finally" &&
               name!="set" && name!="raw-slot" && name!="raw-set-slot" && name!="list" && name!="eq?";
    };
    if (!ordinary(params[0]) || !ordinary(result[0]) || !ordinary(done[0]) || !ordinary(value[0]) ||
        params[0]==result[0] || params[0]==done[0] || params[0]==value[0] ||
        result[0]==value[0] || done[0]==value[0] ||
        read.size()!=3 || read[0]!=Value(Symbol{"raw-slot"}) || read[1]!=params[0] ||
        !is_list(body[5]) || !is_list(body[6]) ||
        list(body[5])!=List{Symbol{"set"},result[0],value[0]} ||
        list(body[6])!=List{Symbol{"set"},done[0],true})
        return {};
    const auto literal=[](const Value& val)->std::optional<Value> {
        if (!is_list(val)) return {};
        const auto quoted=list(val);
        if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"}) ||
            !std::holds_alternative<Symbol>(quoted[1].data)) return {};
        return quoted[1];
    };
    const auto write=[&](const List& form)->std::optional<Value> {
        if (form.size()!=4 || form[0]!=Value(Symbol{"raw-set-slot"}) || form[1]!=params[0]) return {};
        return literal(form[2]);
    };
    auto setup_key=write(setup);
    if (!setup_key) return {};
    auto setup_data=literal(setup[3]), thunk_key=literal(read[2]);
    auto cleanup=shared_raw_finally(finally[1],params[0]);
    if (!setup_data || !thunk_key || !cleanup) return {};
    std::array<Value,3> keys;
    std::optional<Value> data3;
    for (unsigned i=0;i<keys.size();++i) {
        const auto& original=body[i+2];
        if (!is_list(original)) return {};
        const auto raw=list(original);
        auto key=write(raw);
        if (!key || (i==0 && raw[3]!=value[0]) ||
            (i==1 && !std::holds_alternative<Nil>(raw[3].data))) return {};
        if (i==2 && !(data3=literal(raw[3]))) return {};
        keys[i]=std::move(*key);
    }
    return PendingRegionPlan{source,outer[2],outer[3],protection[1],value[1],call[0],outer[4],
                             {body[2],body[3],body[4]},std::move(keys),std::move(*setup_key),
                             std::move(*setup_data),std::move(*thunk_key),std::move(*data3),std::move(*cleanup)};
}
}
