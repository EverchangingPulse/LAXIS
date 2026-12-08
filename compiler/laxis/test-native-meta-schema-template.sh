#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defmacro defaspect /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (list (car (function-info meta-schema-class)) (car (function-info meta-schema-accessors))))')" = '(native native)'
cat > contract.lxs <<'LAXIS'
(defn bad-schema (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (macro? 'defschema)
      (macroexpand-1 '(defschema point (x y)))
      (macroexpand-1 '(defschema empty ()))
      (macroexpand-1 '(defschema ordered (z a)))
      (bad-schema '(defschema missing))
      (bad-schema '(defschema extra (x) y))
      (bad-schema '(defschema wrong 42)))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (do (defclass point () (x y)) (defn point-x (object) (slot object (quote x))) (defn point-y (object) (slot object (quote y)))) (do (defclass empty () ())) (do (defclass ordered () (z a)) (defn ordered-z (object) (slot object (quote z))) (defn ordered-a (object) (slot object (quote a)))) "*) ;;
    *) printf 'Unexpected schema transformer expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro defschema /,$s/(meta-schema-class /(%wrong-schema /' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked schema template' >&2
    exit 1
fi
echo 'PASS: original Meta schema transformer preserves class/accessor order and complete errors'
