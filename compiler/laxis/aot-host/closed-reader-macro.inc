// Admit only verified closed arithmetic macro and integer-list reader forms.
bool closed_reader_macro_phase(const Value& source) {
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
    const auto addition_template=[&](const Value& parameters,const Value& body,
                                     std::string_view parameter,std::string_view quotation) {
        if (!exact(parameters,parameter,1) || !exact(body,quotation,2)) return false;
        const auto sum=list(body)[1];
        if (!exact(sum,"+",3)) return false;
        const auto args=list(sum);
        return exact(args[1],"unquote",2) && named(list(args[1])[1],parameter) && i64(args[2]);
    };
    if (exact(source,"let",3)) {
        const auto form=list(source);
        if (!is_list(form[1]) || !exact(form[2],"m",2) || !i64(list(form[2])[1])) return false;
        const auto bindings=list(form[1]);
        if (bindings.size()!=1 || !exact(bindings[0],"m",2)) return false;
        const auto closure=list(bindings[0])[1];
        if (!exact(closure,"macro",3)) return false;
        const auto fields=list(closure);
        return addition_template(fields[1],fields[2],"a","quasiquote");
    }
    if (!exact(source,"do",3)) return false;
    const auto form=list(source);
    if (exact(form[1],"defmacro",4)) {
        const auto def=list(form[1]);
        return named(def[1],"local-plus") && exact(form[2],"local-plus",2) &&
            i64(list(form[2])[1]) && addition_template(def[2],def[3],"x","hygienic-quote");
    }
    if (!exact(form[1],"defreader",4) || !exact(form[2],"eval",2)) return false;
    const auto def=list(form[1]);
    if (!named(def[1],"v") || !exact(def[2],"items",1) || !exact(def[3],"quasiquote",2)) return false;
    const auto body=list(def[3])[1];
    if (!exact(body,"list",2)) return false;
    const auto splice=list(body)[1];
    if (!exact(splice,"unquote-splicing",2) || !named(list(splice)[1],"items")) return false;
    const auto read=list(form[2])[1];
    if (!exact(read,"read",2)) return false;
    const auto operand=list(read)[1];
    const auto* text=std::get_if<Text>(&operand.data);
    if (!text) return false;
    const std::string_view content(*text->storage);
    if (content.size()<5 || content.size()>512 ||
        !content.starts_with("#@v(") || !content.ends_with(')')) return false;
    const auto interior=content.substr(4,content.size()-5);
    if (!native_pair::safe_literal_read_source(interior) ||
        interior.find_first_of("()[]")!=std::string_view::npos) return false;
    try {
        const auto values=list(native_pair::read_literal_syntax(content.substr(3)));
        return values.size()<=32 && std::all_of(values.begin(),values.end(),i64);
    } catch (const Error&) {
        return false;
    }
}
