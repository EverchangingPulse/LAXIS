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
bool exact_layout_declaration_group_at(const List& expected,const std::vector<Form>& forms,std::size_t start) {
    return expected.size()<=forms.size()-start &&
        std::equal(expected.begin(),expected.end(),forms.begin()+start,
                   [](const auto& source,const auto& fragment) {return source==fragment.ast;});
}
bool original_layout_container_group_at(const std::vector<Form>& forms,std::size_t start) {
    return exact_layout_declaration_group_at(original_layout_container_group(),forms,start);
}
std::vector<Verified> authenticate_layout_container_group(
    const std::vector<Form>& forms,const List& code,std::size_t start) {
    const auto& expected=original_layout_container_group();
    const auto count=expected.size();
    if (!original_layout_container_group_at(forms,start) || count>code.size()-start)
        throw Error("missing original container declarations");
    std::string source=forms[start].legacy_padded();
    for (std::size_t n=1;n<count;++n) {
        const auto& fragment=forms[start+n];
        if (code[start+n]!=Value(List{Symbol{"artifact"},Nil{}}) || fragment.end<source.size())
            throw Error("invalid container declaration continuation");
        fragment.append_legacy_tail(source);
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


// Retain declarations in their physical order, including helper functions
// between methods. The ordinary mixed-module verifier checks all code;
// activation stages the classes, generic tables and methods together.
const List& original_layout_edit_group() {
    static const auto definitions=list(read_one(R"LAXIS((
(defclass LayoutEdit () ())
(defclass LayoutMove (LayoutEdit) (source target mode element))
(defclass LayoutResize (LayoutEdit) (target size))
(defgeneric ld-transform-node (edit node path))
(defgeneric ld-transform-child (edit node path))
(defgeneric ld-edit-error (edit doc))
(defn ld-child-path (path index) (append path (list (+ index 2))))
(defn ld-append-transformed (out nodes)
  (if (null? nodes) unit (do (array-list-add! out (car nodes)) (ld-append-transformed out (cdr nodes)))))
(defn ld-collect-transformed (edit children path index out)
  (if (null? children) unit
    (do (ld-append-transformed out (ld-transform-child edit (car children) (ld-child-path path index)))
      (ld-collect-transformed edit (cdr children) path (+ index 1) out))))
(defn ld-map-children (edit node path)
  (let ((children (ld-children node)))
    (if (null? children) node
      (let ((out (array-list)))
        (ld-collect-transformed edit children path 0 out)
        (append (list (car node) (at node 1)) (array-list->list out))))))
(defmethod ld-transform-child ((edit LayoutEdit) node path)
  (list (ld-transform-node edit node path)))
(defmethod ld-transform-child ((edit LayoutMove) node path)
  (if (= path (slot edit 'source)) nil
    (let ((child (ld-transform-node edit node path)))
      (if (= path (slot edit 'target))
        (if (eq? (slot edit 'mode) 'before) (list (slot edit 'element) child)
          (if (eq? (slot edit 'mode) 'after) (list child (slot edit 'element)) (list child)))
        (list child)))))
(defmethod ld-transform-node ((edit LayoutMove) node path)
  (let ((updated (ld-map-children edit node path)))
    (if (if (= path (slot edit 'target)) (eq? (slot edit 'mode) 'inside) false)
      (append updated (list (slot edit 'element))) updated)))
(defn ld-set-size (node size)
  (if (eq? (car node) 'when) (with-at node 2 (ld-set-size (at node 2) size)) (with-at node 1 size)))
(defmethod ld-transform-node ((edit LayoutResize) node path)
  (if (= path (slot edit 'target)) (ld-set-size node (slot edit 'size)) (ld-map-children edit node path)))
(defn ld-transform-document (edit doc)
  (cons 'layout (map (fn (section) (if (eq? (car section) 'styles) section (list (car section) (ld-transform-node edit (at section 1) (list (car section)))))) (cdr doc))))
(defn ld-drop-target? (doc target mode)
  (if (eq? mode 'inside) (ld-container? (ld-find doc target))
    (if (member? mode '(before after))
      (if (null? (cdr target)) false (not (ld-conditional-child? doc target))) false)))
(defmethod ld-edit-error ((edit LayoutMove) doc)
  (let ((source (slot edit 'source)) (target (slot edit 'target)))
    (if (not (if (ld-path? source) (ld-path? target) false)) "Invalid layout paths"
      (if (if (null? (cdr source)) true (if (null? (ld-find doc source)) true (if (null? (ld-find doc target)) true (ld-prefix? source target))))
        "Move rejected: root, missing element or descendant"
        (if (if (ld-conditional-child? doc source) true (not (ld-drop-target? doc target (slot edit 'mode))))
          "Move rejected: invalid drop target; move the conditional wrapper as a unit" nil)))))
(defmethod ld-edit-error ((edit LayoutResize) doc)
  (let ((target (slot edit 'target)))
    (if (if (ld-path? target) (layout-size? (slot edit 'size)) false)
      (if (null? (ld-find doc target)) "Resize rejected: select a sized node" nil)
      "Resize rejected: invalid path or size")))
))LAXIS"));
    return definitions;
}
bool compact_layout_edit_group_at(const std::vector<Form>& forms,std::size_t start) {
    const auto& first=forms[start];
    const auto& expected=original_layout_edit_group();
    return first.end>native::artifact::source_limit && first.ast.origin &&
        exact_layout_declaration_group_at(expected,forms,start) &&
        forms[start+expected.size()-1].end-first.expression_begin()<=native::artifact::source_limit;
}
