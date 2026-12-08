// These exact source declarations retain their stock verified native encodings.
bool original_console_bytecode_core(const Value& source) {
    static const auto definitions=list(read_one(R"LAXIS((
(defn bc-fail (reason) (list false reason))
(defn bc-type? (t) (if (eq? t ':i64) true (eq? t ':bool)))
(defn bc-find (name params index)
    (if (null? params) nil
        (if (eq? name (car (car params))) (list (at (car params) 1) index) (bc-find name (cdr params) (+ index 1)))))
(defn bc-parameter-list? (params seen)
    (if (null? params) true
        (let ((p (car params)))
            (cond
                ((not (list? p)) false)
                ((not (= (length p) 2)) false)
                ((not (symbol? (car p))) false)
                ((bc-op? (car p)) false)
                ((not (bc-type? (at p 1))) false)
                ((not (null? (bc-find (car p) seen 0))) false)
                (else (bc-parameter-list? (cdr params) (cons p seen)))))))
(defn bc-op? (op)
    (sequence-any? (fn (x) (eq? x op)) '(+ - * / % < > =)))
(defn hybrid-form (form)
    (try
        (let ((ir (native-ir form)))
            (if (null? (at ir 1)) form
                (if (bc-parameter-list? (at ir 2) nil)
                    (let ((program (list true (at ir 2) (at ir 3) (bc-ir-code (at ir 4)))))
                        (list 'def (at form 1) (list 'quote (bytecode-vm-link program))))
                    form)))
        (catch error condition form)))

; Translate the shared typed native IR into the existing bytecode format.
(defn bc-ir-code (node)
    (let ((op (car node)) (type (at node 1)) (payload (at node 2)) (children (at node 3)))
        (cond
            ((eq? op 'constant) (list (list 'push (if (eq? type ':bool) (not (= payload 0)) payload))))
            ((eq? op 'argument) (list (list 'argument payload)))
            ((eq? op 'if) (append (bc-ir-code (car children))
                (list (list 'branch (bc-ir-code (at children 1)) (bc-ir-code (at children 2))))))
            ((bc-op? op) (append (bc-ir-code (car children)) (bc-ir-code (at children 1)) (list (list 'binary op))))
            (else (error "Typed IR operation is not supported by bytecode")))))
(defn bytecode-compile-via-ir (definition)
    (try
        (let ((ir (native-ir definition)))
            (if (null? (at ir 1)) (error "typed defn required")
                (if (bc-parameter-list? (at ir 2) nil)
                    (list true (at ir 2) (at ir 3) (bc-ir-code (at ir 4)))
                    (bc-fail "invalid parameters"))))
        (catch error condition (bc-fail (text+ "Compact VM unsupported: " (ex-message condition))))))
))LAXIS"));
    return std::find(definitions.begin(),definitions.end(),source)!=definitions.end();
}
