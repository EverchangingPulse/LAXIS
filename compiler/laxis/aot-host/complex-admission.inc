// Admit only the original complex member family and its small lexical
// expression language. The existing verifier still authenticates every word.
unsigned complex_member_arity(std::string_view name) {
    if (name=="complex-real" || name=="complex-imag" || name=="complex-conjugate" ||
        name=="complex-norm2") return 1;
    if (name=="complex" || name=="complex+" || name=="complex-" || name=="complex*" || name=="complex/" || name=="rational" ||
        name=="rational+" || name=="rational*" || name=="rational-" || name=="rational/" || name=="gcd") return 2;
    return 0;
}

bool complex_value(const Value& value,const List& locals,std::set<std::string>& targets,unsigned depth=0) {
    if (depth>=24) return false;
    if (std::holds_alternative<std::int64_t>(value.data) || std::holds_alternative<BigInt>(value.data) ||
        std::holds_alternative<double>(value.data)) return true;
    if (const auto* name=std::get_if<Symbol>(&value.data))
        return !name->lexical_context && std::find(locals.begin(),locals.end(),value)!=locals.end();
    if (!std::holds_alternative<Pair>(value.data) || !is_list(value)) return false;
    const auto form=list(value);
    const auto* op=std::get_if<Symbol>(&form[0].data);
    if (!op || op->lexical_context) return false;
    const auto& name=op->name();
    if (name=="let") {
        if (form.size()!=3 || !is_list(form[1])) return false;
        const auto bindings=list(form[1]);
        if (bindings.empty() || bindings.size()>2) return false;
        auto inner=locals;
        for (const auto& entry:bindings) {
            if (!is_list(entry)) return false;
            const auto binding=list(entry);
            if (binding.size()!=2 || !std::holds_alternative<Symbol>(binding[0].data) ||
                !complex_value(binding[1],locals,targets,depth+1)) return false;
            inner.push_back(binding[0]);
        }
        return complex_value(form[2],inner,targets,depth+1);
    }
    if (name=="error") return form.size()==2 && std::holds_alternative<Text>(form[1].data);
    if (const auto arity=complex_member_arity(name)) {
        if (form.size()!=arity+1) return false;
        targets.insert(name);
    } else if (name=="list") {
        if (form.size()>9) return false;
    } else {
        const auto fixed_arity=name=="if" ? 3u : (name=="car" || name=="number?" || name=="bigint" ? 1u :
            (name=="at" || name=="+" || name=="-" || name=="*" ||
             name=="/" || name=="=" || name=="<") ? 2u : 0u);
        if (!fixed_arity || form.size()!=fixed_arity+1) return false;
    }
    return std::all_of(form.begin()+1,form.end(),[&](const Value& argument) {
        return complex_value(argument,locals,targets,depth+1);
    });
}

bool complex_definition(const Value& source,std::set<std::string>& targets) {
    if (!headed(source,"defn") || !is_list(source)) return false;
    const auto declaration=list(source);
    if (declaration.size()!=4 || !is_list(declaration[2])) return false;
    const auto* name=std::get_if<Symbol>(&declaration[1].data);
    if (!name || name->lexical_context) return false;
    const auto count=complex_member_arity(name->name());
    const auto params=list(declaration[2]);
    if (!count || name->name()=="gcd" || params.size()!=count ||
        !std::all_of(params.begin(),params.end(),[](const Value& arg) {
            const auto* symbol=std::get_if<Symbol>(&arg.data);
            return symbol && !symbol->lexical_context;
        })) return false;
    if (!complex_value(declaration[3],params,targets)) return false;
    const auto& member=name->name();
    if (member=="rational") return targets==std::set<std::string>{"gcd"};
    if (member=="rational+" || member=="rational*" || member=="rational/")
        return targets==std::set<std::string>{"rational"};
    if (member=="rational-") return targets==std::set<std::string>{"rational+"};
    if (member=="complex/") return targets==std::set<std::string>{"complex","complex*","complex-conjugate","complex-norm2"};
    return targets.empty() || (member!="complex" && targets==std::set<std::string>{"complex"});
}

bool complex_expression(const Value& source,std::set<std::string>& targets) {
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return false;
    return complex_value(source,{},targets) && !targets.empty();
}
