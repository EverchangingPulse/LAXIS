#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defmacro defsyntax /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-macro-trace)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-choice (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(def condition-calls 0)
(def branch-calls 0)
(defn choose (truth) (set condition-calls (+ condition-calls 1)) truth)
(defn selected () (set branch-calls (+ branch-calls 1)) 42)
(defn never () (error "unchosen branch was executed"))
(def true-expansion (macroexpand-1 '(compile-if (choose true) (selected) (never))))
(def false-expansion (macroexpand-1 '(compile-if (choose nil) (never) (selected))))
(def before branch-calls)
(def true-value (compile-if (choose true) (selected) (never)))
(def false-value (compile-if (choose false) (never) (selected)))
(list (macro? 'compile-if) true-expansion false-expansion before
      true-value false-value condition-calls branch-calls
      (bad-choice '(compile-if true 1))
      (bad-choice '(compile-if true 1 2 3))
      (bad-choice '(compile-if (error "condition failed") (never) (never))))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (selected) (selected) 0 42 42 4 2 "*) ;;
    *) printf 'Unexpected compile-if expansion/branch result: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro compile-if /,$s/(eval condition)/condition/' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked compile-if transformer' >&2
    exit 1
fi
echo 'PASS: original Meta compile-if preserves expansion, branch selection, and full error traces'
