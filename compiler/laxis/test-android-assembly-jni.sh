#!/usr/bin/env bash
# Offline proof only: the running ARM64 leaf must not depend on the host bootstrap.
set -euo pipefail
if (( $# < 3 )); then
    echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2
    exit 2
fi
llvm=$1 qemu=$2 bootstrap=$3
root="$(cd -- "$(dirname -- "$0")" && pwd)"
managed="$root/integrated/managed"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' \
        'control-global-name?' closed-phase independent-ir-program independent-ir-assembly; do
        cat -- "$managed/arm64-$unit.lxs"
        printf '\n'
    done
    cat <<'LAXIS'
(defn emit-jni-proof (source)
    (list true (arm64-independent-native-emit-ir
        (arm64-independent-native-ir (read source)))))
LAXIS
} > emit.lxs
cat > jni.S <<'ASM'
.text
.p2align 2
.globl Java_org_nativelisp_proof_Arithmetic_compiledAdd
.type Java_org_nativelisp_proof_Arithmetic_compiledAdd,%function
.hidden lisp_entry
Java_org_nativelisp_proof_Arithmetic_compiledAdd:
    mov x0, x2
    b lisp_entry
.size Java_org_nativelisp_proof_Arithmetic_compiledAdd, .-Java_org_nativelisp_proof_Arithmetic_compiledAdd
.section .note.GNU-stack,"",%progbits
ASM
cat > test.S <<'ASM'
.text
.global _start
_start:
    ldr x0, =0x1010101010101010
    ldr x1, =0x2020202020202020
    mov x2, #-39
    bl Java_org_nativelisp_proof_Arithmetic_compiledAdd
    cmp x0, #EXPECTED
    cset x0, ne
    mov x8, #93
    svc #0
.section .note.GNU-stack,"",%progbits
ASM
emit() { "$qemu" "$bootstrap" call-task "$work/emit.lxs" emit-jni-proof "$1"; }
for test_case in '42 3' '-71 -110'; do
    read -r increment expected <<< "$test_case"
    emit "(defn probe-add ((value :i64)) :i64 (+ value $increment))" > compiled.S
    "$llvm/aarch64-linux-android26-clang" -shared -nostdlib -Wl,--no-undefined,-z,max-page-size=16384 \
        jni.S compiled.S -o libprobe.so
    "$llvm/llvm-readelf" -h -lW -d --dyn-syms -W libprobe.so > elf.txt
    grep -q AArch64 elf.txt
    grep -qw Java_org_nativelisp_proof_Arithmetic_compiledAdd elf.txt
    if grep -q '(NEEDED)' elf.txt; then echo 'Unexpected native dependency' >&2; exit 1; fi
    awk '$1=="LOAD" {found=1; if ($NF!="0x4000") bad=1} END {exit (!found || bad)}' elf.txt
    "$llvm/aarch64-linux-android26-clang" "-DEXPECTED=$expected" -Wl,--no-undefined -static -nostdlib \
        test.S jni.S compiled.S -o test-entry
    "$qemu" ./test-entry
done
if emit '(+ true 42)' > invalid.S 2> invalid.log; then
    echo 'Compiler accepted invalid typed operands' >&2
    exit 1
fi
test ! -s invalid.S
grep -q 'native operand type mismatch' invalid.log
printf 'PASS: dependency-free JNI entry to LAXIS-generated ARM64 code (QEMU ABI; not Android launch)\n'
