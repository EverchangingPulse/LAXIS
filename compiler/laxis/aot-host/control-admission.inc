bool original_control_definition(const Value& source,std::set<std::string>& members) {
    static const auto definitions=list(read_one(R"LAXIS((
(defn control-call (procedure arguments continuation handlers)
    (if (instance? procedure ControlProcedure)
        (funcall (slot procedure 'implementation) arguments continuation handlers)
        (funcall continuation (apply procedure arguments))))
(defn control-resume (procedure value)
    (control-call procedure (list value) (fn (result) result) nil))
(defn control-perform (handlers name payload continuation)
    (let ((handler (meta-assoc name handlers)))
        (if (null? handler) (error (text+ "Unhandled control effect: " name))
            (funcall (at handler 1) payload continuation))))
(defn control-capture (continuation)
    (new ControlProcedure
        (fn (arguments ignored handlers)
            (if (= (length arguments) 1) (funcall continuation (car arguments))
                (error "Continuation requires one argument")))))
(defn control-bind (expression handlers builder)
    (let ((value (gensym)))
        (control-compile expression `(fn (,value) ,(funcall builder value)) handlers)))
(defn control-sequence (forms continuation handlers)
    (if (null? forms) `(funcall ,continuation unit)
        (if (null? (cdr forms)) (control-compile (car forms) continuation handlers)
            (control-bind (car forms) handlers
                (fn (ignored) (control-sequence (cdr forms) continuation handlers))))))
(defn control-set (expression continuation handlers)
    (if (symbol? (at expression 1))
        (control-bind (at expression 2) handlers
            (fn (value) `(funcall ,continuation (set ,(at expression 1) ,value))))
        (error "Control assignment requires a symbol")))
(defn control-unsupported? (name)
    (sequence-any? (fn (item) (eq? item name))
        '(def defn defmacro defclass defgeneric defmethod defoperative defphase-module import-phase parallel for/list let-values unwind-protect with-control with-effect-handlers)))
(defn control-values (expressions handlers values builder)
    (if (null? expressions) (funcall builder (reverse values))
        (control-bind (car expressions) handlers
            (fn (value) (control-values (cdr expressions) handlers (cons value values) builder)))))
(defn control-compile (expression continuation handlers)
    (if (cons? expression)
        (let ((head (car expression)))
            (if (eq? head 'quote) `(funcall ,continuation ,expression)
            (if (eq? head 'if)
                (control-bind (at expression 1) handlers
                    (fn (condition) `(if ,condition
                        ,(control-compile (at expression 2) continuation handlers)
                        ,(control-compile (at expression 3) continuation handlers))))
            (if (eq? head 'do) (control-sequence (cdr expression) continuation handlers)
            (if (eq? head 'fn) (control-lambda expression continuation)
            (if (eq? head 'let) (control-let expression continuation handlers)
            (if (eq? head 'set) (control-set expression continuation handlers)
            (if (eq? head 'loop) (control-loop expression continuation handlers)
            (if (eq? head 'call/cc) (control-callcc expression continuation handlers)
            (if (eq? head 'perform) (control-effect expression continuation handlers)
            (if (eq? head 'funcall) (control-application (cdr expression) continuation handlers)
            (if (control-unsupported? head) (error (text+ "Unsupported control syntax: " head))
                (control-application expression continuation handlers)))))))))))))
        `(funcall ,continuation ,expression)))
(defn control-application (expression continuation handlers)
    (control-values expression handlers nil
        (fn (values) `(control-call ,(car values) (list ,@(cdr values)) ,continuation ,handlers))))
(defn control-effect (expression continuation handlers)
    (if (= (length expression) 3)
        (control-values (cdr expression) handlers nil
            (fn (values) `(control-perform ,handlers ,(car values) ,(at values 1) ,continuation)))
        (error "perform requires effect name and payload")))
(defn control-lambda (expression continuation)
    (let ((arguments (gensym)) (next (gensym)) (handlers (gensym)))
        `(funcall ,continuation
            (new ControlProcedure
                (fn (,arguments ,next ,handlers)
                    (apply (fn (,next ,handlers ,@(at expression 1))
                        ,(control-sequence (cdr (cdr expression)) next handlers))
                        (cons ,next (cons ,handlers ,arguments))))))))
(defn control-let (expression continuation handlers)
    (let ((declarations (at expression 1)) (next (gensym)))
        `(let ((,next ,continuation))
            ,(control-values (map (fn (entry) (at entry 1)) declarations) handlers nil
                (fn (values)
                    `(let ,(map (fn (entry value) (list (car entry) value)) declarations values)
                        ,(control-sequence (cdr (cdr expression)) next handlers)))))))
(defn control-loop (expression continuation handlers)
    (let ((again (gensym)) (last (gensym)) (value (gensym)))
        `(let ((,again nil))
            (set ,again (fn (,last)
                ,(control-bind (at expression 1) handlers
                    (fn (condition)
                        `(if ,condition
                            ,(control-sequence (cdr (cdr expression)) `(fn (,value) (funcall ,again ,value)) handlers)
                            (funcall ,continuation ,last))))))
            (funcall ,again unit))))
(defn control-callcc (expression continuation handlers)
    (if (= (length expression) 2)
        (control-bind (at expression 1) handlers
            (fn (procedure)
                (let ((next (gensym)))
                    `(let ((,next ,continuation))
                        (control-call ,procedure (list (control-capture ,next)) ,next ,handlers)))))
        (error "call/cc requires one procedure")))
(defn with-semaphore (sem timeout-ms action)
    (if (semaphore-acquire! sem timeout-ms)
        (try (action) (finally (semaphore-release! sem)))
        (error "semaphore acquisition timed out")))
    ))LAXIS"));
    if (std::find(definitions.begin(),definitions.end(),source)==definitions.end()) return false;
    const auto name=symbol(list(source)[1]);
    if (name=="control-call" || name=="control-capture") members={"ControlProcedure"};
    if (name=="control-resume") members={"control-call"};
    if (name=="control-perform") members={"meta-assoc"};
    if (name=="control-unsupported?") members={"sequence-any?"};
    if (name=="control-bind") members={"control-compile"};
    if (name=="control-sequence") members={"control-bind","control-compile"};
    if (name=="control-set" || name=="control-values") members={"control-bind"};
    if (name=="control-compile") members={"control-application","control-bind","control-callcc","control-effect",
        "control-lambda","control-let","control-loop","control-sequence","control-set","control-unsupported?"};
    if (name=="control-application" || name=="control-effect") members={"control-values"};
    if (name=="control-lambda") members={"control-sequence"};
    if (name=="control-let") members={"control-values","control-sequence"};
    if (name=="control-loop") members={"control-bind","control-sequence"};
    if (name=="control-callcc") members={"control-bind"};
    return true;
}
