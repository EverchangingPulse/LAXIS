#!/usr/bin/env bash
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; fi
llvm=$(realpath "$1") qemu=$(realpath "$2") bootstrap=$(realpath "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
rt="$root/standalone-runtime"
proof="$root/standalone-proof"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
bash "$root/build-standalone-inline-assembly.sh" "$bootstrap" "$work/inline-lex.S"
cmp "$work/inline-lex.S" "$rt/editor-inline-generated.S"
cc="$llvm/aarch64-linux-android26-clang"
"$cc" -Wall -Wextra -Werror -static inline-lex.S "$rt/value-arena.S" "$rt/layout-lexeme.S" \
    "$rt/studio-wire-buffer.S" "$rt/editor-inline-events.S" "$rt/editor-inline-nodes.S" "$proof/editor-inline-lex-offline.c" "$proof/bionic-test-tls.S" -o inline-lex-test
(ulimit -s 256; timeout 15 "$qemu" ./inline-lex-test)
echo 'PASS: compiled LAXIS inline lexer preserves UTF-8 byte offsets, prefixes and bounds'
echo 'PASS: compiled scope admits known bindings and rejects opaque, ambiguous and shadowed forms'
echo 'PASS: compiled inline insertion and selection match the established five-field editor response'
