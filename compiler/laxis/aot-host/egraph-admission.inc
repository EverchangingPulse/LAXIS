bool original_egraph_definition(const Value& source,std::set<std::string>& members) {
    static const auto definitions=list(read_one(R"LAXIS((
(defn egraph-create (limit)
    (if (if (integer? limit) (if (> limit 0) (not (> limit 512)) false) false)
        (new EGraph nil nil 0 limit)
        (error "E-graph node limit must be between 1 and 512")))
(defn egraph-touch (graph)
    (set-slot graph 'revision (+ 1 (slot graph 'revision))))
(defn egraph-find (graph id)
    (let ((parent (at (slot graph 'parents) id)))
        (if (= parent id) id (egraph-find graph parent))))
(defn egraph-union (graph left right)
    (let ((a (egraph-find graph left)) (b (egraph-find graph right)))
        (if (= a b) a
            (let ((root (if (< a b) a b)) (child (if (< a b) b a)))
                (set-slot graph 'parents (with-at (slot graph 'parents) child root))
                (egraph-touch graph)
                root))))
(defn egraph-node-id (graph signature entries index)
    (if (null? entries) -1
        (if (meta-equal? signature (egraph-signature graph (car entries))) (egraph-find graph index)
            (egraph-node-id graph signature (cdr entries) (+ index 1)))))
(defn egraph-id-member? (id ids)
    (sequence-any? (fn (item) (= item id)) ids))
(defn egraph-compound? (expression)
    (if (cons? expression)
        (if (list? expression) (if (symbol? (car expression)) (not (eq? (car expression) 'quote)) false) false)
        false))
(defn egraph-cheaper (best candidate)
    (if (null? candidate) best
        (if (null? best) candidate (if (< (car candidate) (car best)) candidate best))))
(defn egraph-rebuild (graph)
    (let ((before (slot graph 'revision)))
        (egraph-rebuild-row graph (slot graph 'nodes) 0)
        (if (= before (slot graph 'revision)) graph (egraph-rebuild graph))))
(defn egraph-signature (graph node)
    (list (car node) (map (fn (id) (egraph-find graph id)) (at node 1))))
(defn egraph-rebuild-row (graph entries index)
    (if (null? entries) unit
        (let ((signature (egraph-signature graph (car entries))))
            (let ((match (egraph-node-id graph signature (slot graph 'nodes) 0)))
                (egraph-union graph index match)
                (egraph-rebuild-row graph (cdr entries) (+ index 1))))))
(defn egraph-members (graph id)
    (let ((root (egraph-find graph id)))
        (map (fn (entry) (at entry 1))
            (filter (fn (entry) (= root (egraph-find graph (car entry)))) (enumerate (slot graph 'nodes))))))
(defn egraph-extract (graph id)
    (let ((best (egraph-best graph id nil)))
        (if (null? best) (error "No finite e-graph representative") (at best 1))))
(defn egraph-extract-node (graph node visited)
    (let ((tag (car node)))
        (if (eq? (car tag) 'atom) (list 1 (at tag 1))
            (let ((children (map (fn (id) (egraph-best graph id visited)) (at node 1))))
                (if (sequence-any? null? children) nil
                    (list (+ 1 (reduce + (map car children) 0))
                        (cons (at tag 1) (map (fn (entry) (at entry 1)) children))))))))
(defn egraph-best (graph id visited)
    (let ((root (egraph-find graph id)))
        (if (egraph-id-member? root visited) nil
            (reduce egraph-cheaper
                (map (fn (node) (egraph-extract-node graph node (cons root visited))) (egraph-members graph root)) nil))))
(defn egraph-add-node (graph tag children)
    (let ((signature (egraph-signature graph (list tag children))))
        (let ((existing (egraph-node-id graph signature (slot graph 'nodes) 0)))
            (if (not (< existing 0)) existing
                (let ((id (length (slot graph 'nodes))))
                    (if (not (< id (slot graph 'limit))) (error "E-graph node budget exhausted")
                        (do
                            (set-slot graph 'nodes (append (slot graph 'nodes) (list signature)))
                            (set-slot graph 'parents (append (slot graph 'parents) (list id)))
                            (egraph-touch graph)
                            id)))))))
(defn egraph-add (graph expression)
    (if (egraph-compound? expression)
        (egraph-add-node graph (list 'call (car expression)) (map (fn (child) (egraph-add graph child)) (cdr expression)))
        (egraph-add-node graph (list 'atom expression) nil)))
(defn egraph-match-node (graph pattern node bindings)
    (let ((tag (car node)))
        (if (egraph-compound? pattern)
            (if (meta-equal? tag (list 'call (car pattern)))
                (egraph-match-children graph (cdr pattern) (at node 1) bindings) nil)
            (if (meta-equal? tag (list 'atom pattern)) (list bindings) nil))))
(defn egraph-match-children (graph patterns children bindings)
    (if (null? patterns) (if (null? children) (list bindings) nil)
        (if (null? children) nil
            (reduce append
                (map (fn (next) (egraph-match-children graph (cdr patterns) (cdr children) next))
                    (egraph-match graph (car patterns) (car children) bindings)) nil))))
(defn egraph-match (graph pattern id bindings)
    (let ((root (egraph-find graph id)))
        (if (meta-variable? pattern)
            (let ((old (meta-assoc pattern bindings)))
                (if (null? old) (list (cons (list pattern root) bindings))
                    (if (= root (egraph-find graph (at old 1))) (list bindings) nil)))
            (reduce append (map (fn (node) (egraph-match-node graph pattern node bindings)) (egraph-members graph root)) nil))))
(defn egraph-instantiate (graph template bindings)
    (if (meta-variable? template)
        (let ((entry (meta-assoc template bindings)))
            (if (null? entry) (error "Unbound e-graph variable") (egraph-find graph (at entry 1))))
        (if (egraph-compound? template)
            (egraph-add-node graph (list 'call (car template))
                (map (fn (child) (egraph-instantiate graph child bindings)) (cdr template)))
            (egraph-add graph template))))
(defn egraph-apply-rule (graph id rule)
    (let ((matches (egraph-match graph (car rule) id nil)))
        (map (fn (bindings)
            (let ((guard-bindings (map (fn (entry) (list (car entry) (egraph-extract graph (at entry 1)))) bindings)))
                (if (funcall (at rule 2) guard-bindings)
                    (egraph-union graph id (egraph-instantiate graph (at rule 1) bindings)) unit))) matches)))
(defn egraph-saturate (graph rules rounds)
    (if (< rounds 1) 'budget-exhausted
        (let ((before (slot graph 'revision)) (count (length (slot graph 'nodes))))
            (map (fn (id) (if (= id (egraph-find graph id))
                (map (fn (rule) (egraph-apply-rule graph id rule)) rules) unit)) (range count))
            (egraph-rebuild graph)
            (if (= before (slot graph 'revision)) 'converged (egraph-saturate graph rules (- rounds 1))))))
    ))LAXIS"));
    if (std::find(definitions.begin(),definitions.end(),source)==definitions.end()) return false;
    const auto name=symbol(list(source)[1]);
    if (name=="egraph-create") members={"EGraph"};
    if (name=="egraph-union") members={"egraph-find","egraph-touch"};
    if (name=="egraph-node-id") members={"meta-equal?","egraph-signature","egraph-find"};
    if (name=="egraph-id-member?") members={"sequence-any?"};
    if (name=="egraph-rebuild") members={"egraph-rebuild-row"};
    if (name=="egraph-signature") members={"egraph-find"};
    if (name=="egraph-rebuild-row") members={"egraph-signature","egraph-node-id","egraph-union"};
    if (name=="egraph-members") members={"egraph-find","enumerate"};
    if (name=="egraph-extract") members={"egraph-best"};
    if (name=="egraph-extract-node") members={"egraph-best","sequence-any?"};
    if (name=="egraph-best")
        members={"egraph-cheaper","egraph-extract-node","egraph-find","egraph-id-member?","egraph-members"};
    if (name=="egraph-add-node") members={"egraph-signature","egraph-node-id","egraph-touch"};
    if (name=="egraph-add") members={"egraph-add-node","egraph-compound?"};
    if (name=="egraph-match-node") members={"egraph-compound?","meta-equal?","egraph-match-children"};
    if (name=="egraph-match-children") members={"egraph-match"};
    if (name=="egraph-match")
        members={"egraph-find","meta-variable?","meta-assoc","egraph-match-node","egraph-members"};
    if (name=="egraph-instantiate")
        members={"meta-variable?","meta-assoc","egraph-find","egraph-compound?","egraph-add-node","egraph-add"};
    if (name=="egraph-apply-rule")
        members={"egraph-match","egraph-extract","egraph-union","egraph-instantiate"};
    if (name=="egraph-saturate") members={"egraph-find","egraph-apply-rule","egraph-rebuild"};
    return true;
}
