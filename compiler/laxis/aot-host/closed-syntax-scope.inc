bool closed_syntax_scope_phase(const Value& source) {
    if (!headed(source,"with-syntax-context") || !is_list(source)) return false;
    const auto form=list(source);
    if (form.size()!=3 || !headed(form[1],"quote") || !is_list(form[1])) return false;
    const auto quote=list(form[1]);
    if (quote.size()!=2 || !is_list(quote[1])) return false;
    const auto& body=form[2].data;
    if (!(std::holds_alternative<std::int64_t>(body) || std::holds_alternative<bool>(body) ||
          std::holds_alternative<Nil>(body) || std::holds_alternative<Unit>(body))) return false;
    unsigned budget=128;
    const auto allowed=[&](auto&& self,const Value& datum)->bool {
        if (!budget) return false;
        --budget;
        if (const auto* pair=std::get_if<Pair>(&datum.data))
            return *pair && self(self,(*pair)->head) && self(self,(*pair)->tail);
        if (const auto* symbol=std::get_if<Symbol>(&datum.data))
            return !symbol->lexical_context;
        return std::holds_alternative<Nil>(datum.data) || std::holds_alternative<std::int64_t>(datum.data) ||
            std::holds_alternative<bool>(datum.data);
    };
    return allowed(allowed,quote[1]);
}
