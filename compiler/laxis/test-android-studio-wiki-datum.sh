#!/usr/bin/env bash
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
llvm=$(realpath -- "$2")
qemu=$(realpath -- "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
"$root/build-studio-layout-preferences-assembly.sh" "$bootstrap" preferences.S
bash "$root/build-studio-source-reader-assembly.sh" "$bootstrap" source-reader.S
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined \
    -Dlisp_entry=laxis_studio_preference_lex_entry -I"$root/android-runtime" \
    "$root/tests-android-studio-wiki-datum.c" preferences.S source-reader.S \
    "$root"/android-runtime/{layout-preferences-transport.c,native-callables.c,native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S,runtime-bindings-transport.c} \
    "$root"/standalone-runtime/{value-arena.S,layout-lex-driver.S,studio-layout-lex-generated.S,layout-lexeme.S,layout-token-cursor.S,layout-token-buffer.S} \
    "$root/standalone-proof/bionic-test-tls.S" -lm -o wiki-datum
timeout 15 "$qemu" ./wiki-datum "$root/../../lib/wiki-entries.lxd" "$root/../../lib/wiki-terms.lxd"
