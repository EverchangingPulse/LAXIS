bool original_derivative(const Value& source,std::set<std::string>& members) {
    static const auto definition=read_one("(defn differentiate (expression variable) (meta-derive expression variable 128))");
    if (source!=definition) return false;
    members={"meta-derive"};
    return true;
}


bool original_partial_eval(const Value& source,std::set<std::string>& members) {
    static const auto definitions=list(read_one(R"LAXIS((
(defn partial-constant? (value)
    (if (number? value) true (if (string? value) true (if (eq? value true) true (if (eq? value false) true (eq? value unit))))))

(defn partial-safe-expression? (expression)
    (if (cons? expression)
        (if (meta-headed? expression 'quote) true
            (if (if (meta-integer-op? (car expression)) true (if (meta-headed? expression 'if) true (meta-headed? expression 'do)))
                (sequence-all? partial-safe-expression? (cdr expression)) false))
        true))

(defn partial-residual-let (expression constants depth)
    (let ((bindings (at expression 1)) (body (cdr (cdr expression))))
        (let ((initializers (map (fn (entry) (list (car entry) (partial-residual (at entry 1) constants (- depth 1)))) bindings)))
            (let ((visible (filter (fn (entry) (not (sequence-any? (fn (binding) (eq? (car entry) (car binding))) bindings))) constants)))
                (if (sequence-all? partial-safe-expression? body)
                    (let ((known (filter (fn (entry) (partial-constant? (at entry 1))) initializers)))
                        (let ((residual (filter (fn (entry) (not (partial-constant? (at entry 1)))) initializers))
                              (forms (map (fn (form) (partial-residual form (append known visible) (- depth 1))) body)))
                            (if (null? residual) (if (= (length forms) 1) (car forms) (cons 'do forms)) (cons 'let (cons residual forms)))))
                    (cons 'let (cons initializers body)))))))

(defn partial-residual (expression constants depth)
    (if (< depth 1) (error "Partial residualization limit")
        (if (symbol? expression) (meta-get constants expression expression)
            (if (cons? expression)
                (if (meta-headed? expression 'quote) expression
                (if (meta-headed? expression 'let) (partial-residual-let expression constants depth)
                (if (meta-headed? expression 'if)
                    (let ((condition (partial-residual (at expression 1) constants (- depth 1))))
                        (if (eq? condition true) (partial-residual (at expression 2) constants (- depth 1))
                            (if (eq? condition false) (partial-residual (at expression 3) constants (- depth 1))
                                (list 'if condition (partial-residual (at expression 2) constants (- depth 1)) (partial-residual (at expression 3) constants (- depth 1))))))
                (if (if (meta-integer-op? (car expression)) (= (length expression) 3) false)
                    (let ((a (partial-residual (at expression 1) constants (- depth 1))) (b (partial-residual (at expression 2) constants (- depth 1))))
                        (if (if (integer? a) (integer? b) false) (funcall (eval (car expression)) a b) (list (car expression) a b)))
                    expression))))
                expression))))
    ))LAXIS"));
    if (std::find(definitions.begin(),definitions.end(),source)==definitions.end()) return false;
    const auto name=symbol(list(source)[1]);
    if (name=="partial-safe-expression?")
        members={"meta-headed?","meta-integer-op?","sequence-all?"};
    if (name=="partial-residual-let")
        members={"partial-constant?","partial-residual","partial-safe-expression?","sequence-all?","sequence-any?"};
    if (name=="partial-residual")
        members={"meta-get","meta-headed?","meta-integer-op?","partial-residual-let"};
    return true;
}
