#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
cli=$(realpath "${1:-build/lisp}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
libs=(sequence meta control optimizer ui)
files=()
for lib in "${libs[@]}"; do files+=("lib/$lib.lisp"); done
"$cli" run "${files[@]}" tests/meta_advanced.lisp
for image in meta control optimizer ui; do
    "$cli" compile-library "lib/$image.lisp" "$work/$image.nlir"
    remaining=()
    for lib in "${libs[@]}"; do
        if [[ $lib != "$image" ]]; then remaining+=("lib/$lib.lisp"); fi
    done
    "$cli" run-compiled "lib/$image.lisp" "$work/$image.nlir" "${remaining[@]}" tests/meta_advanced.lisp
    echo "PASS $image generated library image"
done
printf '%s\n' '(defmacro plus-two (x) `(+ ,x 2))' '(defn sample ((x :i64)) :i64 (plus-two x))' > "$work/sample.lisp"
NATIVE_LISP_CLI="$cli" scripts/lbuild origins "$work/sample.lisp" > "$work/origins"
grep -F 'plus-two' "$work/origins" >/dev/null
grep -F 'sample.lisp' "$work/origins" >/dev/null
echo 'PASS macro origins CLI'
NATIVE_LISP_CLI="$cli" scripts/lbuild ir "$work/sample.lisp" > "$work/ir"
grep -F 'native-ir-v1 sample' "$work/ir" >/dev/null
NATIVE_LISP_CLI="$cli" scripts/lbuild emit-ir "$work/ir" > "$work/code.lxc"
typed='(defn sum-down ((n :i64) (total :i64)) :i64 (if (< n 1) total (sum-down (- n 1) (+ total n))))'
printf '%s\n' "$typed" > "$work/typed.lisp"
"$cli" native-ir "$work/typed.lisp" > "$work/typed.ir"
"$cli" emit-native-ir "$work/typed.ir" > "$work/ir-assembly.lxc"
"$cli" emit-arm64 "$typed" > "$work/source-assembly.lxc"
cmp "$work/source-assembly.lxc" "$work/ir-assembly.lxc"
echo 'PASS typed tail-call assembly matches direct and shared IR entry points'
if [[ $(uname -m) == aarch64 || $(uname -m) == arm64 ]]; then
    clang++ -O2 examples/native_driver.cpp -x assembler "$work/code.lxc" -x none -o "$work/native"
    [[ $("$work/native" 40) == 42 ]]
    echo 'PASS public IR ARM64 execution'
else
    clang++ --target=aarch64-linux-android21 -x assembler "$work/code.lxc" -x none -c -o "$work/code.o"
    echo 'PASS public IR ARM64 cross-assembly (not executed)'
fi
printf '%s\n' '(native-ir-v1 sample ((x :i64)) :i64 (constant :bool true ()))' > "$work/invalid.ir"
if "$cli" emit-native-ir "$work/invalid.ir" > "$work/error" 2>&1; then echo 'FAIL invalid IR accepted'; exit 1; fi
echo 'PASS invalid IR rejected'
printf '%s\n' '#@unknown-tag(1)' > "$work/invalid.lisp"
if "$cli" run "$work/invalid.lisp" > "$work/error" 2>&1; then echo 'FAIL unknown reader accepted'; exit 1; fi
echo 'PASS unknown reader rejected'
printf '%s\n' '(defphase-module M (syntax () (defn hidden (x) x)) (runtime ()))' '(import-phase M syntax hidden)' > "$work/invalid.lisp"
if "$cli" run "$work/invalid.lisp" > "$work/error" 2>&1; then echo 'FAIL private export accepted'; exit 1; fi
echo 'PASS private phase export rejected'
printf '%s\n' '(defmacro m (x) (hygienic-quote (+ ,x 2)))' '(defn sample ((x :i64)) :i64 (m x))' > "$work/invalid.lisp"
if "$cli" expand-macros "$work/invalid.lisp" > "$work/error" 2>&1; then echo 'FAIL contextual syntax lost during static expansion'; exit 1; fi
echo 'PASS unsupported contextual static syntax rejected'
