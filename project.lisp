(project
  (name "LAXIS")
  (version "0.23.9")
  (entry "src/main.lisp")
  (sources ("lib/collections.lisp" "lib/alien-git.lisp" "src/main.lisp"))
  (dependencies ())
  (exports (laxis-runtime-checks laxis-check-runtime))
  (profiles ((Debug interpreted) (Release mixed)))
  (tests ("tests/laxis-project.lisp" "tests/unicode.lisp" "tests/alien-git.lisp")))
