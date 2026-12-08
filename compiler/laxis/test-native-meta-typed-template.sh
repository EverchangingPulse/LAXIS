#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-typed-expand /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-syntax-choose)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-attribute (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (macro? 'deftyped-macro)
      (macroexpand-1 '(deftyped-macro identity (definition) definition))
      (macroexpand-1 '(deftyped-macro transform (definition &rest extra) (error "not called") (list definition extra)))
      (macroexpand-1 '(deftyped-macro empty ()))
      (bad-attribute '(deftyped-macro))
      (bad-attribute '(deftyped-macro missing-parameters)))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (defn meta-typed-identity (definition) definition) (defn meta-typed-transform (definition &rest extra) (error \"not called\") (list definition extra)) (defn meta-typed-empty ()) "*) ;;
    *) printf 'Unexpected typed-macro declaration expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro deftyped-macro /,$s/meta-typed-/meta-wrong-/' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked typed macro template' >&2
    exit 1
fi
echo 'PASS: original Meta typed-macro declaration preserves prefixed names, body order, and arity errors'
