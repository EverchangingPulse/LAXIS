bool typed_i64_body(const Value& body,const List& names,unsigned depth=0) {
    if (depth>=24) return false;
    if (std::holds_alternative<std::int64_t>(body.data)) return true;
    if (const auto* name=std::get_if<Symbol>(&body.data))
        return !name->lexical_context && std::find(names.begin(),names.end(),body)!=names.end();
    if (!is_list(body) || !std::holds_alternative<Pair>(body.data)) return false;
    const auto form=list(body);
    if (form.size()!=3 || !(headed(body,"+") || headed(body,"-") || headed(body,"*"))) return false;
    return typed_i64_body(form[1],names,depth+1) && typed_i64_body(form[2],names,depth+1);
}

bool typed_named_definition(const Value& source) {
    if (!headed(source,"defn") || !is_list(source)) return false;
    const auto definition=list(source);
    if (definition.size()!=5 || !is_list(definition[2])) return false;
    const auto* type=std::get_if<Symbol>(&definition[3].data);
    if (!type || type->lexical_context) return false;
    const auto name=type->name();
    if (name!=":i64" && name!=":bool" && name!=":f64") return false;
    const auto parameters=list(definition[2]);
    if (parameters.size()>8) return false;
    List names;
    for (const auto& parameter:parameters) {
        if (!is_list(parameter)) return false;
        const auto fields=list(parameter);
        if (fields.size()!=2 || fields[1]!=definition[3]) return false;
        const auto* local=std::get_if<Symbol>(&fields[0].data);
        if (!local || local->lexical_context) return false;
        names.push_back(fields[0]);
    }
    const auto& body=definition[4];
    if (name!=":i64") return names.size()==1 && names[0]==body;
    if (names.empty()) return std::holds_alternative<std::int64_t>(body.data);
    return std::holds_alternative<Pair>(body.data) && typed_i64_body(body,names);
}
