#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defsetter slot /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-syntax-choose)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-local-macro (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (macro? 'let-macro)
      (macroexpand-1 '(let-macro () (error "not called") 42))
      (macroexpand-1 '(let-macro ((one (x) (list '+ x 1))) (one 41)))
      (macroexpand-1 '(let-macro ((one (x) x) (two (&rest xs) xs)) (one y) (two z)))
      (bad-local-macro '(let-macro))
      (bad-local-macro '(let-macro 42)))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (let () (error \"not called\") 42) (let ((one (macro (x) (list (quote +) x 1)))) (one 41)) (let ((one (macro (x) x)) (two (macro (&rest xs) xs))) (one y) (two z)) "*) ;;
    *) printf 'Unexpected local macro expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i "/^(defmacro let-macro /,\$s/cons 'macro/cons 'wrong/" meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked local macro template' >&2
    exit 1
fi
echo 'PASS: original Meta let-macro preserves inert local binding and body expansion with complete errors'
