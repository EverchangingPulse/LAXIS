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
    echo '(defn emit (src) (list true (arm64-standalone-reader-unit (read src) (quote ((frame_limit 2 "laxis_frame_limit") (frame_slot_read 2 "laxis_frame_slot_read") (frame_slot_write 3 "laxis_frame_slot_write") (frame_arg_read 2 "laxis_frame_arg_read") (frame_field 3 "laxis_frame_field") (frame_kind 2 "laxis_frame_kind") (frame_scalar 3 "laxis_frame_scalar") (frame_payload 2 "laxis_frame_payload") (frame_lookup 3 "laxis_frame_lookup") (frame_invoke 5 "laxis_frame_invoke") (frame_report 3 "laxis_frame_report") (frame_primitive_arity 1 "laxis_reader_linked_arity") (frame_prototype 3 "laxis_frame_prototype") (frame_call_direct 4 "laxis_frame_call_direct") (frame_call_closure 5 "laxis_frame_call_closure") (frame_make_closure 4 "laxis_frame_make_closure") (frame_capture 2 "laxis_frame_capture") (frame_spend 1 "laxis_frame_spend"))))))'
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/standalone-runtime/../android-runtime/call-frame.lxs")
)" > generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
