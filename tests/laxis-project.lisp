(load "src/main.lisp")
(assert-equal '((arithmetic true) (dictionary true) (balanced-tree true) (set-algebra true) (unicode true)) (laxis-runtime-checks))
(assert-equal true (laxis-check-runtime))
(print "LAXIS project runtime checks passed")
