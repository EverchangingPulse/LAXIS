unsigned sequence_member_arity(std::string_view name) {
    if (name=="iterator" || name=="iterator-next" || name=="iterator-collect" || name=="enumerate") return 1;
    if (name=="sequence-all?" || name=="sequence-any?" || name=="drop" || name=="zip" ||
        name=="iterator-collect-step") return 2;
    return name=="enumerate-step" ? 3 : 0;
}

unsigned linalg_member_arity(std::string_view name) {
    if (name=="numeric-vector" || name=="vector-norm2" || name=="vector-norm" || name=="matrix-shape" ||
        name=="matrix" || name=="transpose" || name=="matrix-identity") return 1;
    if (name=="vector-check" || name=="vector+" || name=="vector-" || name=="vector-scale" ||
        name=="dot" || name=="cross" || name=="matrix+" || name=="matrix*") return 2;
    return 0;
}

unsigned editor_member_arity(std::string_view name) {
    if (name=="editor-replace-step") return 6;
    if (name=="editor-find" || name=="editor-line-range" || name=="editor-replace-all") return 3;
    if (name=="editor-history-add" || name=="editor-history-find" || name=="editor-history-remove") return 2;
    return 0;
}

unsigned layout_member_arity(std::string_view name) {
    if (name=="node") return 7;
    if (name=="button") return 5;
    if (name=="row" || name=="col" || name=="scroll" || name=="hscroll") return 2;
    return name=="label" || name=="field" ? 3 : 0;
}

unsigned sequence_closure_arity(std::string_view name) {
    if (name=="compose1") return 2;
    return name=="curry2" || name=="uncurry2" || name=="flip2" ? 1 : 0;
}

unsigned ui_meta_member_arity(std::string_view name) {
    if (name=="ui-request-data" || name=="meta-variable?" || name=="meta-runtime-type" ||
        name=="meta-integer-op?" || name=="meta-type-of" || name=="meta-index-lens" ||
        name=="meta-typed-code" || name=="meta-syntax-repeat?" || name=="meta-syntax-class-pattern?" ||
        name=="meta-syntax-template-variables" || name=="meta-cps-return" ||
        name=="meta-coroutine-driver" || name=="meta-coroutine-plain") return 1;
    if (name=="meta-headed?" || name=="meta-assoc" || name=="meta-equal?" ||
        name=="meta-control-marker?" || name=="meta-pattern-all?" || name=="meta-pattern-drop" ||
        name=="meta-pattern-take" || name=="meta-lens" || name=="lens-get" ||
        name=="lens-compose" || name=="meta-typed" || name=="meta-syntax-class?" ||
        name=="meta-substitute" || name=="meta-rewrite-once" || name=="meta-pass" ||
        name=="meta-language" || name=="meta-lint" || name=="meta-refactor" ||
        name=="meta-around" || name=="meta-syntax-ranks" || name=="meta-syntax-unique-ranks" ||
        name=="meta-syntax-merge" || name=="meta-syntax-capture" || name=="meta-syntax-template-drivers" ||
        name=="meta-syntax-template-repeat" || name=="meta-syntax-template" || name=="meta-schema-class" ||
        name=="meta-schema-accessors" || name=="meta-slot-policy" || name=="meta-cps-bind" ||
        name=="meta-service-binding" || name=="meta-coroutine" || name=="syntax-parameter") return 2;
    if (name=="ui-choice" || name=="meta-get" || name=="meta-put" || name=="lens-set" ||
        name=="meta-match" || name=="meta-rewrite-tree" || name=="meta-rewrite" || name=="meta-rule" ||
        name=="meta-pipeline" || name=="meta-pipeline-trace" || name=="meta-transform-module" ||
        name=="meta-language-expand" || name=="meta-syntax-match-items" || name=="meta-syntax-match" ||
        name=="meta-syntax-template-index" || name=="meta-effect") return 3;
    if (name=="meta-perform" || name=="meta-set-slot") return 4;
    if (name=="meta-syntax-match-repeat") return 5;
    if (name=="ui-prompt") return 4;
    return name=="ui-selection-button" ? 5 : 0;
}

bool sequence_name(const Value& value) {
    const auto* name=std::get_if<Symbol>(&value.data);
    return name && !name->lexical_context;
}

bool checked_quoted_datum(const Value& datum,unsigned& budget,unsigned depth=0) {
    if (!budget || depth>=24) return false;
    --budget;
    if (const auto* pair=std::get_if<Pair>(&datum.data))
        return *pair && checked_quoted_datum((*pair)->head,budget,depth+1) &&
            checked_quoted_datum((*pair)->tail,budget,depth+1);
    return sequence_name(datum) || std::holds_alternative<Nil>(datum.data) ||
        std::holds_alternative<std::int64_t>(datum.data) || std::holds_alternative<bool>(datum.data) ||
        std::holds_alternative<Text>(datum.data);
}

bool sequence_value(const Value& source,const List& locals,std::set<std::string>& targets,unsigned depth=0) {
    if (depth>=30) return false;
    if (std::holds_alternative<Nil>(source.data) || std::holds_alternative<Unit>(source.data) ||
        std::holds_alternative<bool>(source.data) || std::holds_alternative<std::int64_t>(source.data) ||
        std::holds_alternative<Text>(source.data)) return true;
    if (sequence_name(source)) {
        if (std::find(locals.begin(),locals.end(),source)!=locals.end()) return true;
        const auto free=symbol(source);
        if (free=="vector+" || free=="UiChoiceRequest" || free=="UiPromptRequest") {
            targets.insert(free);
            return true;
        }
        return free=="list" || free=="number?" || free=="+" || free=="-" || free=="*" ||
            free=="text+" || free=="append";
    }
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return false;
    const auto form=list(source);
    const auto operand=[&](const Value& value) { return sequence_value(value,locals,targets,depth+1); };
    if (!sequence_name(form[0])) {
        if (!is_list(form[0]) || !std::holds_alternative<Pair>(form[0].data) ||
            form.size()!=2 || !operand(form[0])) return false;
        return operand(form[1]);
    }
    const auto op=symbol(form[0]);
    if (op=="error") return form.size()==2 && std::holds_alternative<Text>(form[1].data);
    if (op=="quote") {
        unsigned budget=128;
        return form.size()==2 && checked_quoted_datum(form[1],budget);
    }
    if (op=="fn") {
        if (form.size()<3 || form.size()>5 || !is_list(form[1])) return false;
        const auto params=list(form[1]);
        if (params.size()>2 || !std::all_of(params.begin(),params.end(),sequence_name)) return false;
        auto inner=locals;
        inner.insert(inner.end(),params.begin(),params.end());
        return std::all_of(form.begin()+2,form.end(),[&](const Value& value) {
            return sequence_value(value,inner,targets,depth+1);
        });
    }
    if (op=="let" || op=="let-values") {
        if (form.size()<3 || form.size()>5 || !is_list(form[1])) return false;
        const auto bindings=list(form[1]);
        if (bindings.empty() || bindings.size()>2) return false;
        auto inner=locals;
        for (const auto& entry:bindings) {
            if (!is_list(entry)) return false;
            const auto binding=list(entry);
            if (binding.size()!=2 || !operand(binding[1])) return false;
            if (op=="let") {
                if (!sequence_name(binding[0])) return false;
                inner.push_back(binding[0]);
            } else {
                if (!is_list(binding[0])) return false;
                const auto names=list(binding[0]);
                if (names.size()!=2 || !std::all_of(names.begin(),names.end(),sequence_name)) return false;
                inner.insert(inner.end(),names.begin(),names.end());
            }
        }
        return std::all_of(form.begin()+2,form.end(),[&](const Value& value) {
            return sequence_value(value,inner,targets,depth+1);
        });
    }
    const auto sequence_arity=sequence_member_arity(op);
    const auto linalg_arity=linalg_member_arity(op);
    const auto editor_arity=editor_member_arity(op);
    const auto layout_arity=layout_member_arity(op);
    if (const auto arity=sequence_arity ? sequence_arity : linalg_arity ? linalg_arity :
        editor_arity ? editor_arity : layout_arity ? layout_arity : ui_meta_member_arity(op)) {
        if (form.size()!=arity+1) return false;
        targets.insert(op);
    } else if (op=="set") {
        if (form.size()!=3 || std::find(locals.begin(),locals.end(),form[1])==locals.end()) return false;
    } else if (std::find(locals.begin(),locals.end(),form[0])!=locals.end()) {
        if (form.size()>3) return false;
    } else if (op=="list" || op=="do") {
        if (form.size()>8) return false;
    } else if (op=="filter" || op=="apply") {
        if (form.size()!=3) return false;
    } else if (op=="map") {
        if (form.size()!=3 && form.size()!=4) return false;
    } else if (op=="funcall") {
        if (form.size()<2 || form.size()>6) return false;
    } else if (op=="syntax-context") {
        if (form.size()!=1) return false;
    } else if (op=="new") {
        if (form.size()<2 || form.size()>9) return false;
    } else if (op=="text+") {
        if (form.size()<2 || form.size()>4) return false;
    } else {
        const auto fixed_arity=op=="if" || op=="reduce" || op=="text-slice" || op=="with-at" ||
            op=="set-slot" ? 3u :
            (op=="car" || op=="cdr" || op=="null?" || op=="list?" || op=="reverse" ||
             op=="not" || op=="length" || op=="sqrt" || op=="vector?" || op=="vector->list" ||
             op=="text-length" || op=="range" || op=="symbol?" || op=="cons?" ||
             op=="integer?" || op=="number?" || op=="string?" || op=="read") ? 1u :
            (op=="cons" || op=="+" || op=="-" || op=="*" || op=="<" || op=="=" ||
             op=="values" || op=="at" || op=="eq?" || op==">" || op=="text-find" ||
             op=="text-prefix?" || op=="append" || op=="slot") ? 2u : 0u;
        if (!fixed_arity || form.size()!=fixed_arity+1) return false;
    }
    return std::all_of(form.begin()+1,form.end(),operand);
}

bool sequence_definition(const Value& source,std::set<std::string>& targets) {
    if (!headed(source,"defn") || !is_list(source)) return false;
    const auto declaration=list(source);
    if (declaration.size()!=4 || !sequence_name(declaration[1]) || !is_list(declaration[2])) return false;
    const auto name=symbol(declaration[1]);
    const auto count=sequence_member_arity(name);
    const auto params=list(declaration[2]);
    if (!count || params.size()!=count || !std::all_of(params.begin(),params.end(),sequence_name)) return false;
    if (!sequence_value(declaration[3],params,targets)) return false;
    targets.erase(name);
    if (name=="enumerate") return targets==std::set<std::string>{"enumerate-step"};
    if (name=="iterator-collect") return targets==std::set<std::string>{"iterator-collect-step"};
    return targets.empty();
}
