#!/usr/bin/env bash
# Generation is development-only; the output is linked directly into Studio.
set -euo pipefail
profile=studio
case ${1:-} in
    --standalone-app) profile=app; shift ;;
    --standalone-launch-owner) profile=owner; shift ;;
    --standalone-owner-retained) profile=owner-retained; shift ;;
    --standalone-owner-retained-test) profile=owner-retained-test; shift ;;
    --standalone-owner-capacity-test) profile=owner-capacity-test; shift ;;
    --standalone-owner-services) profile=owner-services; shift ;;
    --studio-json-owner) profile=json-owner; shift ;;
    --studio-json-owner-probe) profile=json-owner-probe; shift ;;
    --studio-session-owner) profile=session-owner; shift ;;
    --joint-studio-session-owner) profile=joint-session-owner; shift ;;
    --joint-condition-session-owner) profile=joint-condition-session-owner; shift ;;
    --joint-window-preview-session-owner) profile=joint-window-preview-session-owner; shift ;;
    --joint-project-compile-only-session-owner) profile=joint-project-session-owner; shift ;;
    --studio-session-owner-probe) profile=session-owner-probe; shift ;;
    --sparse-studio-session-owner) profile=sparse-session-owner; shift ;;
    --text-view) profile=view; shift ;;
esac
conditions=false
if [[ ${1:-} == --with-conditions ]]; then
    [[ $profile == joint-window-preview-session-owner ]] || exit 2
    conditions=true
    shift
fi
retained_capacity=false
if [[ ${1:-} == --retained-service-capacity ]]; then
    [[ $profile == owner-services ]] || { echo "Retained service capacity requires the standalone services profile" >&2; exit 2; }
    retained_capacity=true
    shift
fi
if (( $# != 2 )); then echo "Usage: $0 [--standalone-app|--standalone-launch-owner|--standalone-owner-retained|--standalone-owner-retained-test|--standalone-owner-capacity-test|--standalone-owner-services|--studio-json-owner|--studio-json-owner-probe|--studio-session-owner|--joint-studio-session-owner|--joint-condition-session-owner|--joint-window-preview-session-owner|--studio-session-owner-probe|--sparse-studio-session-owner|--text-view] LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2; exit 2; fi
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
    if [[ $profile == json-owner* ]]; then
        cat -- "$managed/arm64-studio-json-owner-emitter.lxs"
        printf '%s\n' '(defn emit-json-owner (src) (list true (arm64-studio-json-owner src)))'
        printf '%s\n' '(defn emit-json-owner-probe (src) (list true (arm64-studio-json-owner-probe src)))'
    fi
    if [[ $profile == *session-owner* ]]; then
        cat -- "$managed/arm64-studio-session-owner-emitter.lxs"
        if [[ $profile == joint-condition-session-owner || $conditions == true ]]; then
            cat -- "$managed/arm64-studio-condition-session-owner.lxs"
        fi
        if [[ $profile == joint-window-preview-session-owner ]]; then
            cat -- "$managed/arm64-closed-source-units.lxs"
            # Exact existing build-time declaration, not a second rewrite.
            awk '
                /^[(]defn launch-rewrite-exact / { found++; active=1 }
                active && /^$/ { active=0 }
                active { print }
                END { if (found != 1) exit 2 }
            ' "$root/build-native-workspace-seed-assembly.sh"
            for unit in layout lifecycle selected frame-request frame-payload input-payload; do
                cat -- "$managed/arm64-studio-window-preview-$unit.lxs"; printf '\n'
            done
            printf '%s\n' '(defn emit-joint-window-preview-session-owner
                (src joint project layout support state frame-core frame-code utf8 requests dispatch conditions)
                (list true (text+
                    (arm64-studio-session-owner-with-preview src
                        (read joint) (read project) (read layout) (read support) (quote plain-joint-tasks) (read conditions))
                    (arm64-studio-window-preview-frame-payload
                        (read state) (read frame-core) (read frame-code) (read utf8) requests
                        (quote plain-joint-tasks))
                    (arm64-studio-window-preview-input-payload
                        (read utf8) (read dispatch) requests (quote plain-joint-tasks)))))'
        fi
        if [[ $profile == joint-condition-session-owner ]]; then
            printf '%s\n' '(defn emit-joint-condition-session-owner (src joint selected)
                (list true (arm64-studio-session-owner-with-condition src (read joint) (read selected))))'
        fi
        if [[ $profile == joint-project-session-owner ]]; then
            cat -- "$managed/arm64-project-compile-only-profile.lxs"
            printf '%s\n' '(defn emit-joint-project-session-owner (src joint) (list true (arm64-studio-session-owner-with-project-compile-only src (read joint))))'
        fi
        printf '%s\n' '(defn emit-session-owner (src sparse?) (list true (arm64-studio-session-owner src (read sparse?))))'
        printf '%s\n' '(defn emit-joint-session-owner (src joint) (list true (arm64-studio-session-owner-with-joint src false (read joint))))'
        printf '%s\n' '(defn emit-session-owner-probe (src) (list true (arm64-studio-session-owner-probe src)))'
    fi
    if [[ $profile == owner-services ]]; then
        cat -- "$managed/arm64-owned-event-emitter.lxs" "$managed/arm64-timer-event-profile.lxs"
    fi
    cat <<'LXS'
(defn emit-standalone-arena-readers (source calls)
    (list true
        (arm64-standalone-reader-unit
            (append (filter (fn (form) (arm64-control-name-member? (at form 1)
                                   '(cc_arena_ok cc_handle_ok cc_kind cc_field)))
                    (read source))
                (filter (fn (form) (eq? (at form 1) 'circular_find_function)) (read calls)))
            '((native_buffer_capability 0 "")))))

(defn emit-studio-source-call (entry target count)
    (text+ ".weak " target "\n.text\n.p2align 2\n.hidden " entry "\n" entry ":\n"
        "    stp x29, x30, [sp, #-32]!\n    mov x29, sp\n"
        (if (= count 1) "    str x1, [sp, #16]\n" "    stp x1, x2, [sp, #16]\n")
        "    add x1, sp, #16\n    mov x2, #" count "\n    bl " target "\n"
        "    ldp x29, x30, [sp], #32\n    ret\n"))

(defn emit-app-reply-abi ()
    ; Supply two three-word stack descriptors; policy is in app_reply.
    (text+ ".text\n.p2align 2\n.global laxis_native_app_reply\n"
        ".type laxis_native_app_reply,%function\nlaxis_native_app_reply:\n"
        "    stp x29, x30, [sp, #-64]!\n    mov x29, sp\n"
        "    add x3, sp, #16\n    add x4, sp, #40\n"
        "    bl laxis_reader_app_reply\n    ldp x29, x30, [sp], #64\n    ret\n"
        ".size laxis_native_app_reply, .-laxis_native_app_reply\n"))

(defn launch-owner-alias (api name)
    (text+ ".global " api "\n.hidden " api "\n.type " api ",%function\n"
        ".set " api ",laxis_reader_" name "\n"))

(defn emit-retained-owner-services (source wide)
    (emit-owned-event-runtime-with-factory
        (arm64-timer-event-profile-forms (read source) (read wide))
        "laxis_reader_app_session_service_function"))

(defn launch-owner-imports ()
    '((native_buffer_capability 0 "")
      (launch_byte 2 "laxis_aot_byte")
      (launch_arena_init 4 "laxis_app_arena_init")
      (launch_environment_init 6 "laxis_environment_init")
      (launch_box_text 3 "laxis_arena_text")
      (launch_input_valid 3 "laxis_reader_app_launch_inputs")
      (launch_parse_state_leased 3 "laxis_reader_app_state_parse_leased")
      (launch_reply_state 3 "laxis_reader_app_reply_state")
      (launch_app_dispatch 2 "laxis_native_app_dispatch")
      (launch_app_reply 3 "laxis_native_app_reply")
      (launch_wire_init 3 "laxis_studio_wire_init")
      (launch_wire_clear 1 "laxis_studio_wire_clear")
      (launch_wire_data 1 "laxis_studio_wire_data")
      (launch_wire_capacity 1 "laxis_studio_wire_capacity")
      (launch_compare 3 "memcmp")
      (launch_copy 3 "memmove")
      (launch_map 6 "mmap")
      (launch_unmap 2 "munmap")))

(defn emit-launch-owner (source)
    (list true (text+
        (arm64-standalone-reader-unit (read source) (launch-owner-imports))
        (launch-owner-alias "laxis_native_app_render" "app_owner_render")
        (launch-owner-alias "laxis_app_input_peek" "app_owner_peek")
        (launch-owner-alias "laxis_app_input_take" "app_owner_take")
        (launch-owner-alias "laxis_app_input_charge" "app_owner_charge"))))

; These boxed signatures match the existing compiled timer/event owners.
; Define branches rather than aliases because the owners are in other objects.
(defn launch-retained-service-exports ()
    (apply text+
        (map (fn (binding)
            (let ((api (car binding)) (owner (at binding 1)))
                (text+ ".text\n.p2align 2\n.global " api "\n.hidden " api "\n"
                    ".type " api ",%function\n" api ":\n"
                    "    b " owner "\n.size " api ", .-" api "\n")))
            '(("laxis_native_timer_after" "laxis_reader_owned_timer_after")
              ("laxis_native_timer_every" "laxis_reader_owned_timer_every")
              ("laxis_native_timer_cancel" "laxis_reader_owned_timer_cancel")
              ("laxis_native_timer_now" "laxis_reader_owned_timer_clock")
              ("laxis_native_timer_advance" "laxis_reader_owned_timer_advance")
              ("laxis_native_timer_run" "laxis_reader_owned_timer_run")
              ("laxis_native_event_subscribe" "laxis_reader_owned_event_session_on")
              ("laxis_native_event_unsubscribe" "laxis_reader_owned_event_session_off")
              ("laxis_native_event_list" "laxis_reader_owned_event_session_emit")))))

(defn launch-retained-forms (source)
    (filter (fn (form) (not (eq? (at form 1) 'launch_slots))) (read source)))

(defn launch-retained-imports ()
    (append (filter (fn (binding) (not (eq? (car binding) 'launch_arena_init)))
                (launch-owner-imports))
        '((launch_slots 0 "laxis_reader_retained_launch_slots")
          (launch_arena_init 4 "laxis_reader_retained_arena_init")
          (session_condition_from 2 "laxis_reader_native_condition_from_status")
          (session_condition_field 3 "laxis_reader_native_condition_field")
          (session_failure_reply 3 "laxis_reader_studio_json_failure"))))

(defn emit-retained-arena (source)
    (list true
        (arm64-standalone-reader-unit (read source)
            '((native_buffer_capability 0 "")
              (event_timer_arena_slot_limit 0 "laxis_reader_event_timer_arena_slot_limit")
              (event_timer_arena_words 1 "laxis_reader_event_timer_arena_words")))))

(defn emit-retained-heap (heap-source)
    (arm64-standalone-reader-unit (read heap-source)
        '((native_buffer_capability 0 "")
          (cc_arena_ok 2 "laxis_reader_retained_arena_ok")
          (cc_handle_ok 3 "laxis_reader_cc_handle_ok")
          (cc_kind 3 "laxis_reader_cc_kind")
          (cc_field 4 "laxis_reader_cc_field")
          (event_timer_owner_capacity 0 "laxis_reader_event_timer_owner_capacity")
          (event_timer_owner_levels 0 "laxis_reader_event_timer_owner_levels")
          (event_timer_owner_magic 0 "laxis_reader_event_timer_owner_magic")
          (event_timer_owner_timer_words 0 "laxis_reader_event_timer_owner_timer_words")
          (timer_event_public_capacity 1 "laxis_reader_timer_event_public_capacity")
          (timer_event_public_timer_words 1 "laxis_reader_timer_event_public_timer_words")
          (timer_event_public_event_words 1 "laxis_reader_timer_event_public_event_words"))))

(defn emit-retained-closures (source)
    (list true (text+
        (arm64-standalone-reader-unit (read source)
            '((native_buffer_capability 0 "")
              (launch_scope_bytes 0 "laxis_reader_launch_scope_bytes")
              (launch_owner_bytes 0 "laxis_reader_launch_owner_bytes")
              (launch_arena_bytes 0 "laxis_reader_launch_arena_bytes")
              (launch_slots 0 "laxis_reader_retained_launch_slots")
              (cc_arena_ok 2 "laxis_reader_retained_arena_ok")
              (app_session_input_slots 1 "laxis_reader_app_session_input_slots")
              (app_session_input_pool_valid 1 "laxis_reader_app_session_input_pool_valid")
              (app_session_input_at 2 "laxis_reader_app_session_input_at")
              (app_retire_vacant 3 "laxis_reader_app_retire_vacant")
              (app_session_existing_descriptor 4 "laxis_reader_circular_find_function")
              (session_dense_closure 3 "__real_laxis_native_closure_new")
              (session_dense_pair 3 "__real_laxis_native_startup_pair")
              (session_dense_cell_new 2 "__real_laxis_native_cell_new")
              (session_dense_cell_get 2 "__real_laxis_native_cell_get")))
        (launch-owner-alias "__wrap_laxis_native_closure_new" "app_session_closure_new")
        (launch-owner-alias "__wrap_laxis_native_startup_pair" "app_session_capture_pair")
        (launch-owner-alias "__wrap_laxis_native_cell_new" "app_session_cell_new")
        (launch-owner-alias "__wrap_laxis_native_cell_get" "app_session_cell_get"))))

(defn emit-launch-owner-retained (owner-source retained-source heap-source)
    (let ((forms (append (launch-retained-forms owner-source) (read retained-source))))
        (list true (text+
            (emit-retained-heap heap-source)
            (arm64-standalone-reader-unit forms
                (append (launch-retained-imports)
                    '((session_event_words 0 "laxis_reader_owned_event_combined_words")
                      (session_prepare_events 3 "laxis_reader_owned_event_prepare_combined")
                      (session_timer_words 1 "laxis_reader_owned_timer_words")
                      (session_bind_timer 3 "laxis_reader_owned_timer_bind_combined")
                      (cc_arena_ok 2 "laxis_reader_retained_arena_ok")
                      (cc_handle_ok 3 "laxis_reader_cc_handle_ok")
                      (cc_kind 3 "laxis_reader_cc_kind")
                      (cc_field 4 "laxis_reader_cc_field")
                      (event_timer_owner_capacity 0 "laxis_reader_event_timer_owner_capacity")
                      (event_timer_owner_levels 0 "laxis_reader_event_timer_owner_levels")
                      (event_timer_owner_magic 0 "laxis_reader_event_timer_owner_magic")
                      (event_timer_owner_timer_words 0 "laxis_reader_event_timer_owner_timer_words")
                      (native_heap_capture_partial_roots 4 "laxis_reader_native_heap_capture_partial_roots")
                      (native_heap_mark_root_bitmap 6 "laxis_reader_native_heap_mark_root_bitmap")
                      (heap_mark_ring_record_end 4 "laxis_reader_heap_mark_ring_record_end"))))
            (launch-owner-alias "laxis_native_app_render" "app_owner_render")
            (launch-owner-alias "laxis_app_input_peek" "app_owner_peek")
            (launch-owner-alias "laxis_app_input_take" "app_owner_take")
            (launch-owner-alias "laxis_app_input_charge" "app_owner_charge")
            (launch-retained-service-exports)
            (launch-owner-alias "laxis_native_app_session_create" "app_session_create")
            (launch-owner-alias "laxis_native_app_session_render" "app_session_render")
            (launch-owner-alias "laxis_native_app_registry_start" "app_registry_start")
            (launch-owner-alias "laxis_native_app_registry_render" "app_registry_render")
            (launch-owner-alias "laxis_native_app_registry_close" "app_registry_close")
            (launch-owner-alias "laxis_native_app_session_close" "app_session_close")))))

(defn emit-launch-owner-retained-test (owner-source retained-source heap-source fixture-source)
    (let ((forms (append (launch-retained-forms owner-source) (append (read retained-source) (read fixture-source)))))
        (list true (text+
            (emit-retained-heap heap-source)
            (arm64-standalone-reader-unit forms
                (append (launch-retained-imports)
                    '((session_test_timer_after 3 "laxis_reader_owned_timer_after")
                      (session_event_words 0 "laxis_reader_owned_event_combined_words")
                      (session_prepare_events 3 "laxis_reader_owned_event_prepare_combined")
                      (session_timer_words 1 "laxis_reader_owned_timer_words")
                      (session_bind_timer 3 "laxis_reader_owned_timer_bind_combined")
                      (cc_arena_ok 2 "laxis_reader_retained_arena_ok")
                      (cc_handle_ok 3 "laxis_reader_cc_handle_ok")
                      (cc_kind 3 "laxis_reader_cc_kind")
                      (cc_field 4 "laxis_reader_cc_field")
                      (event_timer_owner_capacity 0 "laxis_reader_event_timer_owner_capacity")
                      (event_timer_owner_levels 0 "laxis_reader_event_timer_owner_levels")
                      (event_timer_owner_magic 0 "laxis_reader_event_timer_owner_magic")
                      (event_timer_owner_timer_words 0 "laxis_reader_event_timer_owner_timer_words")
                      (native_heap_capture_partial_roots 4 "laxis_reader_native_heap_capture_partial_roots")
                      (native_heap_mark_root_bitmap 6 "laxis_reader_native_heap_mark_root_bitmap")
                      (heap_mark_ring_record_end 4 "laxis_reader_heap_mark_ring_record_end"))))
            (launch-owner-alias "laxis_native_app_render" "app_owner_render")
            (launch-owner-alias "laxis_app_input_peek" "app_owner_peek")
            (launch-owner-alias "laxis_app_input_take" "app_owner_take")
            (launch-owner-alias "laxis_app_input_charge" "app_owner_charge")
            (launch-retained-service-exports)
            (launch-owner-alias "laxis_native_app_session_create" "app_session_create")
            (launch-owner-alias "laxis_native_app_session_render" "app_session_render")
            (launch-owner-alias "laxis_native_app_registry_start" "app_registry_start")
            (launch-owner-alias "laxis_native_app_registry_render" "app_registry_render")
            (launch-owner-alias "laxis_native_app_registry_close" "app_registry_close")
            (launch-owner-alias "laxis_native_app_session_close" "app_session_close")
            (launch-owner-alias "main" "app_session_test_main")))))

(defn emit (source view profile)
    (list true (text+
        ".global laxis_studio_json_text_length\n.hidden laxis_studio_json_text_length\n.set laxis_studio_json_text_length,laxis_reader_studio_json_item_length\n"
        ".global laxis_studio_json_text_byte\n.hidden laxis_studio_json_text_byte\n.set laxis_studio_json_text_byte,laxis_reader_studio_json_item_byte\n"
        (arm64-standalone-reader-unit (read view)
            '((json_view_length 3 "laxis_arena_view_length")
              (json_text_view 2 "laxis_arena_text_view")
              (json_symbol_view 2 "laxis_arena_symbol_view")
              (json_view_octet 2 "laxis_aot_byte")))
        (if (eq? profile "view") "" (text+
        (if (eq? profile "studio")
            (text+ ".weak laxis_aot_studio_render_view\n.weak laxis_reader_worker_transfer_outcome\n"
                ".weak laxis_reader_session_owner_console_gate\n.weak laxis_reader_session_owner_wire_lease\n"
                ".weak laxis_reader_session_owner_transcript_get\n.weak laxis_reader_transcript_owner_valid\n"
                ".weak laxis_reader_transcript_wire_bind\n.weak laxis_reader_transcript_wire_rewind\n.weak laxis_reader_transcript_wire_matches\n"
                ".text\n.hidden laxis_render_transcript_gate\nlaxis_render_transcript_gate:\n"
                "    adrp x16,:got:laxis_reader_session_owner_console_gate\n"
                "    ldr x16,[x16,:got_lo12:laxis_reader_session_owner_console_gate]\n"
                "    cbz x16,1f\n    br x16\n1:  mov x0,#0\n    ret\n"
                ".hidden laxis_render_transcript_load\nlaxis_render_transcript_load:\n    ldr x0,[x0]\n    ret\n"
                ".hidden laxis_render_transcript_store\nlaxis_render_transcript_store:\n    str x1,[x0]\n    mov x0,#0\n    ret\n"
                (emit-studio-source-call "laxis_studio_compile_call" "laxis_aot_studio_compile_selection" 1)
                (emit-studio-source-call "laxis_studio_voice_call" "laxis_aot_studio_voice_preview" 1)
                (emit-studio-source-call "laxis_studio_structure_call" "laxis_aot_studio_structural_edit" 2)
                (emit-studio-source-call "laxis_studio_diagnostic_call" "laxis_aot_studio_live_diagnostics" 2))
            (text+ ".global laxis_reader_studio_json_success\n.hidden laxis_reader_studio_json_success\n.set laxis_reader_studio_json_success,laxis_reader_studio_json_write_reply\n"
                (emit-app-reply-abi)))
        (arm64-standalone-reader-unit (read source)
        '((native_buffer_capability 0 "")
          (render_transcript_owner_gate 1 "laxis_render_transcript_gate")
          (session_owner_wire_lease 1 "laxis_reader_session_owner_wire_lease")
          (session_owner_transcript_get 1 "laxis_reader_session_owner_transcript_get")
          (transcript_owner_valid 2 "laxis_reader_transcript_owner_valid")
          (transcript_wire_bind 5 "laxis_reader_transcript_wire_bind")
          (transcript_wire_rewind 2 "laxis_reader_transcript_wire_rewind")
          (transcript_wire_matches 5 "laxis_reader_transcript_wire_matches")
          (completion_next 4 "laxis_reader_native_studio_completion_next")
          (transcript_model_box 3 "laxis_arena_text")
          (transcript_model_load 1 "laxis_render_transcript_load")
          (text_writer_load 1 "laxis_render_transcript_load")
          (text_writer_store 2 "laxis_render_transcript_store")
          (stream_put 2 "laxis_studio_wire_put")
          (stream_append 3 "laxis_studio_wire_copy")
          (stream_json_text_byte 2 "laxis_reader_studio_json_text_byte")
          (render_memcpy 3 "memcpy")
          (render_mmap 6 "mmap")
          (render_munmap 2 "munmap")
          (render_invoke 3 "laxis_aot_studio_render_view")
          (render_compile 2 "laxis_studio_compile_call")
          (render_voice 2 "laxis_studio_voice_call")
          (render_structure 3 "laxis_studio_structure_call")
          (query_readonly_call 3 "laxis_studio_diagnostic_call")
          (query_box 3 "laxis_native_startup_literal_text")
          (render_transfer_outcome 7 "laxis_reader_worker_transfer_outcome")
          (arena_lexeme_length 2 "laxis_studio_json_text_length")
          (arena_lexeme_byte 3 "laxis_studio_json_text_byte")
          (app_buffer_data 1 "laxis_studio_wire_data")
          (app_buffer_used 1 "laxis_studio_wire_used")
          (app_wire_capacity 1 "laxis_studio_wire_capacity")
          (app_wire_clear 1 "laxis_studio_wire_clear")
          (app_wire_init 3 "laxis_studio_wire_init")
          (app_scratch_malloc 1 "malloc")
          (app_scratch_free 1 "free")
          (app_input_peek 1 "laxis_app_input_peek")
          (app_input_take 1 "laxis_app_input_take")
          (app_input_charge 1 "laxis_app_input_charge")
          (app_box_state_scalar 3 "laxis_arena_scalar")
          (app_pair 3 "laxis_native_startup_pair")
          (app_arena 1 "laxis_native_arena")
          (app_text_sink_new 0 "laxis_native_text_sink_new")
          (app_text_sink_byte 2 "laxis_native_text_sink_byte")
          (app_text_sink_done 3 "laxis_native_text_sink_done"))))))))
LXS
} > compiler.lxs
if [[ $profile == json-owner-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-json-owner-probe \
        "($(cat "$root/tests_studio_json_owner.lxs")
)" > generated.S
    test -s generated.S
    sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
    exit
fi
if [[ $profile == json-owner ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-json-owner \
        "($(cat "$root/android-runtime/studio_json_owner.lxs")
)" > generated.S
    test -s generated.S
    sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
    exit
fi
if [[ $profile == session-owner-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-session-owner-probe \
        "($(cat "$root/tests_studio_session_owner.lxs")
)" > generated.S
    test -s generated.S
    sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
    exit
fi
if [[ $profile == joint-window-preview-session-owner ]]; then
    runtime="$root/android-runtime"
    condition_source='()'
    if [[ $conditions == true ]]; then
        condition_source="($(cat "$runtime/studio_session_condition_selected.lxs")
)"
    fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-joint-window-preview-session-owner \
        "($(cat "$runtime/native_timer_event_layout.lxs" "$runtime/studio_session_owner.lxs" "$runtime/studio-console-transcript-owner.lxs" "$runtime/studio-console-transcript-wire-lease.lxs")
)" "($(cat "$runtime/studio_session_joint_run.lxs")
)" "($(cat "$runtime/native_project_compiler_stage.lxs")
)" "($(cat "$runtime/studio_session_preview_layout.lxs")
)" "($(cat "$runtime/native_console_window_preview_lease.lxs" "$runtime/native_console_window_preview_lifecycle.lxs" "$runtime/studio_session_preview_attachment.lxs" "$runtime/studio_session_preview_selected.lxs")
)" "($(cat "$runtime/native_console_window_state.lxs")
)" "($(cat "$rt/mobile-window-frame.lxs")
)" "($(cat "$runtime/native_console_window_preview_frame.lxs")
)" "($(cat "$runtime/native_console_window_preview_input.lxs")
)" "$(cat "$runtime/studio_session_preview_requests.lxs")" \
        "($(cat "$rt/mobile-window-dispatch.lxs")
)" "$condition_source" > generated.S
    test -s generated.S
    # Retain this PC-relative relocation even with --gc-sections. A
    # Preview raw owner cannot silently link to the ordinary Window seed.
    cat >> generated.S <<'ASM'
.pushsection .rodata.laxis_window_preview_pair_v1,"aR",%progbits
.p2align 3
.hidden laxis_window_preview_worker_v1
.xword laxis_window_preview_worker_v1 - .
.popsection
ASM
    sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
    exit
fi
if [[ $profile == joint-condition-session-owner ]]; then
    runtime="$root/android-runtime"
    "$bootstrap" call-task "$work/compiler.lxs" emit-joint-condition-session-owner \
        "($(cat "$runtime/native_timer_event_layout.lxs" "$runtime/studio_session_owner.lxs" "$runtime/studio-console-transcript-owner.lxs" "$runtime/studio-console-transcript-wire-lease.lxs")
)" "($(cat "$runtime/studio_session_joint_run.lxs")
)" "($(cat "$runtime/studio_session_condition_selected.lxs")
)" > generated.S
    test -s generated.S
    sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
    exit
fi
if [[ $profile == joint-session-owner || $profile == joint-project-session-owner ]]; then
    owner_entry=emit-joint-session-owner
    if [[ $profile == joint-project-session-owner ]]; then owner_entry=emit-joint-project-session-owner; fi
    "$bootstrap" call-task "$work/compiler.lxs" "$owner_entry" \
        "($(cat "$root/android-runtime/native_timer_event_layout.lxs" "$root/android-runtime/studio_session_owner.lxs" "$root/android-runtime/studio-console-transcript-owner.lxs" "$root/android-runtime/studio-console-transcript-wire-lease.lxs")
)" "($(cat "$root/android-runtime/studio_session_joint_run.lxs")
)" > generated.S
    test -s generated.S
    sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
    exit
fi
if [[ $profile == *session-owner ]]; then
    sparse=false
    if [[ $profile == sparse-session-owner ]]; then sparse=true; fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-session-owner \
        "($(cat "$root/android-runtime/native_timer_event_layout.lxs" "$root/android-runtime/studio_session_owner.lxs" "$root/android-runtime/studio-console-transcript-owner.lxs" "$root/android-runtime/studio-console-transcript-wire-lease.lxs")
)" "$sparse" > generated.S
    test -s generated.S
    sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
    exit
fi
if [[ $profile == owner-services ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-retained-owner-services \
        "($(cat "$root"/android-runtime/{event_registry,native_timer_event_layout,native_owned_event,native_owned_event_activation,native_disposable_services}.lxs)
)" "$retained_capacity" > generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-standalone-arena-readers \
        "($(cat "$root/native_circular_cons.lxs")
)" "($(cat "$root/android-runtime/native_circular_cons_calls.lxs")
)" >> generated.S
    test -s generated.S
    cp generated.S "$out"
    exit
fi
if [[ $profile == owner-retained || $profile == owner-retained-test || $profile == owner-capacity-test ]]; then
    entry=emit-launch-owner-retained
    args=("($(cat "$root/android-runtime/standalone-app-owner.lxs")
)" "($(cat "$root"/android-runtime/standalone-app-session-{owner,retire,registry}.lxs)
)" "($(cat "$root"/android-runtime/native_heap_{mark,roots}.lxs)
)")
    if [[ $profile != owner-retained ]]; then
        entry=emit-launch-owner-retained-test
        fixture=tests_standalone_app_session_owner.lxs
        if [[ $profile == owner-capacity-test ]]; then fixture=tests_standalone_app_capacity_owner.lxs; fi
        args+=("($(cat "$root/$fixture")
)")
    fi
    "$bootstrap" call-task "$work/compiler.lxs" "$entry" "${args[@]}" > generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-retained-arena \
        "($(cat "$root/android-runtime/standalone-app-session-arena.lxs")
)" >> generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-retained-closures \
        "($(cat "$root/android-runtime/standalone-app-session-closures.lxs")
)" >> generated.S
    test -s generated.S
    sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
    exit
fi
if [[ $profile == owner ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-launch-owner \
        "($(cat "$root/android-runtime/standalone-app-owner.lxs")
)" > generated.S
    test -s generated.S
    sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
    exit
fi
inputs=("$rt/studio-json-text.lxs" "$rt/studio-json-model.lxs" "$root/android-runtime/studio-request-json.lxs")
if [[ $profile == app ]]; then
    inputs+=("$root/android-runtime/standalone-app-reply.lxs" "$root/android-runtime/standalone-app-state.lxs")
else
    # The Studio wire primitive accepts at most 128 bytes per copy. The
    # shared JSON escape walker may produce arbitrarily long plain runs.
    sed '/^(defn stream_json_event/,$d; s/(stream_append /(transcript_stream_append /g' \
        "$rt/studio-json-stream.lxs" > transcript-stream.lxs
    printf '%s\n' '(defn transcript_stream_append ((out :i64) (text :i64) (count :i64)) :i64
        (if (< 128 count)
            (if (stream_append out text 128) -1
                (transcript_stream_append out (+ text 128) (- count 128)))
            (stream_append out text count)))' >> transcript-stream.lxs
    printf '%s\n' '(defn transcript_json_string ((out :i64) (text :i64) (size :i64)) :i64
        (if (stream_put out 34) -1 (stream_json_text_loop out text 0 size 0)))' >> transcript-stream.lxs
    sed -n '/^(defn transcript_owner_json/,/^(defn transcript_owner_destroy/{/^(defn transcript_owner_destroy/!p;}' \
        "$root/android-runtime/studio-console-transcript-owner.lxs" >> transcript-stream.lxs
    sed -n '/^(defn transcript_wire_consume/,$p' \
        "$root/android-runtime/studio-console-transcript-wire-lease.lxs" >> transcript-stream.lxs
    inputs+=(transcript-stream.lxs "$root/android-runtime/studio-console-transcript-render.lxs")
    inputs+=("$root/android-runtime/studio_render_scope.lxs" "$root/android-runtime/studio_query_input.lxs" "$root/android-runtime/studio-init-check.lxs")
fi
view=("$root/android-runtime/studio-json-text-view.lxs")
if [[ $profile == view ]]; then
    view+=("$root/tests/studio-json-text-view-fixture.lxs")
fi
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "${inputs[@]}")
)" "($(cat "${view[@]}")
)" "$profile" > generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
