bool ui_or_meta_definition(const Value& source,std::set<std::string>& targets) {
    if (!headed(source,"defn") || !is_list(source)) return false;
    const auto parts=list(source);
    if (parts.size()!=4 || !sequence_name(parts[1]) || !is_list(parts[2])) return false;
    const auto name=symbol(parts[1]);
    const auto params=list(parts[2]);
    const auto arity=ui_meta_member_arity(name);
    if (!arity || name=="ui-request-data" || params.size()!=arity ||
        !std::all_of(params.begin(),params.end(),sequence_name) ||
        !sequence_value(parts[3],params,targets)) return false;
    targets.erase(name);
    if (name=="ui-choice") return targets==std::set<std::string>{"UiChoiceRequest","ui-request-data"};
    if (name=="ui-prompt") return targets==std::set<std::string>{"UiPromptRequest","ui-request-data"};
    if (name=="ui-selection-button") return targets==std::set<std::string>{"button"};
    if (name=="meta-get") return targets==std::set<std::string>{"meta-assoc"};
    if (name=="meta-control-marker?") return targets==std::set<std::string>{"meta-headed?"};
    if (name=="lens-compose") return targets==std::set<std::string>{"lens-get","lens-set","meta-lens"};
    if (name=="meta-index-lens") return targets==std::set<std::string>{"meta-lens"};
    if (name=="meta-syntax-class-pattern?") return targets==std::set<std::string>{"meta-variable?"};
    if (name=="meta-match") return targets==std::set<std::string>{"meta-assoc","meta-equal?","meta-variable?"};
    if (name=="meta-substitute") return targets==std::set<std::string>{"meta-assoc","meta-variable?"};
    if (name=="meta-rewrite-once") return targets==std::set<std::string>{"meta-match","meta-substitute"};
    if (name=="meta-rewrite-tree") return targets==std::set<std::string>{"meta-headed?","meta-rewrite-once"};
    if (name=="meta-rewrite") return targets==std::set<std::string>{"meta-equal?","meta-rewrite-tree"};
    if (name=="meta-transform-module" || name=="meta-language-expand") return targets==std::set<std::string>{"meta-pipeline"};
    if (name=="meta-refactor") return targets==std::set<std::string>{"meta-rewrite"};
    if (name=="meta-syntax-ranks") return targets==std::set<std::string>{"meta-syntax-class-pattern?","meta-syntax-repeat?","meta-variable?"};
    if (name=="meta-syntax-unique-ranks") return targets==std::set<std::string>{"meta-assoc"};
    if (name=="meta-syntax-merge") return targets==std::set<std::string>{"meta-assoc","meta-equal?"};
    if (name=="meta-syntax-template-variables") return targets==std::set<std::string>{"meta-variable?"};
    if (name=="meta-syntax-capture") return targets==std::set<std::string>{"meta-get","meta-syntax-ranks","meta-syntax-unique-ranks"};
    if (name=="meta-syntax-match-items") return targets==std::set<std::string>{"meta-syntax-match"};
    if (name=="meta-syntax-match-repeat") return targets==std::set<std::string>{
        "meta-pattern-drop","meta-pattern-take","meta-syntax-capture","meta-syntax-match",
        "meta-syntax-match-items","meta-syntax-merge"};
    if (name=="meta-syntax-match") return targets==std::set<std::string>{
        "meta-equal?","meta-syntax-class-pattern?","meta-syntax-class?","meta-syntax-match-repeat",
        "meta-syntax-merge","meta-syntax-repeat?","meta-variable?"};
    if (name=="meta-syntax-template-drivers") return targets==std::set<std::string>{"meta-assoc","meta-syntax-template-variables"};
    if (name=="meta-syntax-template-index") return targets==std::set<std::string>{"meta-assoc"};
    if (name=="meta-syntax-template-repeat") return targets==std::set<std::string>{
        "meta-pattern-all?","meta-syntax-template","meta-syntax-template-drivers","meta-syntax-template-index"};
    if (name=="meta-syntax-template") return targets==std::set<std::string>{
        "meta-assoc","meta-syntax-repeat?","meta-syntax-template-repeat","meta-variable?"};
    if (name=="meta-effect" || name=="meta-perform") return targets==std::set<std::string>{"meta-assoc"};
    if (name=="meta-coroutine-plain") return targets==std::set<std::string>{"meta-control-marker?"};
    if (name=="syntax-parameter") return targets==std::set<std::string>{"meta-get"};
    return targets.empty();
}
