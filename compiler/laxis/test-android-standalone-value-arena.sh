#!/usr/bin/env bash
set -euo pipefail
if (( $# < 2 || $# > 4 )) || [[ $# == 4 && $4 != --sparse ]]; then
    echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64 [LAXIS_BOOTSTRAP [--sparse]]" >&2; exit 2
fi
bootstrap=
if (( $# >= 3 )); then bootstrap=$(realpath "$3"); fi
llvm=$(realpath "$1") qemu=$(realpath "$2")
root=$(cd -- "$(dirname -- "$0")" && pwd)
source="$root/standalone-runtime"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
cc="$llvm/aarch64-linux-android26-clang"
"$cc" -shared -nostdlib -Wl,--no-undefined,-z,max-page-size=16384 "$source/value-arena.S" -lc -o values.so
"$llvm/llvm-readelf" -h -lW -d --dyn-syms -W values.so > values-elf.txt
grep -q AArch64 values-elf.txt
mapfile -t libs < <(sed -n 's/.*(NEEDED).*\[\([^]]*\)\].*/\1/p' values-elf.txt)
test "${#libs[@]}" = 1 && test "${libs[0]}" = libc.so
awk '$1=="LOAD" {found=1; if ($NF!="0x4000") bad=1} END {exit (!found || bad)}' values-elf.txt
"$cc" -Wall -Wextra -Werror -static "$source/value-arena.S" "$source/value-arena-offline.c" \
    "$root/standalone-proof/bionic-test-tls.S" -o values-test
timeout 15 "$qemu" ./values-test
echo 'PASS: standalone ARM64 text and cons arena, with Bionic libc only'

if [[ -n $bootstrap ]]; then
    bash "$root/build-studio-source-reader-assembly.sh" --heap-roots-test "$bootstrap" heap-roots.S
    "$cc" -Wall -Wextra -Werror -static -DLAXIS_TEST_HEAP_ROOTS -I"$root/android-runtime" \
        "$source/value-arena.S" "$source/value-arena-offline.c" heap-roots.S \
        "$root/android-runtime/native-callable-slots.S" "$root/standalone-proof/bionic-test-tls.S" -o heap-roots-test
    timeout 15 "$qemu" ./heap-roots-test
fi


# Sparse hooks are opt-in and not part of the production marker or arena test.
if (( $# == 4 )); then
    bash "$root/build-studio-source-reader-assembly.sh" --heap-sparse-test "$bootstrap" sparse-mark.S
    bash "$root/build-native-callables-assembly.sh" --studio-sparse-boxes "$bootstrap" sparse-boxes.S
    "$cc" -Wall -Wextra -Werror -static -DLAXIS_TEST_HEAP_SPARSE \
        "$source/value-arena.S" "$source/value-arena-offline.c" sparse-mark.S sparse-boxes.S \
        "$root/android-runtime/native-callable-slots.S" "$root/standalone-proof/bionic-test-tls.S" -o sparse-mark-test
    timeout 15 "$qemu" ./sparse-mark-test
fi
