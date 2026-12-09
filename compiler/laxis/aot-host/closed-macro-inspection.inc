// Admit only the saved syntax quotation and local-plus macro operations
// emitted by the LAXIS rewrite. The existing verifier derives exact bytes.
bool closed_macro_inspection_phase(const Value& source) {
    const auto exact = [](const Value& form,std::string_view name,std::size_t n) {
        return headed(form,name) && is_list(form) && list(form).size()==n;
    };
    const auto named = [](const Value& value,std::string_view name) {
        const auto* id=std::get_if<Symbol>(&value.data);
        return id && !id->lexical_context && id->name()==name;
    };
    const auto i64 = [](const Value& value) {
        return std::holds_alternative<std::int64_t>(value.data);
    };
    const auto quoted_name=[&](const Value& form,std::string_view name) {
        return exact(form,"quote",2) && named(list(form)[1],name);
    };
    const auto literal_template=[&](const Value& parameters,const Value& form) {
        if (!exact(parameters,"x",1) || !exact(form,"quasiquote",2)) return false;
        const auto sum=list(form)[1];
        if (!exact(sum,"+",3)) return false;
        const auto args=list(sum);
        return exact(args[1],"unquote",2) && named(list(args[1])[1],"x") && i64(args[2]);
    };
    const auto local_definition=[&](const Value& form) {
        if (!exact(form,"defmacro",4)) return false;
        const auto fields=list(form);
        return named(fields[1],"local-plus") && literal_template(fields[2],fields[3]);
    };
    const auto raw_arguments=[&](const Value& form) {
        if (!exact(form,"macro-transform",3)) return false;
        const auto quote=list(form)[2];
        if (!exact(quote,"quote",2)) return false;
        const auto data=list(quote)[1];
        return std::holds_alternative<Pair>(data.data) &&
            std::holds_alternative<Nil>(cdr(data).data) && i64(car(data));
    };
    if (exact(source,"syntax-quote",2)) {
        unsigned count=0;
        const auto literal=[&](auto&& self,const Value& value,unsigned depth)->bool {
            if (depth>=64 || ++count>127) return false;
            if (std::holds_alternative<Nil>(value.data) || i64(value)) return true;
            return std::holds_alternative<Pair>(value.data) &&
                self(self,car(value),depth+1) && self(self,cdr(value),depth+1);
        };
        return literal(literal,list(source)[1],0);
    }
    if (raw_arguments(source)) {
        const auto macro=list(source)[1];
        if (!exact(macro,"macro",3)) return false;
        const auto fields=list(macro);
        return literal_template(fields[1],fields[2]);
    }
    if (!exact(source,"do",3)) return false;
    const auto form=list(source);
    if (!local_definition(form[1])) return false;
    const auto& query=form[2];
    if (exact(query,"macro?",2)) return quoted_name(list(query)[1],"local-plus");
    if (exact(query,"macroexpand-1",2) || exact(query,"macroexpand",2)) {
        const auto quote=list(query)[1];
        if (!exact(quote,"quote",2)) return false;
        const auto call=list(quote)[1];
        return exact(call,"local-plus",2) && i64(list(call)[1]);
    }
    if (!raw_arguments(query)) return false;
    const auto lookup=list(query)[1];
    return exact(lookup,"macro-function",2) && quoted_name(list(lookup)[1],"local-plus");
}
