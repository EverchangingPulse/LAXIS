// Match the exact existing sparse-cache algorithms independently of the emitter.
bool original_lazy_matrix(const Value& source,std::set<std::string>& members) {
    static const auto definitions=list(read_one(R"LAXIS((
(defn %matrix-cache-ref (tree bound index)
    (if (null? tree) nil
        (if (not (> bound 1024)) (sorted-dictionary-get tree index)
            (%matrix-cache-ref (sorted-dictionary-get tree (% index 1024))
                (+ 1 (/ (- bound 1) 1024)) (/ index 1024)))))
(defn %matrix-cache-store (tree bound index value)
    (let ((entries (if (null? tree) (sorted-dictionary) tree)))
        (if (not (> bound 1024)) (sorted-dictionary-set entries index value)
            (let ((digit (% index 1024)))
                (sorted-dictionary-set entries digit
                    (%matrix-cache-store (sorted-dictionary-get entries digit)
                        (+ 1 (/ (- bound 1) 1024)) (/ index 1024) value))))))
(defn %matrix-list-entry (items index)
    (if (= index 0) (car items) (%matrix-list-entry (cdr items) (- index 1))))
(defn %matrix-check-index (index bound)
    (if (integer? index)
        (if (< index 0) (error "matrix index out of bounds")
            (if (< index bound) unit (error "matrix index out of bounds")))
        (error "matrix index must be i64")))
(defn lazy-matrix* (left right)
    (let ((left-shape (matrix-shape left)))
        (let ((right-shape (matrix-shape right)))
            (if (= (at left-shape 1) (car right-shape))
                (new %lazy-matrix-class left right (car left-shape) (at right-shape 1) nil)
                (error "matrix product dimension mismatch")))))
(defn %matrix-calculate-entry (matrix row column)
    (let ((left-row (%matrix-list-entry (raw-slot matrix 'left) row))
          (right-column (map (fn (right-row)
              (if (vector? right-row) (vector-ref right-row column)
                  (%matrix-list-entry right-row column))) (raw-slot matrix 'right))))
        (dot left-row right-column)))
(defn lazy-matrix-ref (matrix row column)
    (if (not (instance? matrix %lazy-matrix-class)) (error "expected lazy matrix")
        (let ((rows (raw-slot matrix 'rows)) (cols (raw-slot matrix 'cols)))
            (%matrix-check-index row rows)
            (%matrix-check-index column cols)
            (let ((cached (%matrix-cache-ref
                    (%matrix-cache-ref (raw-slot matrix 'entries) rows row) cols column)))
                (if (null? cached)
                    (let ((value (%matrix-calculate-entry matrix row column)))
                        (let ((entries (raw-slot matrix 'entries)))
                            (raw-set-slot matrix 'entries
                                (%matrix-cache-store entries rows row
                                    (%matrix-cache-store (%matrix-cache-ref entries rows row)
                                        cols column value))))
                        value)
                    cached)))))
    ))LAXIS"));
    const auto found=std::find(definitions.begin(),definitions.end(),source);
    if (found==definitions.end()) return false;
    const auto name=symbol(list(source)[1]);
    if (name=="lazy-matrix*") members={"%lazy-matrix-class","matrix-shape"};
    if (name=="%matrix-calculate-entry") members={"%matrix-list-entry","dot"};
    if (name=="lazy-matrix-ref")
        members={"%lazy-matrix-class","%matrix-check-index","%matrix-cache-ref",
                 "%matrix-cache-store","%matrix-calculate-entry"};
    return true;
}
