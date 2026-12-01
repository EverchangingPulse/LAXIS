(defn seed-studio () (read-text-file "android/app/src/main/assets/studio.lisp"))

(defn seed-require (condition label)
  (if condition unit (error label)))

(defn seed-literal-matches? (studio marker source)
  (let ((encoded (text+ (list source))) (position (text-find studio marker)))
    (if (< position 0) false
      (= position (text-find studio (text+ marker (text-slice encoded 1 (text-length encoded))))))))

(defn seed-check-literal (studio marker path)
  (seed-require (seed-literal-matches? studio marker (read-text-file path))
    (text+ "Bundled source mismatch or noncanonical string escape: " path)))

(defn seed-check-copy (source destination)
  (seed-require (eq? (read-text-file source) (read-text-file destination))
    (text+ "Source copy mismatch: " destination)))

(defn seed-check-embedded (studio path)
  (let ((source (read-text-file path)))
    (seed-require (if (= (text-length source) 0) false (text-contains? studio source))
      (text+ "Embedded source mismatch: " path))))

(defn seed-check-library (name)
  (let ((path (text+ "lib/" name)))
    (seed-check-literal (seed-studio) (text+ "(host-write \"src/lib/" name "\" ") path)
    (seed-check-copy path (text+ "android/app/src/main/assets/docs/" name))
    (list true (text+ "PASS bundled library and documentation: " name))))

(defn seed-check-ide ()
  (let ((studio (seed-studio)))
    (seed-check-literal studio "(def layout-default-source " "ide/layout.lisp")
    (seed-check-copy "ide/layout.lisp" "android/app/src/main/assets/layout.lisp")
    (map (fn (path) (seed-check-embedded studio path))
      '("ide/agent-task.lisp" "ide/project-system.lisp" "ide/layout-designer.lisp"
        "ide/live-reload.lisp" "ide/agent-graph-core.lisp" "ide/agent-ui.lisp" "ide/github.lisp"))
    (seed-check-embedded (read-text-file "lib/assistant.lisp") "ide/agent-graph-core.lisp")
    (list true "PASS bundled IDE, layout, agent graph and UI sources")))

(defn seed-check-regressions ()
  (assert-equal true (seed-literal-matches? "(def x \"A\\n\\t\\r\\\"\\\\é\")" "(def x " "A\n\t\r\"\\é"))
  (assert-equal false (seed-literal-matches? "(def x \"\\u0041\")" "(def x " "A"))
  (assert-equal false (seed-literal-matches? "(def x \"B\")" "(def x " "A"))
  (assert-equal false (seed-literal-matches? "(def y \"A\")" "(def x " "A"))
  (assert-equal false (seed-literal-matches? "(def x \"B\") (def x \"A\")" "(def x " "A"))
  (list true "PASS seed validator regression cases"))
