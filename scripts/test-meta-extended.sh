#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
cli=$(realpath "${1:-build/lisp}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
"$cli" run lib/sequence.lisp lib/bytecode.lisp lib/meta.lisp tests/meta_extended.lisp
"$cli" compile-library lib/meta.lisp "$work/meta.nlir"
"$cli" run-compiled lib/meta.lisp "$work/meta.nlir" lib/sequence.lisp lib/bytecode.lisp tests/meta_extended.lisp
check_reject() {
    local expression=$1 expected=$2
    if "$cli" eval "$expression" >"$work/error" 2>&1; then echo "FAIL accepted: $expression"; exit 1; fi
    build_expect_diagnostic "$work/error" "$expected"
    printf 'PASS rejected: %s\n' "$expected"
}
check_reject '(do (defn a (x) x) (reload-functions (list (list a (fn (x y) x)))))' 'reload signature mismatch'
check_reject '(do (defn a (x) x) (reload-functions (list (list a a))))' 'invalid reload target or candidate'
check_reject '(do (defn a (x) x) (def receipt (reload-functions (list (list a (fn (x) (+ x 1)))))) (reload-functions (list (list a (fn (x) (+ x 2))))) (rollback-functions receipt))' 'stale rollback receipt'
check_reject '(do (defclass C () (value)) (register-slot-policy C nil (fn (object key old value) (error "policy rejection"))) (set-slot (new C 1) (quote value) 2))' 'policy rejection'
cat > "$work/definitions.lisp" <<'LISP'
(compile-time (defn double (x) (* x 2)))
(defmacro plus-two (x) `(+ ,x 2))
(defcompiler-macro square (arg) (if (integer? arg) (* arg arg) (keep-original)))
(defsymbol constant 42)
LISP
cat > "$work/use.lisp" <<'LISP'
(defn sample ((x :i64)) :i64 (+ (square 6) (plus-two x)))
(defn shadow (square) (square 6))
(defn symbolic () constant)
(square variable)
LISP
expected=$'(defn sample ((x :i64)) :i64 (+ 36 (+ x 2)))\n(defn shadow (square) (square 6))\n(defn symbolic () 42)\n(square variable)'
[[ $("$cli" expand-macros "$work/definitions.lisp" "$work/use.lisp") == "$expected" ]]
echo 'PASS shared explicit multi-file expansion, optimization and lexical shadowing'
[[ $(NATIVE_LISP_CLI="$cli" scripts/lbuild expand "$work/definitions.lisp" "$work/use.lisp") == "$expected" ]]
echo 'PASS lbuild multi-file expansion'
cat > "$work/native.lisp" <<'LISP'
(defcompiler-macro plus-two (x) `(+ ,x 2))
(defn sample ((x :i64)) :i64 (plus-two x))
LISP
"$cli" emit-arm64-macros "$work/native.lisp" > "$work/code.s"
if [[ $(uname -m) == aarch64 || $(uname -m) == arm64 ]]; then
    clang++ -O2 examples/native_driver.cpp "$work/code.s" -o "$work/native"
    [[ $("$work/native" 40) == 42 ]]
    echo 'PASS compiler macro ARM64 execution'
else
    clang++ --target=aarch64-linux-android21 -c "$work/code.s" -o "$work/code.o"
    echo 'PASS compiler macro ARM64 cross-assembly (not executed)'
fi
printf '%s\n' '(defn a (x) x)' '(defn b (x) x)' '(reload-functions (list (list a (fn (x) (+ x 1))) (list b (fn (x y) x))))' '(a 40)' | "$cli" repl > "$work/repl"
grep -F 'reload signature mismatch' "$work/repl" >/dev/null
grep -Fx 'lisp> 40' "$work/repl" >/dev/null
echo 'PASS rejected batch leaves earlier function unchanged'
workspace="$work/workspace"
source="$PWD/android/app/src/main/assets/studio.lisp"
mkdir -p "$workspace/projects/macro/src/lib" "$workspace/projects/macro/modules/provider" "$workspace/projects/macro/modules/consumer"
cat > "$workspace/projects/macro/project.lisp" <<'LISP'
(project (name "macro") (version "1.0.0") (entry "src/main.lisp") (sources ("src/main.lisp")) (dependencies ()) (exports ()) (profiles ((Debug mixed) (Release mixed))) (tests ()))
LISP
cat > "$workspace/projects/macro/modules/provider/module.lisp" <<'LISP'
(module (name "provider") (version "1.0.0") (entry "") (sources ("src/lib/provider.lisp")) (dependencies ()) (exports ()) (profiles ((Debug mixed) (Release mixed))) (tests ()))
LISP
cat > "$workspace/projects/macro/modules/consumer/module.lisp" <<'LISP'
(module (name "consumer") (version "1.0.0") (entry "") (sources ("src/lib/consumer.lisp")) (dependencies (("projects/macro/modules/provider/module.lisp" "1.0.0"))) (exports ()) (profiles ((Debug mixed) (Release mixed))) (tests ()))
LISP
printf '%s\n' '(defmacro add-value (x) `(+ ,x 2))' '(error "Runtime initialization must not execute while compiling")' > "$workspace/projects/macro/src/lib/provider.lisp"
printf '%s\n' '(defn sample ((x :i64)) :i64 (add-value x))' > "$workspace/projects/macro/src/lib/consumer.lisp"
printf '%s\n' '(defn main () 42)' > "$workspace/projects/macro/src/main.lisp"
"$cli" ide-task "$workspace" "$source" macro build modules/consumer/module.lisp Debug > "$work/project-build"
artifact="$workspace/build-bytecode/projects/macro/src/lib/consumer.lisp/form-1.nlbc"
[[ -f "$artifact" ]]
cp "$artifact" "$work/before.nlbc"
"$cli" ide-task "$workspace" "$source" macro build modules/consumer/module.lisp Debug > "$work/project-build"
grep -F 'UP-TO-DATE projects/macro/src/lib/consumer.lisp' "$work/project-build" >/dev/null
printf '%s\n' '(defmacro add-value (x) `(+ ,x 3))' > "$workspace/projects/macro/src/lib/provider.lisp"
"$cli" ide-task "$workspace" "$source" macro build modules/consumer/module.lisp Debug > "$work/project-build"
if cmp -s "$artifact" "$work/before.nlbc"; then echo 'FAIL consumer bytecode did not change'; exit 1; fi
cat > "$work/check-artifact.lisp" <<LISP
(def compiled (bytecode-link (quote $(cat "$artifact"))))
(assert-equal 43 (compiled 40))
LISP
"$cli" run lib/sequence.lisp lib/bytecode.lisp "$work/check-artifact.lisp"
echo 'PASS module macro prelude, runtime initialization exclusion, cache hit, invalidation and rebuilt bytecode execution'
