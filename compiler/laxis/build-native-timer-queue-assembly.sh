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
    cat "$root/android-runtime/timer_condition_literals.lxs"; printf '\n'
    cat <<'LXS'
(defn emit (src)
    (list true (text+
        (arm64-standalone-reader-unit (read src)
            '((timer_field 2 "laxis_timer_field") (timer_set 3 "laxis_timer_set")
              (timer_box_id 2 "laxis_timer_box_id") (timer_row 3 "laxis_timer_row") (timer_write 7 "laxis_timer_write")
              (timer_value_arity 2 "laxis_timer_value_arity") (timer_reschedule 3 "laxis_timer_reschedule")
              (timer_invoke 4 "laxis_timer_invoke") (timer_wall_now 1 "laxis_timer_wall_now")
              (timer_wall_sleep 2 "laxis_timer_wall_sleep")
              (timer_condition_text 2 "laxis_timer_condition_message")
              (timer_condition_type 1 "laxis_timer_condition_type")
              (timer_condition_raise 3 "laxis_reader_native_raise_error_value")))
        (timer-condition-assembly))))
LXS
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/android-runtime/timer_queue.lxs")
)" > generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
