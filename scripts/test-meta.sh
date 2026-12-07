#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
cli=$(realpath "${1:-build/lisp}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
check_reject() {
    local expression=$1 expected=$2
    if "$cli" eval "$expression" >"$work/error" 2>&1; then echo "FAIL accepted: $expression"; exit 1; fi
    build_expect_diagnostic "$work/error" "$expected"
    printf 'PASS rejected: %s\n' "$expected"
}
check_reject '(do (defmacro infinite () (quote (infinite))) (infinite))' 'macro expansion limit exceeded'
check_reject '(do (defmacro one (a) a) (one))' 'incorrect macro argument count'
check_reject '(do (defmacro broken (&rest args extra) 0) 0)' 'invalid macro rest parameter'
check_reject '(unquote 42)' 'unquote outside quasiquote'
check_reject '(quasiquote (unquote-splicing (quote (1 2))))' 'splice requires a list element'
check_reject '(do (defoperative bad (x) x 0) 0)' 'duplicate operative evaluator parameter'
check_reject '(do (defmacro m () 42) (funcall m))' 'transformer cannot be invoked as an ordinary function'
cat > "$work/macro.lisp" <<'LISP'
(defmacro add-two (x) `(+ ,x 2))
(defn sample ((x :i64)) :i64 (add-two x))
LISP
expected='(defn sample ((x :i64)) :i64 (+ x 2))'
[[ $("$cli" expand-macros "$work/macro.lisp") == "$expected" ]]
echo 'PASS CLI expansion'
cat > "$work/phase.lisp" <<'LISP'
(compile-time (defn helper (x y) (+ x y)))
(defmacro arity-of (name) (length (at (function-info (eval name)) 1)))
(defmacro generate (name value) `(defmacro ,name () ,value))
(generate answer 40)
(+ (answer) (arity-of helper))
LISP
[[ $("$cli" expand-macros "$work/phase.lisp") == '(+ 40 2)' ]]
echo 'PASS compile-time helper reflection and generated macro'
cat > "$work/shadow.lisp" <<'LISP'
(defmacro x () 1)
(defn x () 2)
(x)
LISP
[[ $("$cli" expand-macros "$work/shadow.lisp") == $'(defn x () 2)\n(x)' ]]
echo 'PASS top-level function shadows macro during static expansion'

"$cli" emit-arm64-macros "$work/macro.lisp" > "$work/code.lxc"
if [[ $(uname -m) == aarch64 || $(uname -m) == arm64 ]]; then
    clang++ -O2 examples/native_driver.cpp -x assembler "$work/code.lxc" -x none -o "$work/native"
    [[ $("$work/native" 40) == 42 ]]
    echo 'PASS macro-expanded ARM64 execution => 42'
else
    clang++ --target=aarch64-linux-android21 -x assembler "$work/code.lxc" -x none -c -o "$work/code.o"
    echo 'PASS macro-expanded ARM64 cross-assembly (not executed)'
fi
cat > "$work/restricted.lisp" <<'LISP'
(defmacro unsafe () (tcp-connect "127.0.0.1" 1))
(unsafe)
LISP
if "$cli" expand-macros "$work/restricted.lisp" >"$work/error" 2>&1; then echo 'FAIL network primitive allowed'; exit 1; fi
build_expect_diagnostic "$work/error" 'network unavailable during compile-time expansion'
echo 'PASS compile-time network rejection'
cat > "$work/restricted.lisp" <<'LISP'
(defmacro infinite () (loop true unit))
(infinite)
LISP
if "$cli" expand-macros "$work/restricted.lisp" >"$work/error" 2>&1; then echo 'FAIL unbounded macro execution'; exit 1; fi
build_expect_diagnostic "$work/error" 'compile-time evaluation budget exhausted'
echo 'PASS compile-time evaluation budget'
check_library_reject() {
    local expression=$1 expected=$2
    printf '%s\n' "$expression" > "$work/library-error.lisp"
    if "$cli" run lib/meta.lisp "$work/library-error.lisp" > "$work/error" 2>&1; then echo "FAIL accepted: $expression"; exit 1; fi
    build_expect_diagnostic "$work/error" "$expected"
    printf 'PASS rejected: %s\n' "$expected"
}
check_library_reject '(with-contract false (error "unexpected") result true)' 'Contract precondition failed'
check_library_reject '(with-contract true 42 result false)' 'Contract postcondition failed'
check_library_reject '(do (defrewrite a 1 2) (defrewrite b 2 1) (meta-rewrite 1 (list a b) 4))' 'Rewrite did not converge'
check_library_reject '(meta-partial (quote (print 42)) nil 10)' 'Partial evaluator supports pure binary integer operations and if only'
check_library_reject '(meta-effect nil (quote missing) 42)' 'Unhandled explicit effect'
"$cli" compile-library lib/meta.lisp "$work/meta.nlir"
"$cli" run-compiled lib/meta.lisp "$work/meta.nlir" lib/sequence.lisp lib/bytecode.lisp tests/meta.lisp
printf 'PASS generated metaprogramming library image\n'
NATIVE_LISP_CLI="$cli" scripts/lbuild expand "$work/macro.lisp" > "$work/expanded"
[[ $(cat "$work/expanded") == "$expected" ]]
echo 'PASS lbuild expand'
