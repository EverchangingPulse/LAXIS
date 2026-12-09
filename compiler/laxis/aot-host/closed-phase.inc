// Included after headed() in module-set.cpp. Only these reviewed
// phases are eligible; in particular this cannot activate SavedPhase::LoadSource.
#include "closed-throw-catch.inc"
#include "closed-restarts.inc"
#include "closed-macro-inspection.inc"
#include "closed-definitions.inc"
#include "closed-syntax-scope.inc"
#include "closed-reader-macro.inc"
#include "closed-phase-module.inc"

bool closed_lazy_builder(const Value& source) {
    return native_pair::literal_lazy_builder_ir(source).has_value();
}

bool closed_saved_phase(const Value& source) {
    if (closed_lazy_builder(source)) return true;
    if (closed_throw_catch_phase(source)) return true;
    if (closed_restart_phase(source)) return true;
    if (closed_macro_inspection_phase(source)) return true;
    if (native_pair::literal_macroexpand_ir(source)) return true;
    if (closed_definition_phase(source)) return true;
    if (closed_syntax_scope_phase(source)) return true;
    if (closed_reader_macro_phase(source)) return true;
    if (native_pair::literal_macro_add_ir(source) ||
        native_pair::literal_variadic_macro_ir(source) ||
        native_pair::literal_setter_ir(source)) return true;
    if (closed_phase_module(source)) return true;
    const auto exact = [](const Value& form, std::string_view name, std::size_t n) {
        return headed(form,name) && is_list(form) && list(form).size()==n;
    };
    const auto i64 = [](const Value& value) {
        return std::holds_alternative<std::int64_t>(value.data);
    };
    if (exact(source,"car",2)) {
        const auto info=list(source)[1];
        if (!exact(info,"function-info",2)) return false;
        const auto lambda=list(info)[1];
        if (!exact(lambda,"fn",3) || has_lexical_context(source)) return false;
        const auto fn=list(lambda);
        if (!is_list(fn[1])) return false;
        const auto parameters=list(fn[1]);
        if (parameters.size()!=1 || parameters[0]!=fn[2]) return false;
        const auto* name=std::get_if<Symbol>(&parameters[0].data);
        return name && !name->name().empty() && name->name().size()<=native::managed_payload_limit &&
            name->name()!="&rest" && name->name()!="&body";
    }
    if (exact(source,"compile-time",2)) {
        const auto body=list(source)[1];
        if (!exact(body,"+",3)) return false;
        const auto addition=list(body);
        return i64(addition[1]) && i64(addition[2]);
    }
    if (exact(source,"for/list",3)) {
        const auto form=list(source);
        if (!is_list(form[1])) return false;
        const auto clauses=list(form[1]);
        if (clauses.size()!=1 || !is_list(clauses[0])) return false;
        const auto binding=list(clauses[0]);
        if (binding.size()!=2 || binding[0]!=form[2] || !exact(binding[1],"quote",2)) return false;
        const auto* name=std::get_if<Symbol>(&binding[0].data);
        if (!name || name->lexical_context || name->name().size()!=1 ||
            name->name().front()<'a' || name->name().front()>'z') return false;
        const auto raw=list(binding[1])[1];
        if (!is_list(raw)) return false;
        const auto items=list(raw);
        return items.size()<64 && std::all_of(items.begin(),items.end(),i64);
    }
    if (!exact(source,"do",3)) return false;
    const auto form=list(source);
    if (!i64(form[2]) || !exact(form[1],"signal",2)) return false;
    const auto condition=list(form[1])[1];
    if (!exact(condition,"condition",3)) return false;
    const auto parts=list(condition);
    if (!exact(parts[1],"quote",2) || !std::holds_alternative<Text>(parts[2].data)) return false;
    const auto type=list(parts[1])[1];
    const auto* tag=std::get_if<Symbol>(&type.data);
    return tag && !tag->lexical_context && tag->name()==":warning";
}

Value activate_closed_saved_phase(Runtime& rt, const Verified& verified) {
    const auto& program=verified.program;
    if (!program.saved_phase_entry || !closed_saved_phase(verified.source) ||
        closed_phase_module(verified.source) || closed_lazy_builder(verified.source) || program.arity ||
        program.slots!=1 || program.result_slot || program.dependencies)
        throw Error("invalid authenticated closed phase call");
    // Match the stock activation entry, but consume the already-authenticated
    // program rather than verifying or compiling source again during replay.
    static const auto phase_thunks=[] {
        auto table=thunks;
        table[static_cast<unsigned>(native::PairThunk::TailRebind)]=
            reinterpret_cast<std::uintptr_t>(&laxis_rt_saved_phase_v1);
        return table;
    }();
    const auto mapping=seal(program);
    std::array<Value,1> slots{};
    native::Frame frame{slots,{},{},&rt};
    const auto status=reinterpret_cast<Entry>(mapping.get())(&frame,&phase_thunks);
    if (frame.failure) std::rethrow_exception(frame.failure);
    if (status) throw Error("authenticated closed phase call failed");
    return std::move(slots.front());
}
