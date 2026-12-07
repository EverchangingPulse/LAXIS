bool original_parallel_or_lazy(const Value& source,std::set<std::string>& members) {
    static const auto definitions=list(read_one(R"LAXIS((
(defn parallel-map-part (f xs count workers)
    (if (if (< count 128) true (< workers 2)) (map f xs)
        (let ((half (/ count 2)) (left-workers (/ workers 2)))
            (let-values (((left right) (parallel
                    (parallel-map-part f (take half xs) half left-workers)
                    (parallel-map-part f (drop half xs) (- count half) (- workers left-workers)))))
                (append left right)))))
(defn parallel-map (f xs)
    (if (list? xs) (parallel-map-part f xs (length xs) (parallel-limit))
        (error "parallel-map expects a proper list")))
(defn parallel-filter (predicate xs)
    (map car (filter (fn (entry) (at entry 1))
        (parallel-map (fn (x) (list x (predicate x))) xs))))
(defn lazy-array (elements)
    (if (%lazy-array-promises? elements)
        (new %lazy-array-class elements force)
        (error "lazy-array expects promises")))
(defn %lazy-array-promises? (elements)
    (if (null? elements) true
        (let ((element (car elements)))
            (if (object? element)
                (if (eq? (class-of element) %promise-class)
                    (%lazy-array-promises? (cdr elements)) false)
                false))))
(defn laxis-cond-expand (clauses)
    (if (null? clauses) nil
        (let ((clause (car clauses)))
            (if (if (list? clause) (< (length clause) 2) true) (error "cond requires clauses with a test and body")
                (let ((body (if (= (length clause) 2) (at clause 1) (cons 'do (cdr clause)))))
                    (if (eq? (car clause) 'else)
                        (if (null? (cdr clauses)) body (error "cond else must be the final clause"))
                        (list 'if (car clause) body (laxis-cond-expand (cdr clauses)))))))))
(defn wiki (query)
  (cdr (car (%wiki-result query))))
(defn %wiki-result (query)
  (if (null? %wiki-tables)
    (%wiki-load! (read-text-file "lib/wiki-entries.lxd") (read-text-file "lib/wiki-terms.lxd"))
    unit)
  (let ((entries (at %wiki-tables 0)) (names (at %wiki-tables 1)) (postings (at %wiki-tables 2)))
    (let ((resolved (%wiki-visit (%wiki-bounded-keys (%wiki-root-keys query entries names postings) 32 nil)
                      entries (sorted-set) nil)))
      (let ((records (map (fn (key) (cons key (dictionary-get entries key))) resolved)))
        (list
          (cons 'text (if (null? resolved) "No Wiki entries found."
            (%wiki-join (map (fn (record) (text+ (car record) "\n" (at (cdr record) 0))) records) "\n\n")))
          (cons 'entries resolved)
          (cons 'links (%wiki-unique (apply append (map (fn (record) (at (cdr record) 2)) records))
            (sorted-set) nil))
          (cons 'markup (map (fn (record) (cons (car record) (at (cdr record) 1)))
            (filter (fn (record) (not (null? (at (cdr record) 1)))) records))))))))
(defn %wiki-root-keys (query entries names postings)
  (if (symbol? query)
    (if (dictionary-contains? entries query) (list query) nil)
    (do
      (%wiki-require (string? query) "Wiki expects a symbol or a search string")
      (%wiki-require (not (> (text-length query) 512)) "Wiki query exceeds 512 bytes")
      (let ((exact (dictionary-get names (%wiki-lower query) nil)))
        (if (not (null? exact)) (list exact)
          (let ((indexed (dictionary-get postings (%wiki-lower query) nil)))
            (if (not (null? indexed)) indexed
              (let ((words (%wiki-words query)))
                (if (null? words) nil
                  (let ((phrase (dictionary-get postings (%wiki-join words " ") nil)))
                    (if (not (null? phrase)) phrase
                      (%wiki-intersect (dictionary-get postings (car words) nil) (cdr words) postings))))))))))))

(defn %wiki-bounded-keys (keys limit reversed-keys)
  (if (if (= limit 0) true (null? keys)) (reverse reversed-keys)
    (%wiki-bounded-keys (cdr keys) (- limit 1) (cons (car keys) reversed-keys))))

; Breadth first, with roots in term-index order and references in author order.
(defn %wiki-visit (pending entries seen result)
  (if (if (null? pending) true (not (< (length result) 32))) (reverse result)
    (let ((key (car pending)))
      (if (sorted-set-contains? seen key)
        (%wiki-visit (cdr pending) entries seen result)
        (%wiki-visit (append (cdr pending) (at (dictionary-get entries key) 2)) entries
          (sorted-set-add seen key) (cons key result))))))
(defn %wiki-unique (keys seen result)
  (if (if (null? keys) true (not (< (length result) 32))) (reverse result)
    (let ((key (car keys)))
      (if (sorted-set-contains? seen key) (%wiki-unique (cdr keys) seen result)
        (%wiki-unique (cdr keys) (sorted-set-add seen key) (cons key result))))))
(defn %wiki-join (items separator)
  (if (null? items) ""
    (text+ (car items) (apply text+ (map (fn (item) (text+ separator item)) (cdr items))))))
(defn %wiki-lower-code (code)
  (if (if (not (< code 65)) (not (> code 90)) false) (+ code 32) code))
(defn %wiki-lower (text)
  (codepoints->text (map %wiki-lower-code (text->codepoints text))))
(defn %wiki-word-code? (code)
  (cond
    ((not (< code 128)) true)
    ((if (not (< code 48)) (not (> code 57)) false) true)
    ((if (not (< code 97)) (not (> code 122)) false) true)
    (true (text-contains? "-_?!+*/<>=:%" (codepoints->text (list code))))))
(defn %wiki-words (text)
  (%wiki-scan-words (text->codepoints text) nil nil))
(defn %wiki-load! (entry-source term-source)
  (let ((records (map %wiki-check-entry (%wiki-payload entry-source 'wiki-entries "wiki-entries")))
        (terms (%wiki-payload term-source 'wiki-terms "wiki-terms")))
    (let ((entries (dictionary-from-pairs records))
          (names (dictionary-from-pairs
            (map (fn (record) (cons (%wiki-lower (text+ (car record))) (car record))) records))))
      (map (fn (record) (%wiki-check-keys (at (cdr record) 2) entries 16 "Invalid Wiki related entry"))
        records)
      (let ((postings (dictionary-from-pairs (map (fn (record) (%wiki-check-term record entries)) terms))))
        ; Publish a complete snapshot only after both files and all references validate.
        (set %wiki-tables (list entries names postings))
        unit))))
(defn %wiki-check-entry (record)
  (%wiki-require (if (cons? record) (symbol? (car record)) false) "Invalid Wiki entry key")
  (let ((entry (cdr record)))
    (%wiki-require (if (list? entry) (= (length entry) 3) false) "Invalid Wiki entry value")
    (%wiki-require (if (string? (car entry)) (> (text-length (car entry)) 0) false)
      "Expected a nonempty Wiki explanation")
    (%wiki-require (if (null? (at entry 1)) true (string? (at entry 1))) "Invalid Wiki markup")
    record))
(defn %wiki-check-term (record entries)
  (%wiki-require (if (cons? record) (string? (car record)) false) "Invalid Wiki term key")
  (let ((term (car record)) (keys (cdr record)))
    (%wiki-require (if (> (text-length term) 0) (not (> (text-length term) 512)) false)
      "Invalid Wiki term length")
    (let ((words (%wiki-words term)))
      (%wiki-require
        (if (null? words)
          (reduce (fn (ok code)
            (if ok (if (< code 33) false (if (> code 126) false (not (%wiki-word-code? code)))) false))
            (text->codepoints term) true)
          (eq? term (%wiki-join words " ")))
        "Wiki term is not normalized"))
    (%wiki-check-keys keys entries 4096 "Invalid Wiki term target")
    (%wiki-require (not (null? keys)) "Wiki term requires a target")
    record))
    ))LAXIS"));
    if (std::find(definitions.begin(),definitions.end(),source)==definitions.end()) return false;
    const auto name=symbol(list(source)[1]);
    if (name=="parallel-map-part") members={"take","drop","take-step","lazy-list?"};
    if (name=="parallel-map") members={"parallel-map-part"};
    if (name=="parallel-filter") members={"parallel-map"};
    if (name=="lazy-array") members={"%lazy-array-class","%lazy-array-promises?"};
    if (name=="wiki") members={"%wiki-result"};
    if (name=="%wiki-root-keys") members={"%wiki-require","%wiki-lower","%wiki-words","%wiki-join","%wiki-intersect"};
    if (name=="%wiki-result") members={"%wiki-tables","%wiki-load!","%wiki-root-keys",
        "%wiki-bounded-keys","%wiki-visit","%wiki-join","%wiki-unique"};
    if (name=="%wiki-lower") members={"%wiki-lower-code"};
    if (name=="%wiki-words") members={"%wiki-scan-words"};
    if (name=="%wiki-check-entry") members={"%wiki-require"};
    if (name=="%wiki-check-term") members={"%wiki-require","%wiki-words","%wiki-word-code?","%wiki-join","%wiki-check-keys"};
    if (name=="%wiki-load!") members={"%wiki-tables","%wiki-check-entry","%wiki-payload","%wiki-lower","%wiki-check-keys","%wiki-check-term"};
    return true;
}
bool bounded_parallel_body(const Value& value,unsigned depth=0) {
    if (depth>20) return false;
    if (std::holds_alternative<Nil>(value.data) || std::holds_alternative<Unit>(value.data) ||
        std::holds_alternative<std::int64_t>(value.data) || std::holds_alternative<double>(value.data) ||
        std::holds_alternative<bool>(value.data) || std::holds_alternative<Text>(value.data)) return true;
    if (!is_list(value) || !std::holds_alternative<Pair>(value.data)) return false;
    const auto f=list(value);
    return f.size()==3 && (headed(value,"+") || headed(value,"-") || headed(value,"*") || headed(value,"/")) &&
        bounded_parallel_body(f[1],depth+1) && bounded_parallel_body(f[2],depth+1);
}
bool bounded_parallel(const Value& value) {
    if (!headed(value,"parallel") || !is_list(value)) return false;
    const auto f=list(value);
    return f.size()==3 && bounded_parallel_body(f[1]) && bounded_parallel_body(f[2]);
}
