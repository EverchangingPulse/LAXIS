#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-apply-derive /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-apply-attribute)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-derive (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (macro? 'defderive)
      (macroexpand-1 '(defderive identity (definition) definition))
      (macroexpand-1 '(defderive transform (definition &rest extra) (error "not called") (list definition extra)))
      (macroexpand-1 '(defderive empty ()))
      (bad-derive '(defderive))
      (bad-derive '(defderive missing-parameters)))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (defn meta-derive-identity (definition) definition) (defn meta-derive-transform (definition &rest extra) (error \"not called\") (list definition extra)) (defn meta-derive-empty ()) "*) ;;
    *) printf 'Unexpected derivation declaration expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro defderive /,$s/meta-derive-/meta-wrong-/' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked derivation template' >&2
    exit 1
fi
echo 'PASS: original Meta derivation declaration preserves prefixed names, body order, and arity errors'
