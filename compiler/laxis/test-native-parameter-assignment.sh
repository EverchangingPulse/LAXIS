#!/usr/bin/env bash
# Incoming assigned slots become lexical cells without changing shadowing.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
cat > params.lxs <<'LAXIS'
(defn assign-parameters (a b)
    (let ((original a))
        (set a (+ a b))
        (set b (* a 2))
        (list original a b)))
(defn shadow-parameter (a)
    (list (let ((a 8)) (set a (+ a 1)) a) a))
LAXIS
test "$("$@" eval '(compile-file "params.lxs")')" = '"params.lxc"'
test "$("$@" eval '(do (load "params.lxc") (list (car (function-info assign-parameters)) (assign-parameters 3 4) (car (function-info shadow-parameter)) (shadow-parameter 4)))')" = '(native (3 7 14) native (9 4))'
echo 'PASS: native parameter assignment and shadowing'
