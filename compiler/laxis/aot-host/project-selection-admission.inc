// Match only the exact original checked-predicate bodies which use the
// stock owned-closure plan without setting ordinary_lexical_entry.
bool original_project_selection(const Value& source) {
    static const auto definitions=list(read_one(R"LAXIS((
(defn ps-key (x) (if (list? x) (if (= (length x) 2) (car x) nil) nil))
(defn ps-valid-doc? (doc)
  (if (not (list? doc)) false (if (null? doc) false
    (if (not (member? (car doc) '(project module))) false
      (let ((keys (map ps-key (cdr doc))) (expected (if (eq? (car doc) 'project) (cons 'modules ps-keys) ps-keys)))
        (if (not (= (length keys) (length expected))) false
          (if (sequence-all? (fn (k) (= (length (filter (fn (v) (eq? v k)) keys)) 1)) expected) (ps-valid-fields? doc) false)))))))
    ))LAXIS"));
    return std::find(definitions.begin(),definitions.end(),source)!=definitions.end();
}
