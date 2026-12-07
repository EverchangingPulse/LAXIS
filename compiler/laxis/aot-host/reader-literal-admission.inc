// The shared Reader has already validated each digit, delimiter and tail.
// This gate admits the reader forms without performing a second parse.
bool radix_reader_literal(const Value& ast,std::string_view source) {
    if (!std::holds_alternative<std::int64_t>(ast.data)) return false;
    while (!source.empty()) {
        const auto first=source.front();
        if (first==' ' || first=='\t' || first=='\v' || first=='\f' || first=='\r' || first=='\n') {
            source.remove_prefix(1);
        } else if (first==';') {
            const auto newline=source.find('\n');
            if (newline==std::string_view::npos) return false;
            source.remove_prefix(newline+1);
        } else break;
    }
    if (!source.empty() && (source.front()=='-' || source.front()=='+')) source.remove_prefix(1);
    if (source.size()<3 || source[0]!='#') return false;
    switch (source[1]) {
        case 'B': case 'b':
        case 'O': case 'o':
        case 'X': case 'x': return true;
        default: return false;
    }
}

bool dotted_reader_literal(const Value& ast) {
    if (!headed(ast,"quote") || !is_list(ast)) return false;
    const auto quote=list(ast);
    if (quote.size()!=2 || !std::holds_alternative<Pair>(quote[1].data)) return false;
    bool improper=false;
    unsigned nodes=0;
    const auto visit=[&](auto&& self,const Value& datum,unsigned depth,bool in_tail)->bool {
        if (depth>=48 || ++nodes>128) return false;
        if (const auto* pair=std::get_if<Pair>(&datum.data))
            return self(self,(*pair)->head,depth+1,false) &&
                   self(self,(*pair)->tail,depth+1,true);
        if (in_tail && !std::holds_alternative<Nil>(datum.data)) improper=true;
        if (const auto* name=std::get_if<Symbol>(&datum.data)) return !name->lexical_context;
        return std::holds_alternative<Nil>(datum.data) || std::holds_alternative<Unit>(datum.data) ||
               std::holds_alternative<std::int64_t>(datum.data) || std::holds_alternative<double>(datum.data) ||
               std::holds_alternative<BigInt>(datum.data) || std::holds_alternative<bool>(datum.data) ||
               std::holds_alternative<Text>(datum.data);
    };
    return visit(visit,quote[1],0,false) && improper;
}

bool bounded_reader_literal(const Value& ast,std::string_view source) {
    return radix_reader_literal(ast,source) || dotted_reader_literal(ast);
}
