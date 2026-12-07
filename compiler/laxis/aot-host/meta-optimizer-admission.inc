bool original_meta_optimizer(const Value& source,std::set<std::string>& members) {
    static const auto definitions=list(read_one(R"LAXIS((
(defn meta-partial (expression constants depth)
    (if (= depth 0) (error "Partial evaluation nesting limit")
        (if (symbol? expression) (meta-get constants expression expression)
            (if (cons? expression)
                (if (meta-headed? expression 'if)
                    (if (= (length expression) 4)
                        (let ((condition (meta-partial (at expression 1) constants (- depth 1))))
                            (if (eq? condition true) (meta-partial (at expression 2) constants (- depth 1))
                                (if (eq? condition false) (meta-partial (at expression 3) constants (- depth 1))
                                    (list 'if condition (meta-partial (at expression 2) constants (- depth 1)) (meta-partial (at expression 3) constants (- depth 1))))))
                        (error "Invalid conditional"))
                    (if (if (meta-integer-op? (car expression)) (= (length expression) 3) false)
                        (let ((a (meta-partial (at expression 1) constants (- depth 1))) (b (meta-partial (at expression 2) constants (- depth 1))))
                            (if (if (integer? a) (integer? b) false)
                                (funcall (eval (car expression)) a b) (list (car expression) a b)))
                        (error "Partial evaluator supports pure binary integer operations and if only")))
                (if (integer? expression) expression (if (if (eq? expression true) true (eq? expression false)) expression (error "Unsupported partial evaluation value")))))))
(defn meta-specialize (name definition constants)
    (if (if (meta-headed? definition 'defn) (= (length definition) 5) false)
        (let ((params (at definition 2)))
            (do
                (map (fn (entry)
                    (let ((matches (filter (fn (p) (eq? (car p) (car entry))) params)))
                        (if (null? matches) (error "Unknown specialization parameter")
                            (if (if (eq? (at (car matches) 1) ':i64) (integer? (at entry 1)) false) true (error "Specialization requires i64 constants"))))) constants)
                (list 'defn name (filter (fn (p) (null? (meta-assoc (car p) constants))) params)
                    (at definition 3) (meta-partial (at definition 4) constants 128))))
        (error "Specialization requires a typed single-body definition")))
(defn meta-elaborate (form context elaborators)
    (meta-pipeline form context elaborators))
(defn meta-typed-expand (form bindings resolvers)
    (let ((transformer (eval (read (text+ "meta-typed-" (car form))))))
        (funcall transformer (cdr form)
            (map (fn (argument) (native-infer argument bindings resolvers)) (cdr form)))))
(defn meta-generated-cache-find (types entries)
    (if (null? entries) nil
        (if (meta-equal? types (car (car entries))) (car entries)
            (meta-generated-cache-find types (cdr entries)))))
(defn native-ir-node-map (node transformer)
    (funcall transformer
        (with-at node 3 (map (fn (child) (native-ir-node-map child transformer)) (at node 3)))))
(defn native-ir-transform (ir transformer)
    (with-at ir 4 (native-ir-node-map (at ir 4) transformer)))
(defn native-infer-operator (operator types)
    (if (meta-equal? types '(:i64 :i64))
        (meta-get '((+ :i64) (- :i64) (* :i64) (< :bool) (> :bool) (= :bool)) operator ':unknown)
        (if (if (eq? operator '=) (meta-equal? types '(:bool :bool)) false) ':bool ':unknown)))
(defn native-infer (expression bindings resolvers)
    (if (integer? expression) ':i64
        (if (if (eq? expression true) true (eq? expression false)) ':bool
            (if (symbol? expression) (meta-get bindings expression ':unknown)
                (if (cons? expression)
                    (let ((types (map (fn (child) (native-infer child bindings resolvers)) (cdr expression))))
                        (if (eq? (car expression) 'if)
                            (if (if (= (length types) 3) (if (eq? (car types) ':bool) (eq? (at types 1) (at types 2)) false) false)
                                (at types 1) ':unknown)
                            (let ((rule (meta-assoc (car expression) resolvers)))
                                (if (null? rule) (native-infer-operator (car expression) types)
                                    (funcall (at rule 1) types)))))
                    ':unknown)))))
(defn meta-macro-trace (form budget)
    (if (if (cons? form) (macro? (car form)) false)
        (if (< budget 1) (error "Macro trace limit")
            (let ((next (macroexpand-1 form))) (cons form (meta-macro-trace next (- budget 1)))))
        (list form)))
    ))LAXIS"));
    if (std::find(definitions.begin(),definitions.end(),source)==definitions.end()) return false;
    const auto name=symbol(list(source)[1]);
    if (name=="meta-partial") members={"meta-get","meta-headed?","meta-integer-op?"};
    if (name=="meta-specialize") members={"meta-headed?","meta-assoc","meta-partial"};
    if (name=="meta-elaborate") members={"meta-pipeline"};
    if (name=="meta-typed-expand") members={"native-infer"};
    if (name=="meta-generated-cache-find") members={"meta-equal?"};
    if (name=="native-ir-transform") members={"native-ir-node-map"};
    if (name=="native-infer-operator") members={"meta-equal?","meta-get"};
    if (name=="native-infer") members={"native-infer-operator","meta-get","meta-assoc"};
    return true;
}
