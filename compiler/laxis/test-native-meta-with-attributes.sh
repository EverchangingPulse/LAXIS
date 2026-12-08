#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defmacro defderive /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-apply-attribute)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-with-attributes (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
; Only reuse two already-native, pure functions as fixture transformers.
(def meta-attribute-head meta-headed?)
(def meta-attribute-equal meta-equal?)
(list (macro? 'with-attributes)
      (macroexpand-1 '(with-attributes () (error "not called")))
      (macroexpand-1 '(with-attributes ((head initial)) (initial 1)))
      (macroexpand-1 '(with-attributes ((head initial) (equal true)) (initial 1)))
      (macroexpand-1 '(with-attributes ((equal true) (head initial)) (initial 1)))
      (bad-with-attributes '(with-attributes))
      (bad-with-attributes '(with-attributes ())))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (error \"not called\") true true false "*) ;;
    *) printf 'Unexpected ordered attribute expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro with-attributes /,$s/reduce/map/' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked with-attributes template' >&2
    exit 1
fi
echo 'PASS: original with-attributes preserves inert and ordered phase expansion and arity errors'
