// The AOT phase allowlist may admit the bounded closed transfer that the
// stock verifier re-emits from LXo1. This is not a generic catch handler.
bool closed_throw_catch_phase(const Value& source) {
    const auto exact = [](const Value& form, std::string_view name, std::size_t n) {
        return headed(form,name) && is_list(form) && list(form).size()==n;
    };
    const auto named = [](const Value& value, std::string_view name) {
        const auto* id=std::get_if<Symbol>(&value.data);
        return id && !id->lexical_context && id->name()==name;
    };
    if (!exact(source,"try",3)) return false;
    const auto form=list(source);
    if (!exact(form[1],"throw",2) || !exact(form[2],"catch",4)) return false;
    const auto raised=list(form[1]);
    const auto clause=list(form[2]);
    if (!exact(raised[1],"ex-info",3) || !named(clause[1],"error") || !named(clause[2],"c")) return false;
    const auto info=list(raised[1]);
    if (!std::holds_alternative<Text>(info[1].data) || !std::holds_alternative<std::int64_t>(info[2].data))
        return false;
    return (exact(clause[3],"ex-data",2) || exact(clause[3],"condition-trace",2)) &&
        named(list(clause[3])[1],"c");
}
