// Admit only Candidate7's bounded condition/restart phase forms. The stock
// verifier still independently rebuilds each immutable origin-bearing program.
bool closed_restart_phase(const Value& source) {
    const auto exact = [](const Value& form, std::string_view name, std::size_t n) {
        return headed(form,name) && is_list(form) && list(form).size()==n;
    };
    const auto named = [](const Value& value, std::string_view name) {
        const auto* id=std::get_if<Symbol>(&value.data);
        return id && !id->lexical_context && id->name()==name;
    };
    const auto i64 = [](const Value& v) { return std::holds_alternative<std::int64_t>(v.data); };
    const auto error=[&](const Value& form) {
        return exact(form,"error",2) && std::holds_alternative<Text>(list(form)[1].data);
    };
    const auto trace=[&](const Value& form) {
        return exact(form,"condition-trace",2) && named(list(form)[1],"c");
    };
    const auto quoted=[&](const Value& form,bool keyword) {
        if (!exact(form,"quote",2)) return false;
        const auto value=list(form)[1];
        return named(value,"use-value") || (keyword && named(value,":use-value"));
    };
    const auto identity_clause=[&](const Value& form,std::string_view parameter,bool keyword) {
        if (!exact(form,"use-value",3) && !(keyword && exact(form,":use-value",3))) return false;
        const auto clause=list(form);
        return exact(clause[1],parameter,1) && named(clause[2],parameter);
    };
    if (exact(source,"handler-case",3)) {
        const auto form=list(source);
        if (!error(form[1]) || !exact(form[2],"error",3)) return false;
        const auto clause=list(form[2]);
        if (std::holds_alternative<Nil>(clause[1].data)) return i64(clause[2]);
        return exact(clause[1],"c",1) && trace(clause[2]);
    }
    if (exact(source,"handler-bind",3)) {
        const auto form=list(source);
        if (!is_list(form[1]) || !exact(form[2],"restart-case",3)) return false;
        const auto handlers=list(form[1]);
        if (handlers.size()!=1 || !exact(handlers[0],"error",2)) return false;
        const auto handler=list(handlers[0])[1];
        if (!exact(handler,"fn",3)) return false;
        const auto lambda=list(handler);
        if (!exact(lambda[1],"c",1) || !exact(lambda[2],"invoke-restart",3)) return false;
        const auto call=list(lambda[2]);
        const auto scope=list(form[2]);
        return quoted(call[1],false) && (i64(call[2]) || trace(call[2])) &&
            error(scope[1]) && identity_clause(scope[2],"value",false);
    }
    if (!exact(source,"restart-case",3)) return false;
    const auto form=list(source);
    if (identity_clause(form[2],"x",true))
        return exact(form[1],"compute-restarts",1) ||
            (exact(form[1],"find-restart",2) && quoted(list(form[1])[1],true));
    if (!identity_clause(form[2],"v",true) || !exact(form[1],"invoke-restart",3)) return false;
    const auto call=list(form[1]);
    return quoted(call[1],true) && i64(call[2]);
}
