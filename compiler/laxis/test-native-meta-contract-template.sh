#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defmacro with-resource /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-around)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-contract (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(def calls 0)
(defn once () (set calls (+ calls 1)) 42)
(list (macro? 'with-contract)
      (macroexpand-1 '(with-contract (ready?) (compute) result (valid? result)))
      (with-contract true (once) result (= result 42))
      (try (with-contract false (once) result (error "not reached"))
           (catch error c (ex-message c)))
      (try (with-contract true (once) result false)
           (catch error c (ex-message c)))
      calls (bad-contract '(with-contract true 42 result))
      (bad-contract '(with-contract true 42 result true extra)))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    '(true (if (ready?) (let ((result (compute))) (if (valid? result) result (error "Contract postcondition failed"))) (error "Contract precondition failed")) 42 "Contract precondition failed" "Contract postcondition failed" 2 '*) ;;
    *) printf 'Unexpected contract execution: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i 's/Contract postcondition failed/Altered contract condition/' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked contract transformer' >&2
    exit 1
fi
echo 'PASS: original Meta contract macro preserves expansion, execution order, and arity errors'
