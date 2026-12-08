#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defmacro defspecialization /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-language)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-language (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (macro? 'deflanguage)
      (macroexpand-1 '(deflanguage empty))
      (macroexpand-1 '(deflanguage one first-pass))
      (macroexpand-1 '(deflanguage ordered first-pass second-pass first-pass))
      (macroexpand-1 '(deflanguage inert (error "not called") (+ 40 2)))
      (bad-language '(deflanguage)))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (def empty (meta-language (quote empty) (list))) (def one (meta-language (quote one) (list first-pass))) (def ordered (meta-language (quote ordered) (list first-pass second-pass first-pass))) (def inert (meta-language (quote inert) (list (error \"not called\") (+ 40 2)))) "*) ;;
    *) printf 'Unexpected language expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro deflanguage /,$s/(meta-language /(%wrong-language /' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked language template' >&2
    exit 1
fi
echo 'PASS: original Meta language template preserves inert ordered expansion and missing-arity error'
