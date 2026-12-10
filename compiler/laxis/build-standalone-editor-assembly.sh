#!/usr/bin/env bash
# Offline-only compiler invocation. The APK never loads the bootstrap binary.
set -euo pipefail
if (( $# != 2 )); then echo "Usage: $0 LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2; exit 2; fi
bootstrap=$(realpath "$1")
out=$(realpath -m "$2")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
runtime="$root/standalone-runtime"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    echo '(defn emit (src) (list true (arm64-standalone-editor-assembly (read src))))'
} > compiler.lxs
model_source=$(sed -n '/^(defn studio_json_negative_digits /,/^(defn studio_json_boolean /{ /^(defn studio_json_boolean /!p; }' \
    "$runtime/studio-json-model.lxs")
"$bootstrap" call-task "$work/compiler.lxs" emit "($model_source
$(cat "$runtime/editor-delimiter-service.lxs")
)" > generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
