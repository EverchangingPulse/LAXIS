#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-cps-return /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-around)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-aspect (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (macro? 'defaspect)
      (macroexpand-1 '(defaspect identity (value) value))
      (macroexpand-1 '(defaspect sequence (first &rest more) (error "not called") (cons first more)))
      (macroexpand-1 '(defaspect empty ()))
      (bad-aspect '(defaspect))
      (bad-aspect '(defaspect missing-parameters)))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (defn identity (value) value) (defn sequence (first &rest more) (error \"not called\") (cons first more)) (defn empty ()) "*) ;;
    *) printf 'Unexpected aspect transformer expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro defaspect /,$s/(defn /(%wrong-function /' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked aspect template' >&2
    exit 1
fi
echo 'PASS: original Meta aspect transformer preserves inert body, rest parameters, and arity errors'
