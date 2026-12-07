// Admit only the original contiguous UI macro-definition group; the stock
// verifier projects its calls from the trusted source, attaching macro origins.
const List& original_layout_container_group() {
    static const auto definitions=list(read_one(R"LAXIS((
        (defn node (kind weight role text event arg children)
            (list kind weight role text event arg children))
        (defmacro define-container (name kind)
            (quasiquote (defn (unquote name) (weight children)
                (node (unquote kind) weight "panel" "" "" "" children))))
        (define-container col "col")
        (define-container row "row")
        (define-container scroll "scroll")
        (define-container hscroll "hscroll")
    ))LAXIS"));
    return definitions;
}
bool original_layout_container_group_at(const std::vector<Form>& forms,std::size_t start) {
    const auto& expected=original_layout_container_group();
    return expected.size()<=forms.size()-start &&
        std::equal(expected.begin(),expected.end(),forms.begin()+start,
                   [](const auto& source,const auto& fragment) {return source==fragment.ast;});
}
std::vector<Verified> authenticate_layout_container_group(
    const std::vector<Form>& forms,const List& code,std::size_t start) {
    const auto& expected=original_layout_container_group();
    const auto count=expected.size();
    if (!original_layout_container_group_at(forms,start) || count>code.size()-start)
        throw Error("missing original container declarations");
    std::string source=forms[start].text;
    for (std::size_t n=1;n<count;++n) {
        const auto& fragment=forms[start+n].text;
        if (code[start+n]!=Value(List{Symbol{"artifact"},Nil{}}) || fragment.size()<source.size())
            throw Error("invalid container declaration continuation");
        source.append(fragment,source.size());
    }
    const auto record=list(code[start]);
    if (record.size()!=2 || record[0]!=Value(Symbol{"artifact"}))
        throw Error("missing prepared container declarations");
    const auto bytes=octets(record[1]);
    const auto magic=native::artifact::mixed_module_magic;
    if (!native::artifact::has_magic(bytes,magic)) throw Error("expected container declaration artifact");
    auto header=std::span<const std::uint8_t>(bytes).subspan(magic.size());
    const auto size=native::artifact::take_u32(header);
    if (native::artifact::take_u32(header)!=count || size!=source.size() || size>header.size() ||
        std::string_view(reinterpret_cast<const char*>(header.data()),size)!=source)
        throw Error("container artifact source differs from the original declarations");
    auto verified=native::verify_pair_file_artifact(bytes);
    if (verified.size()!=count) throw Error("invalid container declaration count");
    for (std::size_t n=0;n<count;++n) {
        const auto definition=n<2 ? expected[n] : native::artifact::project_ui_container(
            forms[start+n].ast,forms[start+1].ast);
        if (verified[n].source!=definition || static_cast<bool>(verified[n].initializer)!=(n==1))
            throw Error("invalid verified container declaration");
    }
    return verified;
}
