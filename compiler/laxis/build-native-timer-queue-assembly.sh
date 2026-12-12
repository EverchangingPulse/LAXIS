#!/usr/bin/env bash
# Offline-only compiler invocation; the resulting reader has no C++ dependency.
set -euo pipefail
mode=stock
if [[ ${1:-} == --owned-virtual ]]; then mode=owned; shift
elif [[ ${1:-} == --owned-virtual-runtime ]]; then mode=runtime; shift
elif [[ ${1:-} == --owned-virtual-fixture ]]; then mode=fixture; shift; fi
if (( $# != 2 )); then echo "Usage: $0 [--owned-virtual | --owned-virtual-runtime | --owned-virtual-fixture] LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2; exit 2; fi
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
    if [[ $mode == fixture ]]; then
        cat <<'LXS'
(defn emit (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (test_box 2 "laxis_native_box_i64")
          (test_dispatch 3 "laxis_native_app_dispatch")
          (test_map 6 "mmap") (test_unmap 2 "munmap")
          (test_arena_init 4 "laxis_app_arena_init")
          (test_kind 2 "laxis_arena_kind") (test_word 2 "laxis_arena_scalar_payload")
          (test_condition_from 2 "laxis_reader_native_condition_from_status")
          (test_condition_field 3 "laxis_reader_native_condition_field")
          (test_text_size 2 "laxis_native_text_size") (test_text_byte 3 "laxis_native_text_byte")
          (owned_timer_bind 4 "laxis_reader_owned_timer_bind")))
        ".text\n.global main\n.set main,laxis_reader_test\n")))
LXS
    elif [[ $mode == owned || $mode == runtime ]]; then
        cat <<'LXS'
(defn virtual-timer-symbols (node)
    ; Namespace shared scheduler definitions without copying their policy.
    (if (cons? node)
        (cons (virtual-timer-symbols (car node)) (virtual-timer-symbols (cdr node)))
        (if (symbol? node)
            (let ((name (text+ node)))
                (if (text-prefix? name "timer_") (read (text+ "virtual_core_" name)) node))
            node)))

(defn virtual-timer-source (src)
    (map virtual-timer-symbols
        (filter (fn (f) (not (arm64-control-name-member? (at f 1) '(timer_schedule timer_schedule_value)))) (read src))))

(defn emit (src)
    (list true (text+
        (arm64-standalone-reader-unit (virtual-timer-source src)
            '((native_buffer_capability 0 "")
              (owned_timer_callable_arity 2 "laxis_native_callable_arity")
              (owned_timer_apply 5 "laxis_reader_native_apply")
              (owned_timer_box 2 "laxis_native_box_i64")
              (owned_timer_bool 2 "laxis_native_startup_bool")
              (owned_timer_kind 2 "laxis_arena_kind")
              (owned_timer_word 2 "laxis_arena_scalar_payload")
              (virtual_core_timer_condition_text 2 "laxis_timer_condition_message")
              (virtual_core_timer_condition_type 1 "laxis_timer_condition_type")
              (virtual_core_timer_condition_raise 3 "laxis_reader_native_raise_error_value")))
        (timer-condition-assembly))))
(defn emit-owned-fixture-aliases () (list true (text+
        ".text\n.global laxis_native_timer_after\n.hidden laxis_native_timer_after\n.set laxis_native_timer_after,laxis_reader_owned_timer_after\n"
        ".global laxis_native_timer_advance\n.hidden laxis_native_timer_advance\n.set laxis_native_timer_advance,laxis_reader_owned_timer_advance\n"
        ".global laxis_native_timer_cancel\n.hidden laxis_native_timer_cancel\n.set laxis_native_timer_cancel,laxis_reader_owned_timer_cancel\n"
        ".global laxis_native_timer_every\n.hidden laxis_native_timer_every\n.set laxis_native_timer_every,laxis_reader_owned_timer_every\n"
        ".global laxis_native_timer_now\n.hidden laxis_native_timer_now\n.set laxis_native_timer_now,laxis_reader_owned_timer_clock\n")))
LXS
    else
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
    fi
} > compiler.lxs
src=("$root/android-runtime/timer_queue.lxs")
if [[ $mode == owned || $mode == runtime ]]; then src+=("$root/android-runtime/native_owned_virtual_timer.lxs")
elif [[ $mode == fixture ]]; then src=("$root/tests/native-owned-virtual-timer-owner.lxs"); fi
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "${src[@]}")
)" > generated.S
if [[ $mode == owned ]]; then "$bootstrap" call-task "$work/compiler.lxs" emit-owned-fixture-aliases >> generated.S; fi
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
