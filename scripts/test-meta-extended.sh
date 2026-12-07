#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
cli=$(realpath "${1:-build/lisp}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
"$cli" run lib/sequence.lxs lib/bytecode.lxs lib/meta.lxs tests/meta_extended.lxs
"$cli" compile-library lib/meta.lxs "$work/meta.nlir"
"$cli" run-compiled lib/meta.lxs "$work/meta.nlir" lib/sequence.lxs lib/bytecode.lxs tests/meta_extended.lxs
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
cat > "$work/definitions.lxs" <<'LISP'
(compile-time (defn double (x) (* x 2)))
(defmacro plus-two (x) `(+ ,x 2))
(defcompiler-macro square (arg) (if (integer? arg) (* arg arg) (keep-original)))
(defsymbol constant 42)
LISP
cat > "$work/use.lxs" <<'LISP'
(defn sample ((x :i64)) :i64 (+ (square 6) (plus-two x)))
(defn shadow (square) (square 6))
(defn symbolic () constant)
(square variable)
LISP
expected=$'(defn sample ((x :i64)) :i64 (+ 36 (+ x 2)))\n(defn shadow (square) (square 6))\n(defn symbolic () 42)\n(square variable)'
[[ $("$cli" expand-macros "$work/definitions.lxs" "$work/use.lxs") == "$expected" ]]
echo 'PASS shared explicit multi-file expansion, optimization and lexical shadowing'
[[ $(NATIVE_LISP_CLI="$cli" scripts/lbuild expand "$work/definitions.lxs" "$work/use.lxs") == "$expected" ]]
echo 'PASS lbuild multi-file expansion'
cat > "$work/native.lxs" <<'LISP'
(defcompiler-macro plus-two (x) `(+ ,x 2))
(defn sample ((x :i64)) :i64 (plus-two x))
LISP
"$cli" emit-arm64-macros "$work/native.lxs" > "$work/code.lxc"
if [[ $(uname -m) == aarch64 || $(uname -m) == arm64 ]]; then
    clang++ -O2 examples/native_driver.cpp -x assembler "$work/code.lxc" -x none -o "$work/native"
    [[ $("$work/native" 40) == 42 ]]
    echo 'PASS compiler macro ARM64 execution'
else
    clang++ --target=aarch64-linux-android21 -x assembler "$work/code.lxc" -x none -c -o "$work/code.o"
    echo 'PASS compiler macro ARM64 cross-assembly (not executed)'
fi
# Verify the meta staging API emits native code; execute only on ARM64.
cat > "$work/meta-native-stage.lxs" <<'LISP'
(def definition '(defn plus ((x :i64)) :i64 (+ x 2)))
(def result (meta-stage-compile definition))
(assert-equal true (car result))
(assert-equal result (meta-compile-pipeline definition nil nil))
(print (at result 1))
LISP
"$cli" run lib/sequence.lxs lib/bytecode.lxs lib/meta.lxs "$work/meta-native-stage.lxs" | python3 -c 'import json,sys; print(json.loads(sys.stdin.read()),end="")' > "$work/meta-stage.lxc"
if [[ $(uname -m) == aarch64 || $(uname -m) == arm64 ]]; then
    clang++ -O2 examples/native_driver.cpp -x assembler "$work/meta-stage.lxc" -x none -o "$work/meta-stage-native"
    [[ $("$work/meta-stage-native" 40) == 42 ]]
    echo 'PASS meta-stage native execution'
else
    clang++ --target=aarch64-linux-android21 -x assembler "$work/meta-stage.lxc" -x none -c -o "$work/meta-stage.o"
    echo 'PASS meta-stage ARM64 cross-assembly (not executed)'
fi
printf '%s\n' '(defn a (x) x)' '(defn b (x) x)' '(reload-functions (list (list a (fn (x) (+ x 1))) (list b (fn (x y) x))))' '(a 40)' | "$cli" repl > "$work/repl"
grep -F 'reload signature mismatch' "$work/repl" >/dev/null
grep -Fx 'lisp> 40' "$work/repl" >/dev/null
echo 'PASS rejected batch leaves earlier function unchanged'
workspace="$work/workspace"
source="$PWD/android/app/src/main/assets/studio.lxs"
mkdir -p "$workspace/projects/macro/src/lib" "$workspace/projects/macro/modules/provider" "$workspace/projects/macro/modules/consumer"
cat > "$workspace/projects/macro/macro.lxp" <<'LISP'
(project (name "macro") (version "1.0.0") (entry "") (sources ()) (dependencies ()) (exports ()) (profiles ((Debug mixed) (Release mixed))) (tests ()))
LISP
cat > "$workspace/projects/macro/modules/provider/provider.lxd" <<'LISP'
(lxd (kind module) (name "provider") (payload (module (name "provider") (version "1.0.0") (entry "") (sources ("src/lib/provider.lxs")) (dependencies ()) (exports ()) (profiles ((Debug mixed) (Release mixed))) (tests ()))))
LISP
cat > "$workspace/projects/macro/modules/consumer/consumer.lxd" <<'LISP'
(lxd (kind module) (name "consumer") (payload (module (name "consumer") (version "1.0.0") (entry "") (sources ("src/lib/consumer.lxs")) (dependencies (("projects/macro/modules/provider/provider.lxd" "1.0.0"))) (exports ()) (profiles ((Debug mixed) (Release mixed))) (tests ()))))
LISP
printf '%s\n' '(defmacro add-value (x) `(+ ,x 2))' > "$workspace/projects/macro/src/lib/provider.lxs"
printf '%s\n' '(defn sample ((x :i64)) :i64 (add-value x))' > "$workspace/projects/macro/src/lib/consumer.lxs"
artifact="$workspace/build-asm/projects/macro/src/lib/consumer.lxs/form-1.lxc"
check_dependency_native() {
    local label=$1 expected=$2
    [[ -s "$artifact" ]]
    if [[ $(uname -m) == aarch64 || $(uname -m) == arm64 ]]; then
        clang++ -O2 examples/native_driver.cpp -x assembler "$artifact" -x none -o "$work/dependency-$label"
        [[ $("$work/dependency-$label" 40) == "$expected" ]]
        printf 'PASS dependency %s: native result %s\n' "$label" "$expected"
    else
        clang++ --target=aarch64-linux-android21 -x assembler "$artifact" -x none -c -o "$work/dependency-$label.o"
        printf 'PASS dependency %s: ARM64 cross-assembly only (native result %s not executed)\n' "$label" "$expected"
    fi
}
"$cli" ide-task "$workspace" "$source" macro build modules/consumer/consumer.lxd Debug > "$work/project-build-before"
check_dependency_native before 42
cp "$artifact" "$work/before.lxc"
printf '%s\n' '(defmacro add-value (x) `(+ ,x 3))' > "$workspace/projects/macro/src/lib/provider.lxs"
"$cli" ide-task "$workspace" "$source" macro build modules/consumer/consumer.lxd Debug > "$work/project-build-after"
if cmp -s "$artifact" "$work/before.lxc"; then echo 'FAIL consumer native assembly did not change'; exit 1; fi
check_dependency_native after 43
echo 'PASS module dependency change rebuilt consumer ARM64 assembly'
