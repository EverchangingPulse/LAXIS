// Admit only Candidate7's bounded single-export runtime phase module.
// Authenticated replay must use the child verified during preparation,
// not the old saved-phase thunk's child verifier from inside activation.
bool closed_phase_module(const Value& source) {
    const auto exact = [](const Value& form,std::string_view name,std::size_t n) {
        return headed(form,name) && is_list(form) && list(form).size()==n;
    };
    const auto named = [](const Value& value,std::string_view name) {
        const auto* id=std::get_if<Symbol>(&value.data);
        return id && !id->lexical_context && id->name()==name;
    };
    if (!exact(source,"do",4)) return false;
    const auto form=list(source);
    if (!exact(form[1],"defphase-module",4) ||
            !exact(form[2],"import-phase",4) || !exact(form[3],"f",1))
        return false;
    const auto module=list(form[1]);
    const auto imported=list(form[2]);
    if (!named(module[1],"PS") || !named(imported[1],"PS") ||
            !named(imported[2],"runtime") || !named(imported[3],"f") ||
            !exact(module[2],"syntax",2) || !exact(module[3],"runtime",3))
        return false;
    const auto syntax=list(module[2]);
    const auto runtime=list(module[3]);
    if (!std::holds_alternative<Nil>(syntax[1].data) ||
            !exact(runtime[1],"f",1) || !exact(runtime[2],"defn",4))
        return false;
    const auto child=list(runtime[2]);
    return named(child[1],"f") && std::holds_alternative<Nil>(child[2].data) &&
        std::holds_alternative<std::int64_t>(child[3].data);
}
