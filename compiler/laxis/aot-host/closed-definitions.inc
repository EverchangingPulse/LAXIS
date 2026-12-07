// Admit only the original bounded source shapes. The stock verifier still
// authenticates the corresponding origin-bearing machine program.
bool closed_definition_phase(const Value& source) {
    const auto exact = [](const Value& form, std::string_view name, std::size_t n) {
        return headed(form,name) && is_list(form) && list(form).size()==n;
    };
    const auto named = [](const Value& value, std::string_view name) {
        const auto* id=std::get_if<Symbol>(&value.data);
        return id && !id->lexical_context && id->name()==name;
    };
    const auto i64 = [](const Value& value) {
        return std::holds_alternative<std::int64_t>(value.data);
    };
    if (exact(source,"do",4)) {
        const auto form=list(source);
        if (!named(form[3],"alias") || !exact(form[1],"def",3) ||
                !exact(form[2],"defsymbol",3)) return false;
        const auto definition=list(form[1]);
        const auto transform=list(form[2]);
        return named(definition[1],"base") && i64(definition[2]) &&
            named(transform[1],"alias") && named(transform[2],"base");
    }
    if (!exact(source,"do",3)) return false;
    const auto form=list(source);
    if (exact(form[1],"defcompiler-macro",4)) {
        const auto definition=list(form[1]);
        if (!i64(form[2]) || !named(definition[1],"local-plus") ||
                !exact(definition[2],"x",1) || !exact(definition[3],"quasiquote",2)) return false;
        const auto template_body=list(definition[3])[1];
        if (!exact(template_body,"+",3)) return false;
        const auto addition=list(template_body);
        return exact(addition[1],"unquote",2) && named(list(addition[1])[1],"x") &&
            i64(addition[2]);
    }
    if (!exact(form[1],"defoperative",5) || !exact(form[2],"select-one",3)) return false;
    const auto definition=list(form[1]);
    const auto invocation=list(form[2]);
    if (!named(definition[1],"select-one") || !named(definition[3],"caller") ||
            !exact(definition[2],"yes",2) || !exact(definition[4],"funcall",3)) return false;
    const auto body=list(definition[4]);
    return named(list(definition[2])[1],"no") && named(body[1],"caller") &&
        named(body[2],"yes") && i64(invocation[1]) && i64(invocation[2]);
}
