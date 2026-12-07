bool layout_or_closure_definition(const Value& source,std::set<std::string>& targets) {
    if (!headed(source,"defn") || !is_list(source)) return false;
    const auto parts=list(source);
    if (parts.size()!=4 || !sequence_name(parts[1]) || !is_list(parts[2])) return false;
    const auto name=symbol(parts[1]);
    const auto layout_arity=layout_member_arity(name);
    const auto arity=layout_arity ? layout_arity : sequence_closure_arity(name);
    const auto params=list(parts[2]);
    if (!arity || params.size()!=arity || !std::all_of(params.begin(),params.end(),sequence_name) ||
        !sequence_value(parts[3],params,targets)) return false;
    if (layout_arity && name!="node") return targets==std::set<std::string>{"node"};
    return targets.empty();
}
