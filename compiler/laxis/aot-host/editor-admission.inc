bool editor_definition(const Value& source,std::set<std::string>& targets) {
    if (!headed(source,"defn") || !is_list(source)) return false;
    const auto parts=list(source);
    if (parts.size()!=4 || !sequence_name(parts[1]) || !is_list(parts[2])) return false;
    const auto name=symbol(parts[1]);
    const auto arity=editor_member_arity(name);
    const auto params=list(parts[2]);
    if (!arity || params.size()!=arity || !std::all_of(params.begin(),params.end(),sequence_name) ||
        !sequence_value(parts[3],params,targets)) return false;
    targets.erase(name);
    if (name=="editor-replace-step") return targets==std::set<std::string>{"editor-find"};
    if (name=="editor-replace-all") return targets==std::set<std::string>{"editor-replace-step"};
    return targets.empty();
}
