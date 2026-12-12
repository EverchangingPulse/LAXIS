#!/usr/bin/env bash
# Offline-only compiler invocation; the resulting reader has no C++ dependency.
set -euo pipefail
if (( $# != 2 )); then echo "Usage: $0 LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2; exit 2; fi
bootstrap=$(realpath "$1")
out=$(realpath -m "$2")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    echo '(defn emit (src) (list true (arm64-standalone-reader-unit (read src) (quote ((event_field 2 "laxis_event_field") (event_depth 2 "laxis_event_depth") (event_row 3 "laxis_event_row") (event_append 5 "laxis_event_append") (event_box_id 2 "laxis_event_box_id") (event_value_arity 2 "laxis_event_value_arity") (event_result_at 2 "laxis_event_result_at") (event_result_pair 3 "laxis_native_startup_pair") (event_remove 2 "laxis_event_remove") (event_invoke 5 "laxis_event_invoke"))))))'
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/android-runtime/event_registry.lxs")
)" > generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
