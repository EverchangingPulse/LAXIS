#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defmacro defschema /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-specialize)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-specialization (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (macro? 'defspecialization)
      (macroexpand-1 '(defspecialization fast
                         (defn original ((x :i64) (y :i64)) :i64 (+ x y)) ((x 40))))
      (macroexpand-1 '(defspecialization fixed
                         (defn original ((x :i64) (y :i64)) :i64 (* x y)) ((x 6) (y 7))))
      (bad-specialization '(defspecialization missing (defn original () :i64 42)))
      (bad-specialization '(defspecialization extra (defn original () :i64 42) nil extra))
      (bad-specialization '(defspecialization bad
                             (defn original ((x :i64)) :i64 (+ x 2)) ((y 40)))))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (defn fast ((y :i64)) :i64 (+ 40 y)) (defn fixed () :i64 42) "*) ;;
    *) printf 'Unexpected specialization transformer expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro defspecialization /,$s/(meta-specialize /(%wrong-specialization /' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked specialization template' >&2
    exit 1
fi
echo 'PASS: original Meta specialization transformer preserves typed expansions and complete errors'
