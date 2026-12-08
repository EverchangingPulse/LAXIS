#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-apply-attribute /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-syntax-choose)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-attribute (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (macro? 'defattribute)
      (macroexpand-1 '(defattribute identity (definition) definition))
      (macroexpand-1 '(defattribute transform (definition &rest extra) (error "not called") (list definition extra)))
      (macroexpand-1 '(defattribute empty ()))
      (bad-attribute '(defattribute))
      (bad-attribute '(defattribute missing-parameters)))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (defn meta-attribute-identity (definition) definition) (defn meta-attribute-transform (definition &rest extra) (error \"not called\") (list definition extra)) (defn meta-attribute-empty ()) "*) ;;
    *) printf 'Unexpected attribute declaration expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro defattribute /,$s/meta-attribute-/meta-wrong-/' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked attribute template' >&2
    exit 1
fi
echo 'PASS: original Meta attribute declaration preserves prefixed names, body order, and arity errors'
