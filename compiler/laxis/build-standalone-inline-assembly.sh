#!/usr/bin/env bash
# Offline-only compiler invocation. The APK never loads the bootstrap binary.
set -euo pipefail
if (( $# != 2 )); then echo "Usage: $0 LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2; exit 2; fi
bootstrap=$(realpath "$1")
out=$(realpath -m "$2")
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
    echo '(defn emit (src) (list true (arm64-standalone-inline-assembly (read src))))'
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$rt/layout-text.lxs" "$rt/editor-inline-lex.lxs" "$rt/editor-inline-tree.lxs" "$rt/editor-inline-scope.lxs")
$(sed '/^(defn studio_json_boolean/,$d' "$rt/studio-json-model.lxs" | sed 's/studio_json_/inline_json_/g')
$(cat "$rt/editor-inline-response.lxs")
)" > inline-lex.S
sed '$ {/^[[:space:]]*$/d;}' inline-lex.S > "$out"
