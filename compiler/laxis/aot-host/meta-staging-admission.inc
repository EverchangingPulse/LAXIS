bool original_meta_staging(const Value& source,std::set<std::string>& members) {
    static const auto definitions=list(read_one(R"LAXIS((
(defn meta-compile-pipeline (definition context passes)
    (try (list true (native-emit-ir (native-ir (meta-pipeline (macroexpand-all definition) context passes))))
        (catch error condition (list false (text+ "Native unsupported: " (ex-message condition))))))
(defn meta-stage-compile (definition)
    (try (list true (native-emit-ir (native-ir (macroexpand-all definition))))
        (catch error condition (list false (text+ "Native unsupported: " (ex-message condition))))))
(defn meta-stage-run (expression) (eval expression))
(defn meta-coroutine-expression (expression next)
    (if (meta-headed? expression 'yield)
        (if (= (length expression) 2)
            `(list 'yield ,(meta-coroutine-plain (at expression 1)) (fn () ,(funcall next 'unit)))
            (error "yield requires one expression"))
        (if (meta-headed? expression 'do) (meta-coroutine-sequence (cdr expression) next)
            (if (meta-headed? expression 'if)
                `(if ,(meta-coroutine-plain (at expression 1))
                    ,(meta-coroutine-expression (at expression 2) next)
                    ,(meta-coroutine-expression (at expression 3) next))
                (if (meta-headed? expression 'let)
                    (let ((continuation (gensym)) (value (gensym)))
                        `(let ((,continuation (fn (,value) ,(funcall next value))))
                            (let ,(meta-coroutine-plain (at expression 1))
                                ,(meta-coroutine-sequence (cdr (cdr expression))
                                    (fn (result) `(funcall ,continuation ,result))))))
                    (if (meta-headed? expression 'loop)
                        (let ((again (gensym)) (last (gensym)) (result (gensym)))
                            `(let ((,again nil))
                                (set ,again (fn (,last)
                                    (if ,(meta-coroutine-plain (at expression 1))
                                        ,(meta-coroutine-sequence (cdr (cdr expression)) (fn (value) `(funcall ,again ,value)))
                                        ,(funcall next last))))
                                (funcall ,again unit)))
                        (let ((value (gensym))) `(let ((,value ,(meta-coroutine-plain expression))) ,(funcall next value)))))))))
(defn meta-coroutine-sequence (forms next)
    (if (null? forms) (funcall next 'unit)
        (if (null? (cdr forms)) (meta-coroutine-expression (car forms) next)
            (meta-coroutine-expression (car forms) (fn (ignored) (meta-coroutine-sequence (cdr forms) next))))))
(defn meta-syntax-choose (arguments rules)
    (if (null? rules) (error "No matching syntax pattern")
        (let ((rule (car rules)))
            (if (if (= (length rule) 2) true (= (length rule) 3))
                (let ((matched (meta-syntax-match (car rule) arguments nil)))
                    (if (if (car matched)
                            (if (= (length rule) 2) true (funcall (eval (at rule 2)) (at matched 1))) false)
                        (meta-syntax-template (at rule 1) (at matched 1))
                        (meta-syntax-choose arguments (cdr rules))))
                (error "Syntax rule requires pattern, template and optional guard")))))
(defn native-pass-run (ir context passes)
    (if (null? passes) ir
        (let ((next (funcall (at (car passes) 1) ir context)))
            (native-emit-ir next)
            (native-pass-run next context (cdr passes)))))
(defn native-compile-pipeline (definition context passes)
    (native-emit-ir (native-pass-run (native-ir (macroexpand-all definition)) context passes)))
    ))LAXIS"));
    if (std::find(definitions.begin(),definitions.end(),source)==definitions.end()) return false;
    const auto name=symbol(list(source)[1]);
    if (name=="meta-compile-pipeline") members={"meta-pipeline"};
    if (name=="meta-coroutine-expression") members={"meta-coroutine-plain","meta-headed?","meta-coroutine-sequence"};
    if (name=="meta-coroutine-sequence") members={"meta-coroutine-expression"};
    if (name=="meta-syntax-choose") members={"meta-syntax-match","meta-syntax-template"};
    if (name=="native-compile-pipeline") members={"native-pass-run"};
    return true;
}
