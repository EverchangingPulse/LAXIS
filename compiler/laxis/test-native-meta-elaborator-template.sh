#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defmacro deflanguage /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-pass)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-elaborator (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(def simple '(defelaborator identity (form context) form))
(def multiple '(defelaborator expand (form context) (error "not called") (+ 40 2)))
(list (macro? 'defelaborator) (macro? 'defcompiler-pass)
      (macroexpand-1 simple) (macroexpand simple) (macroexpand multiple)
      (macroexpand-1 '(defelaborator empty ()))
      (bad-elaborator '(defelaborator))
      (bad-elaborator '(defelaborator missing-parameters)))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true true (defcompiler-pass identity (form context) form) (def identity (meta-pass (quote identity) (fn (form context) form))) (def expand (meta-pass (quote expand) (fn (form context) (error \"not called\") (+ 40 2)))) (defcompiler-pass empty ()) "*) ;;
    *) printf 'Unexpected elaborator expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro defelaborator /,$s/(defcompiler-pass /(%wrong-pass /' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked elaborator template' >&2
    exit 1
fi
echo 'PASS: original Meta elaborator template preserves nested expansion, body order, and arity errors'
