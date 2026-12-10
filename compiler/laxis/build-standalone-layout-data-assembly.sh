#!/usr/bin/env bash
# Offline-only compiler invocation. The APK never loads the bootstrap binary.
set -euo pipefail
if (( $# != 2 )); then echo "Usage: $0 LAXIS_BOOTSTRAP OUTPUT_DIRECTORY" >&2; exit 2; fi
bootstrap=$(realpath "$1")
out=$(realpath "$2")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
rt="$root/standalone-runtime"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    echo '(defn emit (src) (list true (arm64-standalone-layout-model-assembly (read src))))'
    echo '(defn emit-lex (src) (list true (arm64-standalone-i64-decision-assembly (read src))))'
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit-lex "$(cat "$rt/layout-lex-step.lxs")" > lex.S
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$rt/layout-tree.lxs" "$rt/layout-text.lxs" "$rt/layout-token-pack.lxs")
$(sed '/^; Higher bits identify/,$d' "$rt/layout-numeric.lxs")
$(cat "$rt/layout-value-stream.lxs")
)" > data.S
test -s lex.S && test -s data.S
sed '$ {/^[[:space:]]*$/d;}' lex.S > "$out/studio-layout-lex-generated.S"
sed '$ {/^[[:space:]]*$/d;}' data.S > "$out/studio-layout-data-generated.S"
