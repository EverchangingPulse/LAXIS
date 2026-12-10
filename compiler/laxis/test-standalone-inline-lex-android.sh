#!/usr/bin/env bash
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; fi
llvm=$(realpath "$1") qemu=$(realpath "$2") bootstrap=$(realpath "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
rt="$root/standalone-runtime"
proof="$root/standalone-proof"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    echo '(defn emit (src) (list true (arm64-standalone-inline-assembly (read src))))'
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$rt/layout-text.lxs" "$rt/editor-inline-lex.lxs" "$rt/editor-inline-tree.lxs" "$rt/editor-inline-scope.lxs")
$(sed '/^(defn studio_json_boolean/,$d' "$rt/studio-json-model.lxs")
$(cat "$rt/editor-inline-response.lxs")
)" > inline-lex.S
cc="$llvm/aarch64-linux-android26-clang"
"$cc" -Wall -Wextra -Werror -static inline-lex.S "$rt/value-arena.S" "$rt/layout-lexeme.S" \
    "$rt/studio-wire-buffer.S" "$rt/editor-inline-events.S" "$rt/editor-inline-nodes.S" "$proof/editor-inline-lex-offline.c" "$proof/bionic-test-tls.S" -o inline-lex-test
(ulimit -s 256; timeout 15 "$qemu" ./inline-lex-test)
echo 'PASS: compiled LAXIS inline lexer preserves UTF-8 byte offsets, prefixes and bounds'
echo 'PASS: compiled scope admits known bindings and rejects opaque, ambiguous and shadowed forms'
