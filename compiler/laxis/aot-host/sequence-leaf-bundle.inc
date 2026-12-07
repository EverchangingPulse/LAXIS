constexpr std::string_view sequence_leaf_bundle_key="!laxis-original-isolated-sequence-leaves!";
constexpr std::array<std::string_view,2> sequence_leaf_names={"drop","take-step"};
using SequenceLeafPrograms=std::array<native::PairProgram,2>;
bool uses_sequence_leaves(const Sources& sources) {
    if (sources.contains(std::string(sequence_leaf_bundle_key))) throw Error("reserved sequence leaf module name");
    for (const auto& [key,source]:sources)
        for (const auto& form:split_forms(source))
            if (headed(form.ast,"defn")) {
                const auto f=list(form.ast);
                if (f.size()>1 && f[1]==Value(Symbol{"parallel-map-part"})) return true;
            }
    return false;
}
Value emit_sequence_leaves(Runtime& compiler,Environment& env) {
    List artifacts;
    const auto emit=env.get("arm64-emit-worker-leaf");
    for (const auto name:sequence_leaf_names) {
        const auto text=repr(sequence_partition_definition(name));
        artifacts.emplace_back(List{Symbol{"artifact"},compiler.invoke(emit,{text},env)});
    }
    return List{std::string(sequence_leaf_bundle_key),std::move(artifacts)};
}
SequenceLeafPrograms authenticate_sequence_leaves(const Value& image) {
    const auto records=list(image);
    if (records.size()!=sequence_leaf_names.size()) throw Error("incomplete isolated worker leaves");
    SequenceLeafPrograms programs;
    for (std::size_t n=0;n<records.size();++n) {
        const auto record=list(records[n]);
        if (record.size()!=2 || record[0]!=Value(Symbol{"artifact"}))
            throw Error("missing prepared isolated worker leaf");
        const auto data=octets(record[1]);
        const auto magic=native::artifact::magic;
        if (!native::artifact::has_magic(data,magic)) throw Error("invalid worker leaf format");
        auto header=std::span<const std::uint8_t>(data).subspan(magic.size());
        const auto size=native::artifact::take_u32(header);
        const auto words=native::artifact::take_u32(header);
        const auto slots=native::artifact::take_u32(header);
        const auto result=native::artifact::take_u32(header);
        const auto deps=native::artifact::take_u32(header);
        const auto& original=sequence_partition_definition(sequence_leaf_names[n]);
        const auto original_text=repr(original);
        if (!words || words>native::artifact::word_limit || size!=original_text.size() ||
            header.size()!=size+4*std::size_t(words) ||
            std::string_view(reinterpret_cast<const char*>(header.data()),size)!=original_text)
            throw Error("isolated worker leaf source differs from the original");
        header=header.subspan(size);
        // Verifier only: never compile in worker activation or invocation.
        auto checked=native::compile_isolated_self_tail(original);
        if (checked.words.size()!=words || checked.slots!=slots || checked.result_slot!=result ||
            checked.dependencies!=deps)
            throw Error("isolated worker leaf metadata differs from the verifier");
        for (const auto word:checked.words)
            if (native::artifact::take_u32(header)!=word) throw Error("isolated worker leaf differs from verified code");
        programs[n]=std::move(checked);
    }
    return programs;
}
