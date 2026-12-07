// Security-relevant admission is intentionally independent of the LAXIS
// grouping pass. The stock verifier authenticates method code and records.
const List& original_ui_request_group() {
    static const auto definitions=list(read_one(R"LAXIS((
        (defclass UiRequest () (title event))
        (defclass UiChoiceRequest (UiRequest) (choices))
        (defclass UiPromptRequest (UiRequest) (hint initial))
        (defgeneric ui-request-data (request))
        (defmethod ui-request-data ((request UiChoiceRequest))
            (list "choose" (slot request 'title) (slot request 'event) (slot request 'choices)))
        (defmethod ui-request-data ((request UiPromptRequest))
            (list "prompt" (slot request 'title) (slot request 'event) (slot request 'hint) (slot request 'initial)))
    ))LAXIS"));
    return definitions;
}

std::vector<Verified> authenticate_ui_group(const std::vector<Form>& forms,const List& code,std::size_t start) {
    const auto& expected=original_ui_request_group();
    if (expected.size()>forms.size()-start || expected.size()>code.size()-start)
        throw Error("incomplete UI native declaration group");
    std::string source=forms[start].text;
    for (std::size_t n=0;n<expected.size();++n) {
        const auto& fragment=forms[start+n];
        if (fragment.ast!=expected[n]) throw Error("UI declaration differs from the original group");
        if (!n) continue;
        if (code[start+n]!=Value(List{Symbol{"artifact"},Nil{}}) || fragment.text.size()<source.size())
            throw Error("invalid UI native continuation");
        source.append(fragment.text,source.size());
    }
    const auto record=list(code[start]);
    if (record.size()!=2 || record[0]!=Value(Symbol{"artifact"})) throw Error("missing prepared UI group");
    const auto bytes=octets(record[1]);
    const auto magic=native::artifact::mixed_module_magic;
    if (!native::artifact::has_magic(bytes,magic)) throw Error("expected a mixed UI native artifact");
    auto header=std::span<const std::uint8_t>(bytes).subspan(magic.size());
    const auto size=native::artifact::take_u32(header);
    const auto count=native::artifact::take_u32(header);
    if (size!=source.size() || size>header.size() || count!=expected.size() ||
        std::string_view(reinterpret_cast<const char*>(header.data()),size)!=source)
        throw Error("UI native group source differs from trusted declarations");
    auto verified=native::verify_pair_file_artifact(bytes);
    if (verified.size()!=expected.size()) throw Error("invalid authenticated UI group size");
    for (std::size_t n=0;n<expected.size();++n)
        if (!verified[n].initializer || verified[n].source!=expected[n])
            throw Error("invalid authenticated UI declaration");
    return verified;
}
