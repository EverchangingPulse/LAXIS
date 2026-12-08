#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defderive accessors /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-apply-derive)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-with-derivations (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
; Reuse two existing pure, verified unary native functions as derivations.
(def meta-derive-tag meta-type-of)
(def meta-derive-code meta-typed-code)
(list (macro? 'with-derivations)
      (macroexpand-1 '(with-derivations () (error "not called")))
      (macroexpand-1 '(with-derivations (tag) (source payload)))
      (macroexpand-1 '(with-derivations (tag code) (source payload)))
      (macroexpand-1 '(with-derivations (code tag) (source payload)))
      (bad-with-derivations '(with-derivations))
      (bad-with-derivations '(with-derivations ())))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (do (error \"not called\")) (do (source payload) source) (do (source payload) source payload) (do (source payload) payload source) "*) ;;
    *) printf 'Unexpected ordered derivation expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro with-derivations /,$s/meta-apply-derive/meta-invalid-derive/' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked with-derivations template' >&2
    exit 1
fi
echo 'PASS: original with-derivations preserves inert and ordered phase expansion and arity errors'
