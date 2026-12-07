bool original_meta_attribute_or_property(const Value& source,std::set<std::string>& members) {
    static const auto definitions=list(read_one(R"LAXIS((
(defn meta-derive (expr variable depth)
    (if (= depth 0) (error "Derivative nesting limit")
        (if (number? expr) 0
            (if (symbol? expr) (if (eq? expr variable) 1 0)
                (if (if (list? expr) (= (length expr) 3) false)
                    (let ((a (at expr 1)) (b (at expr 2)) (op (car expr)))
                        (let ((da (meta-derive a variable (- depth 1))) (db (meta-derive b variable (- depth 1))))
                            (if (if (eq? op '+) true (eq? op '-)) (list op da db)
                                (if (eq? op '*) (list '+ (list '* da b) (list '* a db)) (error "Unsupported derivative operator")))))
                    (error "Derivative expects polynomial syntax"))))))
(defn meta-apply-attribute (definition attribute)
    (let ((transform (eval (read (text+ "meta-attribute-" (car attribute))))))
        (apply transform (cons definition (cdr attribute)))))
(defn meta-apply-derive (definition derivation)
    (let ((transform (eval (read (text+ "meta-derive-" derivation)))))
        (funcall transform definition)))
(defn meta-property (predicate samples)
    (map (fn (sample) (list sample (funcall predicate sample))) samples))
(defn meta-integer-shrink (n)
    (if (= n 0) nil (if (= n 1) (list 0) (if (= n -1) (list 0) (list 0 (/ n 2) (if (> n 0) (- n 1) (+ n 1)))))))
(defn meta-shrink-failure (predicate sample shrink budget)
    (if (< budget 1) sample
        (let ((failed (filter (fn (candidate) (if (meta-equal? candidate sample) false (not (funcall predicate candidate)))) (funcall shrink sample))))
            (if (null? failed) sample (meta-shrink-failure predicate (car failed) shrink (- budget 1))))))
(defn meta-check-property (predicate samples shrink budget)
    (if (null? samples) (list true unit)
        (if (funcall predicate (car samples)) (meta-check-property predicate (cdr samples) shrink budget)
            (list false (meta-shrink-failure predicate (car samples) shrink budget)))))
(defn meta-derive-accessors (definition)
    (if (meta-headed? definition 'defclass)
        (cons 'do (meta-schema-accessors (at definition 1) (at definition 3)))
        (error "Accessor derivation requires a class")))
(defn meta-derive-equality (definition)
    (if (meta-headed? definition 'defclass)
        (let ((name (at definition 1)) (slots (at definition 3)))
            `(defn ,(read (text+ name "-equal?")) (left right)
                (if (instance? left ,name)
                    (if (instance? right ,name)
                        (reduce (fn (same key) (if same (meta-equal? (slot left key) (slot right key)) false)) ',slots true)
                        false)
                    false)))
        (error "Equality derivation requires a class")))
(defn meta-attribute-traced (definition label)
    (if (meta-headed? definition 'defn)
        (let ((prefix (if (if (> (length definition) 3) (symbol? (at definition 3)) false)
                          (if (text-prefix? (text+ (at definition 3)) ":") 4 3) 3)))
            (append (if (= prefix 4) (list 'defn (at definition 1) (at definition 2) (at definition 3)) (list 'defn (at definition 1) (at definition 2)))
                    (list (list 'print label))
                    (if (= prefix 4) (cdr (cdr (cdr (cdr definition)))) (cdr (cdr (cdr definition))))))
        (error "Trace attribute requires a function definition")))
    ))LAXIS"));
    if (std::find(definitions.begin(),definitions.end(),source)==definitions.end()) return false;
    const auto name=symbol(list(source)[1]);
    if (name=="meta-derive-accessors") members={"meta-headed?","meta-schema-accessors"};
    if (name=="meta-derive-equality" || name=="meta-attribute-traced") members={"meta-headed?"};
    if (name=="meta-shrink-failure") members={"meta-equal?"};
    if (name=="meta-check-property") members={"meta-shrink-failure"};
    return true;
}
