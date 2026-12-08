#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-elaborate /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-macro-trace)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-syntax (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(defn shape (declaration)
    (let ((parameters (at declaration 2)) (body (at declaration 3)))
        (list (car declaration) (at declaration 1) (car parameters) (car body)
              (symbol? (at parameters 1)) (eq? (at parameters 1) (at body 1))
              (at body 2))))
(def first-declaration
    (macroexpand-1 '(defsyntax increase ((?x) (+ ?x 1)) ((?x ?n) (+ ?x ?n)))))
(def second-declaration
    (macroexpand-1 '(defsyntax repeated ((?x ...) (list ?x ...)))))
(def empty-declaration (macroexpand-1 '(defsyntax empty)))
(list (macro? 'defsyntax) (shape first-declaration) (shape second-declaration)
      (shape empty-declaration)
      (not (eq? (at (at first-declaration 2) 1) (at (at second-declaration 2) 1)))
      (bad-syntax '(defsyntax)))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (defmacro increase &rest meta-syntax-choose true true (quote (((?x) (+ ?x 1)) ((?x ?n) (+ ?x ?n))))) (defmacro repeated &rest meta-syntax-choose true true (quote (((?x ...) (list ?x ...))))) (defmacro empty &rest meta-syntax-choose true true (quote ())) true "*) ;;
    *) printf 'Unexpected syntax transformer expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro defsyntax /,$s/(gensym)/name/' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked syntax transformer' >&2
    exit 1
fi
echo 'PASS: original Meta defsyntax preserves generated bindings, quoted rules, and missing-arity error'
