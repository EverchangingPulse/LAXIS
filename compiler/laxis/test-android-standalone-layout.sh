#!/usr/bin/env bash
# Offline C++-free ARM64 transport and Studio auto-layout route smoke test.
set -euo pipefail
if (( $# != 3 )); then
    echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2
    exit 2
fi
llvm=$(realpath "$1") qemu=$(realpath "$2") bootstrap=$(realpath "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
repo=$(cd -- "$root/../.." && pwd)
proof="$root/standalone-proof"
managed="$root/integrated/managed"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
{
    for unit in require 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions; do
        cat -- "$managed/arm64-$unit.lxs"
        printf '\n'
    done
    cat <<'LXS'
(defn emit-decision (source)
    (list true (arm64-standalone-i64-decision-assembly (read source))))
LXS
} > compiler.lxs
emit() { "$qemu" "$bootstrap" call-task "$work/compiler.lxs" emit-decision "$1"; }
emit "$(cat "$proof/layout-policy.lxs")" > layout.S
awk '/^\(defn member\? / {print} /^\(defn adaptive-variant / {print;getline;print;getline;print}' \
    "$repo/android/app/src/main/assets/studio.lxs" > adaptive-original.lxs
test "$(wc -l < adaptive-original.lxs)" = 4
"$qemu" "$bootstrap" call-task "$proof/layout-oracle.lxs" oracle > expected.h

cc="$llvm/aarch64-linux-android26-clang"
"$cc" -shared -nostdlib -Wl,--no-undefined,-z,max-page-size=16384 \
    "$proof/studio-transport.S" "$proof/layout-request.S" layout.S -o layout-proof.so
"$llvm/llvm-readelf" -h -lW -d --dyn-syms -W layout-proof.so > layout-elf.txt
grep -q AArch64 layout-elf.txt
grep -qw Java_org_nativelisp_proof_StudioTransport_request layout-elf.txt
if grep -q '(NEEDED)' layout-elf.txt; then echo 'Unexpected native dependency' >&2; exit 1; fi
awk '$1=="LOAD" {found=1; if ($NF!="0x4000") bad=1} END {exit (!found || bad)}' layout-elf.txt

# The C sources serve only as offline fake JNI tables/runners.
flags=(-Werror -fno-stack-protector -ffreestanding -static -nostdlib -I "$work")
"$cc" "${flags[@]}" "$proof/test-entry.S" "$proof/studio-transport.S" "$proof/test-offline.c" -o transport-test
"$qemu" ./transport-test
"$cc" "${flags[@]}" "$proof/test-entry.S" "$proof/studio-transport.S" "$proof/layout-request.S" \
    layout.S "$proof/layout-offline.c" -o layout-test
"$qemu" ./layout-test
reject() {
    if emit "$1" > bad.S 2> bad.log; then
        echo 'Standalone compiler accepted unsupported decision' >&2
        exit 1
    fi
    test ! -s bad.S
    grep -qF "$2" bad.log
}
reject '(defn decision ((w :i64) (h :i64)) :i64 (if (< unknown 840) 0 1))' 'Unbound standalone decision operand'
reject '(defn decision ((w :i64) (h :i64)) :i64 (if (< w 4096) 0 1))' 'Standalone comparison immediate out of range'
reject '(defn decision ((w :i64) (w :i64)) :i64 0)' 'Duplicate standalone parameter'
reject '(defn decision ((w :i64) (h :i64)) :i64 (if (system w) 0 1))' 'Expected standalone i64 comparison'
printf 'PASS: compiled Studio auto-layout matches 11 reference cases; bounded transport; dependency-free ARM64 ELF\n'
