bool linalg_definition(const Value& source,std::set<std::string>& targets) {
    if (!headed(source,"defn") || !is_list(source)) return false;
    const auto parts=list(source);
    if (parts.size()<4 || parts.size()>6 || !sequence_name(parts[1]) || !is_list(parts[2])) return false;
    const auto name=symbol(parts[1]);
    const auto arity=linalg_member_arity(name);
    const auto params=list(parts[2]);
    if (!arity || params.size()!=arity || !std::all_of(params.begin(),params.end(),sequence_name) ||
        !std::all_of(parts.begin()+3,parts.end(),[&](const Value& body) {
            return sequence_value(body,params,targets);
        })) return false;
    if (name=="matrix") return targets==std::set<std::string>{"matrix-shape"};
    if (name=="transpose") return targets==std::set<std::string>{"matrix-shape","numeric-vector"};
    if (name=="matrix+") return targets==std::set<std::string>{"matrix-shape","vector+"};
    if (name=="matrix*") return targets==std::set<std::string>{"dot","matrix-shape","transpose"};
    if (name=="matrix-identity") return targets.empty();
    if (name=="numeric-vector") return targets==std::set<std::string>{"sequence-all?"};
    if (name=="matrix-shape") return targets==std::set<std::string>{"numeric-vector","sequence-all?"};
    if (name=="vector-check" || name=="vector-scale") return targets==std::set<std::string>{"numeric-vector"};
    if (name=="vector-norm2") return targets==std::set<std::string>{"dot"};
    if (name=="vector-norm") return targets==std::set<std::string>{"vector-norm2"};
    return targets==std::set<std::string>{"numeric-vector","vector-check"};
}
