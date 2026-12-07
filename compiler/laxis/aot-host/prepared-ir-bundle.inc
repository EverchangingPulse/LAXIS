constexpr std::string_view prepared_ir_key="!laxis-prepared-ir!";
struct PreparedIrRecord { Value source,ir,assembly; };
using PreparedIrBundle=std::vector<PreparedIrRecord>;

bool bounded_ir_source(const Value& source) {
    const auto i64=[](const Value& value) {return std::holds_alternative<std::int64_t>(value.data);};
    if (i64(source)) return true;
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source) || has_lexical_context(source)) return false;
    const auto form=list(source);
    if (form.size()==3 && headed(source,"+")) return i64(form[1]) && i64(form[2]);
    if (form.size()!=5 || !headed(source,"defn") || !sequence_name(form[1]) ||
        form[3]!=Value(Symbol{":i64"}) || !is_list(form[2]) || !is_list(form[4])) return false;
    const auto params=list(form[2]);
    if (params.size()!=1 || !is_list(params[0])) return false;
    const auto typed=list(params[0]), body=list(form[4]);
    return typed.size()==2 && sequence_name(typed[0]) && typed[1]==Value(Symbol{":i64"}) &&
        body.size()==3 && headed(form[4],"+") && body[1]==typed[0] && i64(body[2]);
}

List prepared_ir_sources(const Sources& sources) {
    if (sources.contains(std::string(prepared_ir_key))) throw Error("reserved prepared IR module name");
    List found;
    unsigned visited=0;
    const auto scan=[&](auto&& self,const Value& source,unsigned depth) -> void {
        if (depth>48 || ++visited>131072) throw Error("prepared IR source scan limit");
        if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return;
        const auto form=list(source);
        if (headed(source,"quote") || headed(source,"quasiquote") || headed(source,"syntax-quote")) return;
        if (form.size()>=2 && (headed(source,"native-ir") || headed(source,"native-compile-pipeline") ||
            headed(source,"meta-stage-compile") || headed(source,"meta-compile-pipeline"))) {
            const auto term=form[1];
            auto candidate=term;
            if (headed(term,"quote") && is_list(term)) {
                const auto q=list(term);
                if (q.size()==2) candidate=q[1];
            }
            if ((headed(term,"quote") || std::holds_alternative<std::int64_t>(term.data)) &&
                bounded_ir_source(candidate) && std::find(found.begin(),found.end(),candidate)==found.end()) {
                if (found.size()>=32) throw Error("too many prepared IR inputs");
                found.push_back(std::move(candidate));
            }
        }
        for (const auto& item:form) self(self,item,depth+1);
    };
    for (const auto& [key,source]:sources)
        for (const auto& form:split_forms(source)) scan(scan,form.ast,0);
    return found;
}

Value emit_prepared_ir(Runtime& compiler,Environment& env,const List& sources) {
    List artifacts;
    const auto build_ir=env.get("arm64-independent-native-ir");
    const auto assembly=env.get("arm64-independent-native-emit-ir");
    for (const auto& source:sources) {
        const auto ir=compiler.invoke(build_ir,{source},env);
        const auto text=compiler.invoke(assembly,{ir},env);
        const auto encoded=repr(List{source,ir,text});
        if (encoded.size()>65536) throw Error("prepared IR record size limit");
        List bytes;
        bytes.reserve(encoded.size());
        for (const unsigned char byte:encoded) bytes.emplace_back(static_cast<std::int64_t>(byte));
        artifacts.emplace_back(List{Symbol{"artifact"},std::move(bytes)});
    }
    return List{std::string(prepared_ir_key),std::move(artifacts)};
}

std::shared_ptr<const PreparedIrBundle> authenticate_prepared_ir(const List& sources,const Value& image) {
    const auto records=list(image);
    if (records.size()!=sources.size()) throw Error("incomplete prepared IR inputs");
    auto bundle=std::make_shared<PreparedIrBundle>();
    for (std::size_t n=0;n<sources.size();++n) {
        const auto record=list(records[n]);
        if (record.size()!=2 || record[0]!=Value(Symbol{"artifact"})) throw Error("missing prepared IR record");
        const auto bytes=octets(record[1]);
        if (bytes.empty() || bytes.size()>65536) throw Error("invalid prepared IR record length");
        const auto fields=list(read_one(std::string(bytes.begin(),bytes.end())));
        if (fields.size()!=3 || fields[0]!=sources[n] || !std::holds_alternative<Text>(fields[2].data))
            throw Error("prepared IR source differs from the original");
        // Compare with the unmodified stock implementation only as a verifier.
        // Neither the legacy IR builder nor the legacy assembly emitter is a
        // fallback in native execution.
        const auto expected=lisp::native_ir(sources[n]);
        if (fields[1]!=expected || as_text(fields[2])!=native_pair::native_ir_assembly(expected))
            throw Error("prepared IR or assembly differs from the verifier");
        bundle->push_back({fields[0],fields[1],fields[2]});
    }
    return bundle;
}

bool bounded_staging_expression(const Value& source,std::set<std::string>& members) {
    unsigned nodes=0;
    bool saw_stage=false;
    const auto visit=[&](auto&& self,const Value& value,unsigned depth)->bool {
        if (++nodes>160 || depth>16) return false;
        if (std::holds_alternative<Nil>(value.data) || std::holds_alternative<std::int64_t>(value.data)) return true;
        if (!is_list(value) || !std::holds_alternative<Pair>(value.data)) return false;
        const auto form=list(value);
        if (!std::holds_alternative<Symbol>(form.front().data) || has_lexical_context(form.front())) return false;
        const auto op=symbol(form.front());
        if (op=="quote") return form.size()==2 && bounded_ir_source(form[1]);
        if (op=="native-ir" || op=="native-emit-ir" || op=="native-pass-run" ||
            op=="native-compile-pipeline" || op=="meta-compile-pipeline" ||
            op=="meta-stage-compile" || op=="meta-stage-run") {
            saw_stage=true;
            const auto arity=(op=="native-pass-run" || op=="native-compile-pipeline" || op=="meta-compile-pipeline") ? 3u : 1u;
            if (form.size()!=arity+1) return false;
            if (op!="native-ir" && op!="native-emit-ir") members.insert(op);
        } else if (op=="car") {
            if (form.size()!=2) return false;
        } else if (op=="=" || op=="at") {
            if (form.size()!=3) return false;
        } else return false;
        return std::all_of(form.begin()+1,form.end(),[&](const auto& item){return self(self,item,depth+1);});
    };
    return visit(visit,source,0) && saw_stage;
}
