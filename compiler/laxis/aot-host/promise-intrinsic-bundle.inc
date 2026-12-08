constexpr std::string_view promise_bundle_key="!laxis-original-promise-programs!";
using PreparedPromiseBundle = std::vector<Verified>;

bool needs_prepared_promise(const Value& source,unsigned depth=0) {
    if (depth>=48) return false;
    if (const auto* name=std::get_if<Symbol>(&source.data)) {
        const auto& id=name->name();
        return !name->lexical_context &&
            (id=="make-promise" || id=="%make-forward-promise" || id=="force" ||
             id=="force-with-budget" || id=="lazy-list" || id=="lazy-take-step" ||
             id=="delay" || id=="delay-force");
    }
    if (const auto* pair=std::get_if<Pair>(&source.data))
        return *pair && !headed(source,"quote") && (needs_prepared_promise((*pair)->head,depth+1) ||
            needs_prepared_promise((*pair)->tail,depth+1));
    return false;
}

bool uses_prepared_promises(const Sources& sources) {
    if (sources.contains(std::string(promise_bundle_key))) throw Error("reserved Promise module name");
    for (const auto& [key,source]:sources) {
        for (const auto& form:split_forms(source))
            if (needs_prepared_promise(form.ast)) return true;
    }
    return false;
}

Value emit_promise_bundle(Runtime& compiler,Environment& env) {
    List artifacts;
    for (const auto& source:NativePairTraceAccess::original_promise_definitions(compiler))
        artifacts.emplace_back(List{Symbol{"artifact"},invoke_compiled_entry(compiler,env,"arm64-compile-file-port",{repr(source)})});
    return List{std::string(promise_bundle_key),std::move(artifacts)};
}

std::shared_ptr<const PreparedPromiseBundle> authenticate_promise_bundle(Runtime& reference,const Value& code) {
    const auto sources=NativePairTraceAccess::original_promise_definitions(reference);
    const auto records=list(code);
    if (sources.size()!=records.size()) throw Error("incomplete prepared Promise library");
    auto bundle=std::make_shared<PreparedPromiseBundle>();
    for (std::size_t n=0;n<sources.size();++n) {
        const auto record=list(records[n]);
        if (record.size()!=2 || record[0]!=Value(Symbol{"artifact"}))
            throw Error("missing prepared Promise member");
        auto member=native::verify_pair_machine_program(octets(record[1]),native::artifact::magic,false);
        if (member.source!=sources[n] || member.initializer || member.program.saved_phase_entry)
            throw Error("prepared Promise member differs from the original definition");
        bundle->push_back(std::move(member));
    }
    return bundle;
}
