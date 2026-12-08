bool original_meta_template(const Value& source) {
    static const auto definitions=list(read_one(R"LAXIS((
(defmacro defattribute (name parameters &body body)
    `(defn ,(read (text+ "meta-attribute-" name)) ,parameters ,@body))
(defmacro defderive (name parameters &body body)
    `(defn ,(read (text+ "meta-derive-" name)) ,parameters ,@body))
(defmacro deftyped-macro (name parameters &body body)
    `(defn ,(read (text+ "meta-typed-" name)) ,parameters ,@body))
(defmacro defstatic (name expression)
    `(def ,name ',(eval expression)))
(defmacro defspecialization (name definition constants)
    (meta-specialize name definition constants))
(defmacro defsyntax (name &body rules)
    (let ((arguments (gensym)))
        `(defmacro ,name (&rest ,arguments) (meta-syntax-choose ,arguments ',rules))))
(defmacro with-attributes (attributes definition)
    (reduce meta-apply-attribute attributes definition))
(defmacro defrewrite (name pattern replacement)
    `(def ,name (meta-rule ',pattern ',replacement (fn (bindings) true))))
(defmacro defnative-pass (name parameters &body body)
    `(def ,name (meta-pass ',name (fn ,parameters ,@body))))
(defmacro with-derivations (derivations definition)
    `(do ,definition ,@(map (fn (derivation) (meta-apply-derive definition derivation)) derivations)))
(defmacro with-control (&body body)
    (let ((handlers (gensym)))
        `(let ((,handlers nil))
            ,(control-sequence body '(fn (value) value) handlers))))
(defmacro with-effect-handlers (handlers &body body)
    (let ((context (gensym)))
        `(let ((,context ,handlers))
            ,(control-sequence body '(fn (value) value) context))))
(defmacro code (expression) (list 'quasiquote expression))
(defmacro compile-if (condition yes no)
    (if (eval condition) yes no))
(defmacro defaspect (name parameters &body body)
    `(defn ,name ,parameters ,@body))
(defmacro defcompiler-pass (name parameters &body body)
    `(def ,name (meta-pass ',name (fn ,parameters ,@body))))
(defmacro defcoroutine (name parameters &body body)
    `(defn ,name ,parameters
        (meta-coroutine-driver
            (fn () ,(meta-coroutine-sequence body (fn (value) `(list 'done ,value nil)))))))
(defmacro defelaborator (name parameters &body body)
    `(defcompiler-pass ,name ,parameters ,@body))
(defmacro defgenerated (name parameters types &body generator)
    (let ((cache (gensym)) (factory (gensym)) (arguments (gensym)) (signature (gensym)) (hit (gensym)) (implementation (gensym)))
        `(def ,name
            (let ((,cache nil) (,factory (fn (,types) ,@generator)))
                (fn ,parameters
                    (let ((,arguments (list ,@parameters)))
                        (let ((,signature (map meta-runtime-type ,arguments)))
                            (let ((,hit (meta-generated-cache-find ,signature ,cache)))
                                (if (null? ,hit)
                                    (let ((,implementation (eval (list 'fn ',parameters (funcall ,factory ,signature)))))
                                        (set ,cache (cons (list ,signature ,implementation) ,cache))
                                        (apply ,implementation ,arguments))
                                    (apply (at ,hit 1) ,arguments))))))))))
(defmacro define-menu (name title event &body choices)
    `(defn ,name () (choose-action ,title ,event ',choices)))
(defmacro deflanguage (name &body passes)
    `(def ,name (meta-language ',name (list ,@passes))))
(defmacro defschema (name slots)
    `(do ,(meta-schema-class name slots) ,@(meta-schema-accessors name slots)))
(defsetter slot (object key value)
    `(set-slot ,object ,key ,value))
(defmacro let-macro (bindings &body body)
    `(let ,(map (fn (binding) (list (car binding) (cons 'macro (cdr binding)))) bindings) ,@body))
(defmacro with-contract (precondition expression result-name postcondition)
    `(if ,precondition
        (let ((,result-name ,expression))
            (if ,postcondition ,result-name (error "Contract postcondition failed")))
        (error "Contract precondition failed")))
(defmacro with-resource (binding &body body)
    `(let ((,(car binding) ,(at binding 1)))
        (unwind-protect (do ,@body) (funcall ,(at binding 2) ,(car binding)))))
    ))LAXIS"));
    return std::find(definitions.begin(),definitions.end(),source)!=definitions.end();
}

std::string_view original_meta_invocation(const Value& source) {
    if (!is_list(source) || !std::holds_alternative<Pair>(source.data)) return {};
    const auto forms=list(source);
    if (forms.size()!=4 || !sequence_name(forms[1])) return {};
    const auto name=symbol(forms[1]);
    if (headed(source,"defattribute") && name=="traced") return "defattribute";
    if (headed(source,"defderive") && (name=="accessors" || name=="equality")) return "defderive";
    return {};
}

Action authenticate_meta_projection(const Form& raw,const Form& declaration,const Value& encoded) {
    const auto prefix=native::artifact::named_declaration_prefix(declaration.ast);
    if (!prefix) throw Error("missing original checked meta declaration template");
    const auto projected=native::artifact::project_named_declaration(raw.ast,*prefix,declaration.ast);
    std::set<std::string> dependencies;
    if (!original_meta_attribute_or_property(projected,dependencies))
        throw Error("unsupported native meta projection source");
    dependencies.insert(symbol(list(declaration.ast)[1]));
    auto source=declaration.legacy_padded();
    if (raw.end<=source.size()) throw Error("invalid meta projection extent");
    raw.append_legacy_tail(source);
    const auto fields=list(encoded);
    if (fields.size()!=2 || fields[0]!=Value(Symbol{"artifact"}))
        throw Error("missing prepared meta projection");
    const auto bytes=octets(fields[1]);
    const auto magic=native::artifact::mixed_module_magic;
    if (!native::artifact::has_magic(bytes,magic)) throw Error("expected native meta projection record");
    auto header=std::span<const std::uint8_t>(bytes).subspan(magic.size());
    const auto size=native::artifact::take_u32(header);
    if (native::artifact::take_u32(header)!=2 || size!=source.size() || size>header.size() ||
        std::string_view(reinterpret_cast<const char*>(header.data()),size)!=source)
        throw Error("meta projection differs from original source");
    auto checked=native::verify_pair_file_artifact(bytes);
    if (checked.size()!=2 || checked[0].source!=declaration.ast || !checked[0].initializer ||
        !checked[0].initializer->template_macro || checked[1].source!=projected ||
        checked[1].initializer || checked[1].program.saved_phase_entry)
        throw Error("invalid independently verified meta projection");
    return {projected,{},std::move(checked[1]),true,std::move(dependencies)};
}
