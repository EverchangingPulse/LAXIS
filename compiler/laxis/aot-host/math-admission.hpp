// Included by module-set.cpp after its local headed helper. This is a source
// admission check only; the stock verifier still authenticates every word.
bool math_atom(const Value& source,const List& locals) {
    return std::holds_alternative<std::int64_t>(source.data) ||
        (std::holds_alternative<Symbol>(source.data) &&
         std::find(locals.begin(),locals.end(),source)!=locals.end());
}

bool math_leaf(const Value& source,const List& locals,unsigned depth) {
    if (depth>=24) return false;
    if (math_atom(source,locals)) return true;
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return false;
    const auto f=list(source);
    if (headed(source,"if")) {
        if (f.size()!=4) return false;
    } else if (f.size()!=3 || !(headed(source,"+") || headed(source,"-") ||
            headed(source,"*") || headed(source,"/") || headed(source,"%") ||
            headed(source,"<") || headed(source,">") || headed(source,"=") ||
            headed(source,"eq?"))) return false;
    return std::all_of(f.begin()+1,f.end(),[&](const Value& x) {
        return math_leaf(x,locals,depth+1);
    });
}

bool math_tail(const Value& form,const List& params,const std::string& owner,
               unsigned& edges,unsigned& imports,unsigned depth=0) {
    if (depth>=24) return false;
    if (headed(form,owner)) {
        const auto call=list(form);
        return ++edges==1 && call.size()==params.size()+1 &&
            std::all_of(call.begin()+1,call.end(),[&](const Value& arg) {
                return math_leaf(arg,params,depth+1);
            });
    }
    if (owner=="gcd" && headed(form,"math-abs")) {
        const auto call=list(form);
        return ++imports==1 && call.size()==2 &&
            std::find(params.begin(),params.end(),call[1])!=params.end();
    }
    if (headed(form,"if")) {
        const auto branch=list(form);
        return branch.size()==4 && math_leaf(branch[1],params,depth+1) &&
            math_tail(branch[2],params,owner,edges,imports,depth+1) &&
            math_tail(branch[3],params,owner,edges,imports,depth+1);
    }
    return math_leaf(form,params,depth+1);
}

bool math_power_wrapper(const Value& body,const List& params) {
    // Match the source contract structurally without inventing substitutes
    // for the original validation branches or rewriting the error messages.
    if (!headed(body,"if")) return false;
    const auto outer=list(body);
    if (outer.size()!=4 || !headed(outer[3],"if")) return false;
    const auto inner=list(outer[3]);
    const auto error_branch=[](const Value& expr) {
        if (!headed(expr,"error")) return false;
        const auto call=list(expr);
        return call.size()==2 && std::holds_alternative<Text>(call[1].data);
    };
    return inner.size()==4 &&
        outer[1]==Value(List{Symbol{"not"},List{Symbol{"integer?"},params[1]}}) &&
        error_branch(outer[2]) &&
        inner[1]==Value(List{Symbol{"<"},params[1],std::int64_t{0}}) &&
        error_branch(inner[2]) &&
        inner[3]==Value(List{Symbol{"power-step"},params[0],params[1],std::int64_t{1}});
}

bool extended_math_definition(const Value& form) {
    if (!headed(form,"defn")) return false;
    const auto fields=list(form);
    if (fields.size()!=4 || !std::holds_alternative<Symbol>(fields[1].data) ||
        !is_list(fields[2])) return false;
    const auto owner=symbol(fields[1]);
    if (owner!="mod" && owner!="gcd" && owner!="power-step" && owner!="power") return false;
    const auto params=list(fields[2]);
    if (params.size()!=(owner=="power-step" ? 3u : 2u) ||
        std::any_of(params.begin(),params.end(),[](const Value& v) {
            const auto* name=std::get_if<Symbol>(&v.data);
            return !name || name->lexical_context;
        })) return false;
    const auto& body=fields[3];
    if (owner=="power") return math_power_wrapper(body,params);
    if (owner!="mod") {
        unsigned edges=0,imports=0;
        return math_tail(body,params,owner,edges,imports) && edges==1 &&
            imports==(owner=="gcd" ? 1u : 0u);
    }
    if (!headed(body,"let")) return false;
    const auto scope=list(body);
    if (scope.size()!=3 || !is_list(scope[1])) return false;
    const auto bindings=list(scope[1]);
    if (bindings.size()!=1 || !is_list(bindings[0])) return false;
    const auto binding=list(bindings[0]);
    if (binding.size()!=2 || !std::holds_alternative<Symbol>(binding[0].data) ||
        std::find(params.begin(),params.end(),binding[0])!=params.end() ||
        !math_leaf(binding[1],params,0)) return false;
    auto locals=params;
    locals.push_back(binding[0]);
    return math_leaf(scope[2],locals,0);
}

unsigned extended_math_import_arity(const Value& form) {
    if (headed(form,"power-step")) return 3;
    if (headed(form,"mod") || headed(form,"gcd") || headed(form,"power")) return 2;
    return 0;
}
