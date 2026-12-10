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
    echo '(defn emit (src) (list true (arm64-standalone-json-stream-assembly (read src))))'
} > compiler.lxs
# Reuse the exact proven text, integer and boolean encoders, substituting
# the byte sink and emitting only their representation-independent helpers.
scalars=$(
    sed '/^(defn studio_json_text_walk/,$d' "$rt/studio-json-text.lxs"
    sed '/^(defn studio_json_items/,$d' "$rt/studio-json-model.lxs"
)
"$bootstrap" call-task "$work/compiler.lxs" emit "($(sed 's/studio_json_/stream_json_/g;s/wire_put/stream_put/g' <<< "$scalars")
$(cat "$rt/studio-json-stream.lxs")
)" > generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
