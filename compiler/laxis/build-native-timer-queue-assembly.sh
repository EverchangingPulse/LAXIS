#!/usr/bin/env bash
# Offline-only compiler invocation; the resulting reader has no C++ dependency.
set -euo pipefail
mode=stock
if [[ ${1:-} == --owned-virtual ]]; then mode=owned; shift
elif [[ ${1:-} == --owned-virtual-safepoint ]]; then mode=safepoint; shift
elif [[ ${1:-} == --owned-virtual-safepoint-fixture ]]; then mode=safepoint-fixture; shift
elif [[ ${1:-} == --owned-virtual-runtime ]]; then mode=runtime; shift
elif [[ ${1:-} == --live-owned-services-abi ]]; then mode=live; shift
elif [[ ${1:-} == --owned-virtual-fixture ]]; then mode=fixture; shift
elif [[ ${1:-} == --owned-wall-clock-mock ]]; then mode=wall-mock; shift
elif [[ ${1:-} == --owned-wall-clock-real ]]; then mode=wall-real; shift; fi
retained_capacity=false
if [[ ${1:-} == --retained-service-capacity ]]; then
    [[ $mode == runtime ]] || { echo "Retained service capacity requires the standalone timer runtime" >&2; exit 2; }
    retained_capacity=true
    shift
fi
if (( $# != 2 )); then echo "Usage: $0 [--owned-virtual | --owned-virtual-safepoint | --owned-virtual-safepoint-fixture | --owned-virtual-runtime | --live-owned-services-abi | --owned-virtual-fixture | --owned-wall-clock-mock | --owned-wall-clock-real] LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2; exit 2; fi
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
    cat "$managed/arm64-timer-event-profile.lxs"; printf '\n'
    if [[ $mode == fixture || $mode == safepoint-fixture ]]; then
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
          (owned_timer_bind 4 "laxis_reader_owned_timer_bind")
          (test_private_now 1 "laxis_reader_interpreter_wall_now")
          (test_private_wait 2 "laxis_reader_interpreter_wall_wait")
          (test_clock_capture 1 "laxis_reader_owned_wall_capture")))
        ".text\n.global main\n.set main,laxis_reader_test\n")))
LXS
    elif [[ $mode == wall-mock || $mode == wall-real ]]; then
        cat <<'LXS'
(defn emit-wall (src gettime sleep entry)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        (append '((native_buffer_capability 0 "") (test_wall_map 6 "mmap") (test_wall_unmap 2 "munmap"))
            (list (list 'owned_wall_gettime 2 gettime) (list 'owned_wall_clock_nanosleep 4 sleep))))
        "\n.text\n.global main\n.set main," entry "\n")))
(defn emit-mock (src)
    (emit-wall src "laxis_reader_test_wall_mock_gettime" "laxis_reader_test_wall_mock_sleep" "laxis_reader_test_wall_main_mock"))
(defn emit-real (src)
    (emit-wall src "clock_gettime" "clock_nanosleep" "laxis_reader_test_wall_main_real"))
LXS
    elif [[ $mode == owned || $mode == runtime || $mode == live || $mode == safepoint ]]; then
        cat <<'LXS'
(defn virtual-timer-symbols (node)
    ; Namespace shared scheduler definitions without copying their policy.
    (if (cons? node)
        (cons (virtual-timer-symbols (car node)) (virtual-timer-symbols (cdr node)))
        (if (symbol? node)
            (let ((name (text+ node)))
                (if (text-prefix? name "timer_") (read (text+ "virtual_core_" name)) node))
            node)))

(defn virtual-timer-source (src wide)
    (map virtual-timer-symbols
        (filter (fn (f) (not (arm64-control-name-member? (at f 1) '(timer_schedule timer_schedule_value))))
            (arm64-timer-event-profile-forms (read src) wide))))

(defn emit (src wide)
    (list true (text+
        (arm64-standalone-reader-unit (virtual-timer-source src (read wide))
            (append (studio-live-imports) '((native_buffer_capability 0 "")
              (owned_wall_gettime 2 "clock_gettime")
              (owned_wall_clock_nanosleep 4 "clock_nanosleep")
              (owned_timer_callable_arity 2 "laxis_native_callable_arity")
              (owned_timer_apply 5 "laxis_reader_native_apply")
              (owned_timer_box 2 "laxis_native_box_i64")
              (owned_timer_bool 2 "laxis_native_startup_bool")
              (owned_timer_kind 2 "laxis_arena_kind")
              (owned_timer_word 2 "laxis_arena_scalar_payload")
              (interpreter_wall_unit 1 "laxis_native_box_unit")
              (virtual_core_timer_condition_text 2 "laxis_timer_condition_message")
              (virtual_core_timer_condition_type 1 "laxis_timer_condition_type")
              (virtual_core_timer_condition_raise 3 "laxis_reader_native_raise_error_value"))))
        (studio-live-thunks)
        (timer-condition-assembly)
        (interpreter-wall-thunk "laxis_reader_interpreter_wall_now" "laxis_reader_interpreter_wall_now_with" "x1")
        (interpreter-wall-thunk "laxis_reader_interpreter_wall_wait" "laxis_reader_interpreter_wall_wait_with" "x2"))))
; 24 bytes of writable LP64 timespec bookkeeping on this invocation's
; aligned stack. Not shared with a queue, guest callback or render owner.
(defn interpreter-wall-thunk (entry policy scratch)
    (text+ ".text\n.p2align 2\n.global " entry "\n.hidden " entry "\n" entry ":\n"
        "    stp x29, x30, [sp, #-48]!\n    mov x29, sp\n    add " scratch ", sp, #16\n"
        "    bl " policy "\n    ldp x29, x30, [sp], #48\n    ret\n"))
(defn emit-owned-fixture-aliases () (list true (text+
        ".text\n.global laxis_native_timer_after\n.hidden laxis_native_timer_after\n.set laxis_native_timer_after,laxis_reader_owned_timer_after\n"
        ".global laxis_native_timer_advance\n.hidden laxis_native_timer_advance\n.set laxis_native_timer_advance,laxis_reader_owned_timer_advance\n"
        ".global laxis_native_timer_cancel\n.hidden laxis_native_timer_cancel\n.set laxis_native_timer_cancel,laxis_reader_owned_timer_cancel\n"
        ".global laxis_native_timer_every\n.hidden laxis_native_timer_every\n.set laxis_native_timer_every,laxis_reader_owned_timer_every\n"
        ".global laxis_native_timer_now\n.hidden laxis_native_timer_now\n.set laxis_native_timer_now,laxis_reader_owned_timer_clock\n"
        ".global laxis_native_timer_run\n.hidden laxis_native_timer_run\n.set laxis_native_timer_run,laxis_reader_owned_timer_run\n")))
LXS
        if [[ $mode == live ]]; then
            cat <<'LXS'
(defn studio-live-imports ()
    '((studio_live_event_bind 3 "laxis_reader_owned_event_live_bind")
      (studio_live_event_on 5 "laxis_reader_owned_event_on")
      (studio_live_event_off 4 "laxis_reader_owned_event_off_value")
      (studio_live_event_emit 4 "laxis_reader_owned_event_live_emit")
      (studio_live_make_closure 2 "laxis_studio_live_make_closure")
      (studio_test_map 6 "mmap") (studio_test_unmap 2 "munmap")
      (studio_test_malloc 1 "malloc") (studio_test_free 1 "free")
      (studio_test_copy 3 "memcpy") (studio_test_fill 3 "memset")
      (studio_test_arena_init 4 "laxis_arena_init")
      (studio_test_env_init 6 "laxis_environment_init")
      (studio_test_callable 2 "laxis_native_function_new")
      (studio_test_car 2 "laxis_arena_car") (studio_test_cdr 2 "laxis_arena_cdr")
      (studio_test_install 2 "laxis_studio_test_install_thunk")
      (studio_test_text_view 3 "laxis_studio_test_text_view_thunk")))
(defn studio-live-thunk (op arity)
    (let ((label (text+ ".Lstudiolive" op)))
        (text+ ".p2align 2\n" label ":\n"
            "    cmp x2, #" arity "\n    b.ne .Lstudiolivearity\n"
            (if (< 0 arity) "    cbz x1, .Lstudiolivearity\n    ldr x2, [x1]\n" "    mov x2, #0\n")
            (if (= arity 2) "    ldr x3, [x1, #8]\n" "    mov x3, #0\n")
            "    mov x1, #" op "\n    b laxis_reader_live_service_call\n"
            ".pushsection .data.rel.ro.laxis_closure,\"aw\",%progbits\n"
            "    .quad " arity ", 0, " label "\n.popsection\n")))
(defn studio-test-abi ()
    (text+
        ".text\n.p2align 2\n.hidden laxis_studio_test_install_thunk\n"
        "laxis_studio_test_install_thunk:\n"
        "    mov x16, x0\n    mov x0, x1\n    br x16\n"
        ".p2align 2\n.hidden laxis_studio_test_text_view_thunk\n"
        "laxis_studio_test_text_view_thunk:\n"
        "    stp x29, x30, [sp, #-32]!\n    str x2, [sp, #16]\n"
        "    bl laxis_arena_text_view\n    ldr x2, [sp, #16]\n"
        "    stp x0, x1, [x2]\n    ldp x29, x30, [sp], #32\n    ret\n"
        ".global laxis_native_test_execute\n"
        ".set laxis_native_test_execute,laxis_reader_studio_native_test_execute\n"
        ".global laxis_native_test_result_dispose\n"
        ".set laxis_native_test_result_dispose,laxis_reader_studio_native_test_result_dispose\n"
        ".global laxis_native_test_append\n.hidden laxis_native_test_append\n"
        ".set laxis_native_test_append,laxis_reader_studio_native_test_append\n"))
(defn studio-live-thunks ()
    (text+ ".text\n.p2align 2\n.global __wrap_laxis_studio_launch_services\n"
           ".hidden __wrap_laxis_studio_launch_services\n"
           ".set __wrap_laxis_studio_launch_services,laxis_reader_studio_launch_owned_services\n"
           ".hidden laxis_studio_live_make_closure\n"
           "laxis_studio_live_make_closure:\n"
           "    adrp x9, .Lstudiolivedescriptors\n    add x9, x9, :lo12:.Lstudiolivedescriptors\n"
           "    mov x10, #24\n    madd x1, x1, x10, x9\n    mov x2, #0\n    b laxis_native_closure_new\n"
           ".Lstudiolivearity:\n    mov x0, #-51\n    ret\n"
           ".pushsection .data.rel.ro.laxis_closure,\"aw\",%progbits\n.p2align 3\n.Lstudiolivedescriptors:\n.popsection\n"
           (studio-test-abi)
           (studio-live-thunk 0 2) (studio-live-thunk 1 2) (studio-live-thunk 2 1)
           (studio-live-thunk 3 0) (studio-live-thunk 4 1) (studio-live-thunk 5 1)
           (studio-live-thunk 6 2) (studio-live-thunk 7 1) (studio-live-thunk 8 2)))
LXS
        else
            printf '%s\n' '(defn studio-live-imports () nil)' '(defn studio-live-thunks () "")'
        fi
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
if [[ $mode == safepoint ]]; then
    sed -i 's/(owned_timer_apply 5 "laxis_reader_native_apply")/(owned_timer_apply 5 "laxis_reader_owned_timer_apply_probe") (probe_real_apply 5 "laxis_reader_native_apply") (probe_closure_descriptor 2 "laxis_reader_closure_descriptor") (probe_closure_word 2 "laxis_reader_closure_word") (probe_capture_load 2 "laxis_native_arena_load_word_at") (probe_copy_captures 5 "laxis_reader_closure_copy_captures") (probe_cell_kind 2 "laxis_arena_kind") (probe_cr_cell_get 2 "laxis_reader_cr_cell_get")/' compiler.lxs
fi
if [[ $mode == safepoint-fixture ]]; then
    sed -i 's/(test_box 2 "laxis_native_box_i64")/(test_box 2 "laxis_native_box_i64") (test_probe_scratch 0 "laxis_native_timer_probe_scratch") (test_probe_reset 0 "laxis_native_timer_probe_reset") (test_probe_latch 1 "laxis_native_timer_probe_latch") (test_probe_cell_at 3 "laxis_native_timer_probe_cell_at")/' compiler.lxs
fi

src=("$root/android-runtime/timer_queue.lxs")
if [[ $mode == owned || $mode == runtime || $mode == live || $mode == safepoint ]]; then
    src+=("$root/android-runtime/native_timer_event_layout.lxs"
        "$root/android-runtime/native_owned_wall_clock.lxs" "$root/android-runtime/native_owned_virtual_timer.lxs"
        "$root/android-runtime/timer_clock_policy.lxs" "$root/android-runtime/native_interpreter_wall_clock.lxs")
elif [[ $mode == fixture ]]; then src=("$root/tests/native-owned-virtual-timer-owner.lxs");
elif [[ $mode == wall-mock || $mode == wall-real ]]; then
    src=("$root/android-runtime/native_owned_wall_clock.lxs" "$root/tests/native-owned-wall-clock.lxs")
fi
if [[ $mode == safepoint ]]; then
    src+=("$root/tests/native-owned-virtual-timer-observer.lxs")
fi
if [[ $mode == safepoint-fixture ]]; then
    sed -e 's/(own_check a aa 0 5)/(own_one_shot_probed a aa)/' -e 's/(defn test () :i64/(defn test_existing () :i64/' \
        "$root/tests/native-owned-virtual-timer-owner.lxs" > timer-owner-probe.lxs
    src=(timer-owner-probe.lxs "$root/tests/native-owned-virtual-timer-observer-fixture.lxs")
fi
if [[ $mode == live ]]; then src+=("$root/android-runtime/native_studio_live_services.lxs"
    "$root/android-runtime/native_studio_test_owner.lxs"); fi
entry=emit
if [[ $mode == wall-* ]]; then entry=emit-${mode#wall-}; fi
emit_options=()
if [[ $mode == owned || $mode == runtime || $mode == live || $mode == safepoint ]]; then
    emit_options+=("$retained_capacity")
fi
"$bootstrap" call-task "$work/compiler.lxs" "$entry" "($(cat "${src[@]}")
)" "${emit_options[@]}" > generated.S
if [[ $mode == owned || $mode == safepoint ]]; then "$bootstrap" call-task "$work/compiler.lxs" emit-owned-fixture-aliases >> generated.S; fi
if [[ $mode == safepoint ]]; then
    cat >> compiler.lxs <<'LXS'
(defn emit-owned-safepoint-fixture-aliases () (list true (text+
    ".text\n"
    ".global laxis_native_timer_probe_scratch\n.hidden laxis_native_timer_probe_scratch\n"
    ".set laxis_native_timer_probe_scratch,laxis_reader_owned_timer_probe_scratch\n"
    ".global laxis_native_timer_probe_reset\n.hidden laxis_native_timer_probe_reset\n"
    ".set laxis_native_timer_probe_reset,laxis_reader_owned_timer_probe_reset\n"
    ".global laxis_native_timer_probe_latch\n.hidden laxis_native_timer_probe_latch\n"
    ".set laxis_native_timer_probe_latch,laxis_reader_owned_timer_probe_latch\n"
    ".global laxis_native_timer_probe_cell_at\n.hidden laxis_native_timer_probe_cell_at\n"
    ".set laxis_native_timer_probe_cell_at,laxis_reader_probe_capture_cell_at\n")))

LXS
    "$bootstrap" call-task "$work/compiler.lxs" emit-owned-safepoint-fixture-aliases >> generated.S
fi
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
