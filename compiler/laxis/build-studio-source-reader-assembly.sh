#!/usr/bin/env bash
set -euo pipefail
profile=source
owned_launch_services=false
case ${1:-} in
    --voice-lexer) profile=voice; shift ;;
    --structure-spans) profile=structure; shift ;;
    --launch-source-owner) profile=launch-source-owner; shift ;;
    --launch-source-owner-owned-services) profile=launch-source-owner; owned_launch_services=true; shift ;;
    --scalar-owner-test) profile=scalar-owner-test; shift ;;
    --scalar-owner) profile=scalar-owner; shift ;;
    --active-probe) profile=active; shift ;;
    --timer-index-restart-probe) profile=timer-index-restart-probe; shift ;;
    --boxed-candidate-event-image-probe) profile=boxed-candidate-event-image-probe; shift ;;
    --boxed-candidate-event-callable-probe) profile=boxed-candidate-event-callable-probe; shift ;;
    --boxed-candidate-event-service-probe) profile=boxed-candidate-event-service-probe; shift ;;
    --boxed-candidate-event-flat-probe) profile=boxed-candidate-event-flat-probe; shift ;;
    --boxed-candidate-timer-aliases-probe) profile=boxed-candidate-timer-aliases-probe; shift ;;
    --boxed-candidate-joint-restart-runtime) profile=boxed-candidate-joint-restart-runtime; shift ;;
    --boxed-candidate-joint-restart-runtime-probe) profile=boxed-candidate-joint-restart-runtime-probe; shift ;;
    --boxed-candidate-joint-restart-callable-probe) profile=boxed-candidate-joint-restart-callable-probe; shift ;;
    --boxed-candidate-joint-restart-probe) profile=boxed-candidate-joint-restart-probe; shift ;;
    --boxed-candidate-joint-probe) profile=boxed-candidate-joint-probe; shift ;;
    --boxed-candidate-joint-callable-probe) profile=boxed-candidate-joint-callable-probe; shift ;;
    --boxed-candidate-timers-probe) profile=boxed-candidate-timers-probe; shift ;;
    --boxed-candidate-activation-probe) profile=boxed-candidate-activation-probe; shift ;;
    --boxed-candidate-producer-probe) profile=boxed-candidate-producer-probe; shift ;;
    --boxed-candidate-witness-probe) profile=boxed-candidate-witness-probe; shift ;;
    --boxed-candidate-call-probe) profile=boxed-candidate-call-probe; shift ;;
    --boxed-candidate-values-probe) profile=boxed-candidate-values-probe; shift ;;
    --boxed-candidate-result-probe) profile=boxed-candidate-result-probe; shift ;;
    --boxed-candidate-event-adapter-probe) profile=boxed-candidate-event-adapter-probe; shift ;;
    --boxed-candidate-event-owner-probe) profile=boxed-candidate-event-owner-probe; shift ;;
    --boxed-candidate-event-probe) profile=boxed-candidate-event-probe; shift ;;
    --boxed-candidate-list-display-probe) profile=boxed-candidate-list-display-probe; shift ;;
    --boxed-candidate-geometry-probe) profile=boxed-candidate-geometry-probe; shift ;;
    --boxed-candidate-arena-probe) profile=boxed-candidate-arena-probe; shift ;;
    --boxed-indexed-timer-route) profile=boxed-indexed-timer-route; shift ;;
    --boxed-indexed-timer-owner) profile=boxed-indexed-timer-owner; shift ;;
    --boxed-indexed-timer-owner-probe) profile=boxed-indexed-timer-owner-probe; shift ;;
    --timer-index-drain) profile=timer-index-drain; shift ;;
    --timer-index-drain-probe) profile=timer-index-drain-probe; shift ;;
    --timer-index-sidecar) profile=timer-index-sidecar; shift ;;
    --timer-index-sidecar-probe) profile=timer-index-sidecar-probe; shift ;;
    --timer-index-storage) profile=timer-index-storage; shift ;;
    --timer-index-storage-probe) profile=timer-index-storage-probe; shift ;;
    --elf-object) profile=elf-object; shift ;;
    --elf-local-link) profile=elf-local-link; shift ;;
    --elf-cross-link) profile=elf-cross-link; shift ;;
    --elf-archive) profile=elf-archive; shift ;;
    --elf-android-crt) profile=elf-android-crt; shift ;;
    --elf-android-crt-probe) profile=elf-android-crt-probe; shift ;;
    --elf-dso-gnu-hash) profile=elf-dso-gnu-hash; shift ;;
    --elf-dso-gnu-hash-probe) profile=elf-dso-gnu-hash-probe; shift ;;
    --elf-pie-tables) profile=elf-pie-tables; shift ;;
    --elf-pie-tables-probe) profile=elf-pie-tables-probe; shift ;;
    --elf-dynamic-import) profile=elf-dynamic-import; shift ;;
    --elf-dynamic-import-probe) profile=elf-dynamic-import-probe; shift ;;
    --elf-editor-role-probe) profile=elf-editor-role-probe; shift ;;
    --elf-archive-probe) profile=elf-archive-probe; shift ;;
    --elf-cross-link-probe) profile=elf-cross-link-probe; shift ;;
    --elf-local-link-probe) profile=elf-local-link-probe; shift ;;
    --elf-object-probe) profile=elf-object-probe; shift ;;
    --workspace-enumeration) profile=workspace-enumeration; shift ;;
    --heap-live-owner-test) profile=heap-live-test; shift ;;
    --heap-counted-collect-unit) profile=heap-counted-collect-unit; shift ;;
    --heap-compiled-safepoint-operand-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=operand; shift ;;
    --heap-compiled-safepoint-callee-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=callee; shift ;;
    --heap-compiled-safepoint-condition-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=condition; shift ;;
    --heap-compiled-safepoint-cleanup-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=cleanup; shift ;;
    --heap-compiled-safepoint-source-retained-boot-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=source-retained-boot; shift ;;
    --heap-compiled-safepoint-source-direct-collect-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=source-direct-collect; shift ;;
    --heap-compiled-safepoint-source-guarded-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=source-guarded; shift ;;
    --heap-compiled-safepoint-source-mutable-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=source-mutable; shift ;;
    --heap-compiled-safepoint-source-values-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=source-values; shift ;;
    --heap-compiled-safepoint-source-values-call-only-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=source-values-call-only; shift ;;
    --heap-compiled-safepoint-source-let-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=source-let; shift ;;
    --heap-compiled-safepoint-source-let-call-only-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=source-let-call-only; shift ;;
    --heap-compiled-safepoint-source-binary-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=source-binary; shift ;;
    --heap-compiled-safepoint-source-binary-indirect-only-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=source-binary-indirect-only; shift ;;
    --heap-compiled-safepoint-source-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=source; shift ;;
    --heap-compiled-safepoint-source-unrooted-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=source-unrooted; shift ;;
    --heap-compiled-safepoint-call-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=call; shift ;;
    --heap-compiled-safepoint-unwind-unit) profile=heap-compiled-safepoint-unit; safepoint_variant=unwind; shift ;;
    --heap-worker-layout-test) profile=heap-worker-layout-test; shift ;;
    --heap-console-scope-test) profile=heap-console-scope-test; shift ;;
    --heap-roots-test) profile=heap-test; shift ;;
    --heap-sparse-test) profile=heap-sparse-test; shift ;;
esac
if (( $# != 2 )); then echo "Usage: $0 [--voice-lexer | --structure-spans | --active-probe | --launch-source-owner | --launch-source-owner-owned-services | --scalar-owner | --scalar-owner-test | --workspace-enumeration | --heap-roots-test | --heap-live-owner-test | --heap-counted-collect-unit | --heap-compiled-safepoint-{operand,callee,condition,unwind,call,cleanup,source,source-unrooted,source-binary,source-binary-indirect-only,source-let,source-let-call-only,source-values,source-values-call-only,source-mutable,source-guarded,source-direct-collect,source-retained-boot}-unit | --heap-worker-layout-test | --heap-console-scope-test | --heap-sparse-test] LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
out=$(realpath -m -- "$2")
root=$(cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend studio-workspace-read-owner-emitter studio-workspace-write-owner-emitter; do
        cat -- "$root/integrated/managed/arm64-$unit.lxs"; printf '\n'
    done
    if [[ $profile == launch-source-owner ]]; then
        cat -- "$root/integrated/managed/arm64-studio-launch-source-emitter.lxs"; printf '\n'
        printf '%s\n' '(defn emit-launch-source-owner (source request boot owned) (list true (text+ (arm64-studio-launch-source-owner source) (arm64-studio-launch-request-owner request) (arm64-studio-launch-boot-owner boot (eq? owned "true")))))'
    fi
    cat <<'LXS'
(defn emit-guest-reader-descriptor (lane arity)
    (let ((descriptor (text+ "laxis_circular_descriptor_guest_read_" lane)))
        (text+ ".pushsection .data.rel.ro.local,\"aw\",%progbits\n.p2align 3\n"
            ".global " descriptor "\n.hidden " descriptor "\n" descriptor ":\n"
            "    .quad " arity ", 0, laxis_reader_native_guest_read_" lane "\n.popsection\n")))

(defn emit-voice-lexer (src)
    (list true (arm64-standalone-reader-unit (read src)
        '((voice_arena 1 "laxis_native_arena")
          (voice_text_size 2 "laxis_native_text_size")
          (voice_text_byte 3 "laxis_native_text_byte")
          (voice_utf8_next 4 "laxis_reader_native_utf8_next")
          (voice_text_slice 4 "laxis_native_text_copy_slice")
          (voice_box_word 2 "laxis_native_box_i64")
          (voice_box_bool 2 "laxis_native_startup_bool")
          (voice_pair 3 "laxis_native_startup_pair")
          (voice_reverse 4 "laxis_reader_native_reverse_tail")))))

(defn emit-structure-spans (src)
    (list true (arm64-standalone-reader-unit (read src)
        '((structure_arena 1 "laxis_native_arena")
          (structure_size 2 "laxis_native_text_size")
          (structure_byte 3 "laxis_native_text_byte")
          (structure_slice 4 "laxis_native_text_copy_slice")
          (structure_car 2 "laxis_arena_car")
          (structure_cdr 2 "laxis_arena_cdr")
          (structure_skip 3 "laxis_reader_ss_skip")
          (structure_form 4 "laxis_reader_ss_form")
          (structure_utf8_problem 4 "laxis_reader_ss_utf8_problem")
          (structure_dot 3 "laxis_reader_ss_dot")
          (structure_open 1 "laxis_reader_ss_open")
          (structure_prefix 1 "laxis_reader_ss_prefix")
          (structure_prefix_operand 4 "laxis_reader_ss_prefixed_operand")
          (structure_box 2 "laxis_native_box_i64")
          (structure_bool 2 "laxis_native_startup_bool")
          (structure_pair 3 "laxis_native_startup_pair")
          (structure_reverse 4 "laxis_reader_native_reverse_tail")
          (structure_prepend_span 4 "laxis_reader_ss_span_prepend")
          (native_value_kind 2 "laxis_arena_kind")
          (native_scalar_payload 2 "laxis_arena_scalar_payload")))))

(defn emit-native-decimal-reader (src)
    (list true (arm64-standalone-reader-unit (read src)
        '((native_text_byte 3 "laxis_native_text_byte")
          (ss_digits 3 "laxis_reader_ss_digits")
          (ss_sign 1 "laxis_reader_ss_sign")
          (decimal_buffer 1 "laxis_native_bigint_buffer")
          (decimal_store 3 "laxis_native_bigint_store")
          (decimal_load 2 "laxis_native_bigint_load")
          (decimal_release 2 "laxis_native_bigint_release")
          (decimal_box 2 "laxis_native_box_f64")))))

(defn emit-elf-object (src)
    (list true (arm64-standalone-reader-unit (read src) nil)))

(defn emit-boxed-candidate-arena-probe (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (probe_map 6 "mmap") (probe_unmap 2 "munmap")
          (probe_stock 4 "laxis_app_arena_init")
          (probe_i64 3 "laxis_arena_scalar")
          (probe_payload 2 "laxis_arena_scalar_payload")
          (probe_kind 2 "laxis_arena_kind")
          (probe_text 3 "laxis_arena_text")
          (probe_cons 3 "laxis_arena_cons")
          (probe_car 2 "laxis_arena_car")
          (probe_cdr 2 "laxis_arena_cdr")
          (probe_closure 3 "laxis_native_closure_slot_new")))
        ".text\n.global main\n.set main,laxis_reader_boxed_candidate_arena_probe\n")))

(defn emit-boxed-candidate-list-display-probe (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (bcd_malloc 1 "malloc") (bcd_free 1 "free")
          (bcd_fill 3 "memset") (bcd_copy 3 "memcpy")
          (bcdp_map 6 "mmap") (bcdp_unmap 2 "munmap")
          (bcdp_write 3 "write") (bcdp_exit 1 "_exit")))
        ".text\n.hidden laxis_reader_boxed_candidate_list_display\n.global main\n.set main,laxis_reader_boxed_candidate_list_display_probe\n")))

(defn emit-boxed-candidate-event-probe (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (bce_move 3 "memmove") (bce_map 6 "mmap") (bce_unmap 2 "munmap")
          (bcep_fill_bytes 3 "memset") (bcep_exit 1 "_exit")))
        ".text\n.hidden laxis_reader_bce_emit\n.global main\n.set main,laxis_reader_boxed_candidate_event_probe\n")))

(defn emit-boxed-candidate-event-owner-probe (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (bce_move 3 "memmove") (bce_map 6 "mmap") (bce_unmap 2 "munmap")
          (bcep_fill_bytes 3 "memset") (bcep_exit 1 "_exit")))
        ".text\n.hidden laxis_reader_boxed_candidate_event_owner_borrow\n.global main\n.set main,laxis_reader_boxed_candidate_event_owner_probe\n")))

(defn event-no-alias-leaves ()
    '((defn bcea_alias_op ((arena :i64) (value :i64)) :i64 -52)
      (defn bcea_alias_off ((env :i64) (id :i64)) :i64 -52)))

(defn emit-boxed-candidate-event-adapter-probe (src transfer)
    (list true (text+ (arm64-standalone-reader-unit (append (read src) (event-no-alias-leaves))
        '((native_buffer_capability 0 "")
          (bce_move 3 "memmove") (bce_map 6 "mmap") (bce_unmap 2 "munmap")
          (bceo_map 6 "mmap")
          (bcea_project 3 "laxis_reader_virtual_core_timer_project_status")
          (bcr_dst_ok 2 "laxis_reader_bcr_dst_ok") (bcr_disjoint 4 "laxis_reader_bcr_disjoint")
          (boxed_candidate_copy_condition 5 "laxis_reader_boxed_candidate_copy_condition")
          (bcr_intern 4 "laxis_reader_introspect_intern")
          (bceap_arena_init 4 "laxis_app_arena_init")
          (bcv_scalar 3 "laxis_arena_scalar") (bcea_cons 3 "laxis_arena_cons")
          (bceap_car 2 "laxis_arena_car") (bceap_cdr 2 "laxis_arena_cdr")
          (bceap_payload 2 "laxis_arena_scalar_payload")
          (bceap_symbol 3 "laxis_arena_symbol_allocate") (bceap_text 3 "laxis_arena_text")
          (bceap_condition 2 "laxis_native_condition_slot_new")
          (bceap_condition_fields 2 "laxis_native_condition_slot_fields")
          (bceap_closure 3 "laxis_native_closure_slot_new") (bceap_exit 1 "_exit")
          (bceap_cell_new 2 "laxis_native_cell_slot_new")
          (bceap_cell_read 2 "laxis_native_cell_slot_read")
          (bceap_cell_write 3 "laxis_native_cell_slot_store")
          (bcv_dispatch_one 3 "laxis_fixture_bceap_dispatch_one")
          (bceap_descriptor_addr 0 "laxis_fixture_bceap_descriptor_addr")
          (bceap_witness_addr 0 "laxis_fixture_bceap_witness_addr")
          (bceap_nullary_addr 0 "laxis_fixture_bceap_nullary_addr")
          (bceap_nullary_witness_addr 0 "laxis_fixture_bceap_nullary_witness_addr")))
        ".text\n.hidden laxis_reader_boxed_candidate_event_on\n.hidden laxis_reader_boxed_candidate_event_off\n.hidden laxis_reader_boxed_candidate_event_emit\n.hidden laxis_reader_boxed_candidate_event_finish_failure\n.global main\n.set main,laxis_reader_boxed_candidate_event_adapter_probe\n"
        "laxis_fixture_bceap_dispatch_one:\n    stp x29,x30,[sp,#-32]!\n    str x2,[sp,#16]\n    add x2,sp,#16\n    mov x3,#1\n"
        "    bl laxis_native_closure_dispatch\n    ldp x29,x30,[sp],#32\n    ret\n"
        "laxis_fixture_bceap_descriptor_addr:\n    adrp x0,.Lbceap_descriptor\n    add x0,x0,:lo12:.Lbceap_descriptor\n    ret\n"
        "laxis_fixture_bceap_witness_addr:\n    adrp x0,.Lbceap_witness\n    add x0,x0,:lo12:.Lbceap_witness\n    ret\n"
        "laxis_fixture_bceap_nullary_addr:\n    adrp x0,.Lbceap_nullary\n    add x0,x0,:lo12:.Lbceap_nullary\n    ret\n"
        "laxis_fixture_bceap_nullary_witness_addr:\n    adrp x0,.Lbceap_nullary_witness\n    add x0,x0,:lo12:.Lbceap_nullary_witness\n    ret\n"
        ".section .rodata\n.balign 8\n.Lbceap_descriptor:\n.quad 1,1,laxis_reader_bceap_callback_entry\n"
        ".Lbceap_witness:\n.quad .Lbceap_descriptor,1,1,laxis_reader_bceap_callback_entry\n"
        ".Lbceap_nullary:\n.quad 0,0,laxis_reader_bceap_callback_entry\n"
        ".Lbceap_nullary_witness:\n.quad .Lbceap_nullary,0,0,laxis_reader_bceap_callback_entry\n.text\n"
        (arm64-standalone-reader-unit (read transfer)
          '((native_buffer_capability 0 "")
            (bca_slots 0 "laxis_reader_bca_slots") (bcg_span 0 "laxis_reader_bcg_span")
            (bcg_arena_offset 0 "laxis_reader_bcg_arena_offset")
            (bcg_session_offset 0 "laxis_reader_bcg_session_offset")
            (bcg_borrow_session 2 "laxis_reader_bcg_borrow_session")
            (bcr_map 6 "mmap") (bcr_unmap 2 "munmap")
            (bcr_box 3 "laxis_arena_scalar") (bcr_cons 3 "laxis_arena_cons")
            (bcr_text 3 "laxis_arena_text") (bcr_intern 4 "laxis_reader_introspect_intern")
            (bcr_condition_new 2 "laxis_native_condition_slot_new"))))))

(defn emit-boxed-candidate-geometry-probe (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (gp_map 6 "mmap") (gp_unmap 2 "munmap")
          (gp_stock_header 2 "laxis_reader_worker_child_header")
          (gp_stock_arena 1 "laxis_reader_worker_child_arena")
          (gp_stock_session 1 "laxis_reader_worker_program_session")
          (gp_stock_slot 1 "laxis_reader_boxed_restart_owner_slot")))
        ".text\n.global main\n.set main,laxis_reader_boxed_candidate_geometry_probe\n")))

(defn emit-boxed-candidate-result-probe (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (bcr_map 6 "mmap") (bcr_unmap 2 "munmap")
          (bcr_box 3 "laxis_arena_scalar") (bcr_cons 3 "laxis_arena_cons")
          (bcr_text 3 "laxis_arena_text")
          (bcr_intern 4 "laxis_reader_introspect_intern")
          (bcr_condition_new 2 "laxis_native_condition_slot_new")
          (bcrp_fields 2 "laxis_native_condition_slot_fields")
          (bcrp_init 4 "laxis_app_arena_init")
          (bcrp_car 2 "laxis_arena_car") (bcrp_cdr 2 "laxis_arena_cdr")
          (bcrp_kind 2 "laxis_arena_kind") (bcrp_payload 2 "laxis_arena_scalar_payload")
          (bcrp_closure 3 "laxis_native_closure_slot_new")
          (gp_stock_header 2 "laxis_reader_worker_child_header")))
        ".text\n.global main\n.set main,laxis_reader_boxed_candidate_result_probe\n")))

(defn emit-boxed-candidate-values-probe (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (bvp_map 6 "mmap") (bvp_unmap 2 "munmap")
          (bcv_scalar 3 "laxis_arena_scalar")
          (bvp_cons 3 "laxis_arena_cons")
          (bvp_closure 3 "laxis_native_closure_slot_new")
          (bvp_cell 2 "laxis_reader_cr_cell_slot_new")
          (bvp_stock_header 2 "laxis_reader_worker_child_header")))
        ".text\n.global main\n.set main,laxis_reader_boxed_candidate_values_probe\n")))

(defn emit-boxed-candidate-call-probe (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (bvp_map 6 "mmap") (bvp_unmap 2 "munmap")
          (bcv_scalar 3 "laxis_arena_scalar")
          (bvp_cons 3 "laxis_arena_cons")
          (bvp_closure 3 "laxis_native_closure_slot_new")
          (bvp_cell 2 "laxis_reader_cr_cell_slot_new")
          (bvp_stock_header 2 "laxis_reader_worker_child_header")
          (bcp_cell_read 2 "laxis_reader_cr_cell_slot_read")
          (bcp_pair_value 2 "laxis_arena_scalar_payload")
          (bcv_dispatch_one 3 "laxis_fixture_bcv_dispatch_one")
          (bcp_descriptor_addr 0 "laxis_fixture_bcp_descriptor_addr")
          (bcp_witness_addr 0 "laxis_fixture_bcp_witness_addr")
          (bcp_binary_addr 0 "laxis_fixture_bcp_binary_addr")
          (bcp_binary_witness_addr 0 "laxis_fixture_bcp_binary_witness_addr")))
        ".text\n.global main\n.set main,laxis_reader_boxed_candidate_call_probe\n"
        "laxis_fixture_bcv_dispatch_one:\n    stp x29,x30,[sp,#-32]!\n    str x2,[sp,#16]\n    add x2,sp,#16\n    mov x3,#1\n"
        "    bl laxis_native_closure_dispatch\n    ldp x29,x30,[sp],#32\n    ret\n"
        "laxis_fixture_bcp_descriptor_addr:\n    adrp x0,.Lbcp_descriptor\n    add x0,x0,:lo12:.Lbcp_descriptor\n    ret\n"
        "laxis_fixture_bcp_witness_addr:\n    adrp x0,.Lbcp_witness\n    add x0,x0,:lo12:.Lbcp_witness\n    ret\n"
        ".section .rodata\n.balign 8\n.Lbcp_descriptor:\n.quad 1,1,laxis_reader_bcp_proof_entry\n"
        ".Lbcp_witness:\n.quad .Lbcp_descriptor,1,1,laxis_reader_bcp_proof_entry\n"
        ".Lbcp_binary:\n.quad 2,0,laxis_reader_bcp_proof_entry\n"
        ".Lbcp_binary_witness:\n.quad .Lbcp_binary,2,0,laxis_reader_bcp_proof_entry\n"
        ".text\nlaxis_fixture_bcp_binary_addr:\n    adrp x0,.Lbcp_binary\n    add x0,x0,:lo12:.Lbcp_binary\n    ret\n"
        "laxis_fixture_bcp_binary_witness_addr:\n    adrp x0,.Lbcp_binary_witness\n    add x0,x0,:lo12:.Lbcp_binary_witness\n    ret\n")))

(defn emit-boxed-candidate-witness-probe (src producer hook)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        (append '((native_buffer_capability 0 "")
          (bvp_map 6 "mmap") (bvp_unmap 2 "munmap")
          (bcv_scalar 3 "laxis_arena_scalar")
          (bvp_cons 3 "laxis_arena_cons")
          (bvp_closure 3 "laxis_native_closure_slot_new")
          (bvp_cell 2 "laxis_reader_cr_cell_slot_new")
          (bvp_stock_header 2 "laxis_reader_worker_child_header")
          (bwp_stage 7 "laxis_reader_boxed_full_stage")
          (bwp_protect 3 "mprotect")
          (bwp_catalogue 0 "laxis_fixture_bwp_catalogue")
          (bwp_canonical 0 "laxis_fixture_bwp_canonical")
          (bwp_candidate 0 "laxis_fixture_bwp_candidate")
          (bwp_record_words 0 "laxis_fixture_bwp_record_words"))
          (if (eq? producer "yes")
              '((bpp_metadata_open 0 "laxis_reader_boxed_run_metadata_open")
                (bpp_worker_span 0 "laxis_reader_worker_program_span")
                (bpp_listing_box 3 "laxis_native_startup_literal_text")
                (bpp_run 2 "laxis_reader_bcpr_run_listing")
                (bpp_listing 0 "laxis_fixture_bpp_listing")
                (bpp_listing_size 0 "laxis_fixture_bpp_listing_size")
                (bpp_check_activation 3 "laxis_fixture_bpp_check_activation"))
              nil)))
        (if (eq? producer "yes")
            (text+ ".text\n.global main\n.set main,laxis_reader_boxed_candidate_producer_probe\n.global laxis_boxed_candidate_activation_borrow\n.set laxis_boxed_candidate_activation_borrow,laxis_reader_bpp_activated\n"
                "laxis_fixture_bpp_check_activation:\n    b "
                (if (eq? hook "event") "laxis_reader_bceip_verify" "laxis_reader_bwp_check") "\n")
            ".text\n.global main\n.set main,laxis_reader_boxed_candidate_witness_probe\n"))))

(defn candidate-event-callable-thunks ()
    (text+
        ".text\n.hidden laxis_reader_bcfa_event_value\n.hidden laxis_reader_bcfa_call\n"
        ".global laxis_candidate_event_apply\n.hidden laxis_candidate_event_apply\n"
        "laxis_candidate_event_apply:\n stp x29,x30,[sp,#-16]!\n mov x29,sp\n sub sp,sp,#256\n mov x3,sp\n"
        " bl laxis_reader_bcfa_apply_into\n mov sp,x29\n ldp x29,x30,[sp],#16\n ret\n"
        "laxis_fixture_bcfa_descriptor:\n sub x0,x0,#6\n cmp x0,#2\n b.hi .Lbcfa_descriptor_bad\n"
        " adrp x9,.Lbcfa_descriptors\n add x9,x9,:lo12:.Lbcfa_descriptors\n mov x10,#24\n madd x0,x0,x10,x9\n ret\n"
        ".Lbcfa_descriptor_bad:\n mov x0,#0\n ret\n"
        ".pushsection .data.rel.ro.laxis_candidate_event_aliases,\"aw\",%progbits\n.balign 8\n.Lbcfa_descriptors:\n"
        " .quad 2,0,laxis_reader_bcfa_alias_on_entry\n .quad 1,0,laxis_reader_bcfa_alias_off_entry\n"
        " .quad 2,0,laxis_reader_bcfa_alias_emit_entry\n.popsection\n"))

(defn candidate-joint-values? (mode)
    (if (eq? mode "joint-values") true
        (if (eq? mode "joint-restart-values") true (eq? mode "joint-restart-runtime"))))
(defn candidate-restart? (mode)
    (if (eq? mode "joint-restart") true
        (if (eq? mode "joint-restart-values") true (eq? mode "joint-restart-runtime"))))
(defn candidate-joint? (mode)
    (if (eq? mode "joint") true (if (candidate-joint-values? mode) true (candidate-restart? mode))))
(defn candidate-event-values? (mode)
    (if (eq? mode "firstclass") true (candidate-joint-values? mode)))
(defn candidate-timer-values? (mode)
    (if (eq? mode "aliases") true (candidate-joint-values? mode)))
(defn joint-callable-references (form pairs)
    (if (null? pairs) form
        (let ((row (car pairs)))
            (joint-callable-references
                (private-candidate-replace-symbol form (car row) (at row 1))
                (cdr pairs)))))
(defn joint-callable-form (def mode)
    (if (candidate-joint-values? mode)
        (let ((name (at def 1)))
            (cond ((if (eq? name 'boxed_candidate_event_on) true (eq? name 'event_value_arity))
                   (private-candidate-replace-symbol def 'bce_arity 'bcjc_event_arity))
                  ((if (eq? name 'bcfa_dispatch_code) true
                       (if (eq? name 'bcfa_call) true (eq? name 'bcfa_apply_into)))
                   (joint-callable-references def
                       '((bcfa_scope bcjc_scope) (bcfa_kind bcjc_kind)
                             (bcfa_kind_arity bcjc_arity) (bcfa_kind_call bcjc_call)
                             (bcfa_registry bcjc_registry) (bcfa_guest_witness bcjc_guest_witness))))
                  ((eq? name 'event_invoke)
                   (private-candidate-replace-symbol def 'bce_callback 'bcjc_event_callback))
                  (else def))) def))

(defn emit-boxed-candidate-event-image-probe (event service)
    (list true (text+ (arm64-standalone-reader-unit
        (append (map (fn (def) (joint-callable-form def service)) (read event)) (if (candidate-event-values? service) nil (event-no-alias-leaves)))
        (append '((native_buffer_capability 0 "")
          (bca_slots 0 "laxis_reader_bca_slots") (bcg_span 0 "laxis_reader_bcg_span")
          (bcg_arena_offset 0 "laxis_reader_bcg_arena_offset")
          (bcg_base 3 "laxis_reader_bcg_base")
          (bcv_arena 3 "laxis_reader_bcv_arena") (bcv_slot 2 "laxis_reader_bcv_slot")
          (bcv_outside 4 "laxis_reader_bcv_outside")
          (bcv_guest_arity 8 "laxis_reader_bcv_guest_arity")
          (bcv_box_id 4 "laxis_reader_bcv_box_id")
          (bcw_get 2 "laxis_reader_bcw_get") (bcw_ready 4 "laxis_reader_bcw_ready")
          (bcw_acquire 6 "laxis_reader_bcw_acquire") (bcw_retire 4 "laxis_reader_bcw_retire")
          (bvp_r 0 "laxis_reader_bvp_r") (bvp_open 3 "laxis_reader_bvp_open")
          (bwp_ctl 0 "laxis_reader_bwp_ctl") (bwp_attach 5 "laxis_reader_bwp_attach")
          (bce_move 3 "memmove") (bce_map 6 "mmap") (bce_unmap 2 "munmap")
          (bceo_map 6 "mmap")
          (bcea_project 3 "laxis_reader_virtual_core_timer_project_status")
          (bcv_scalar 3 "laxis_arena_scalar") (bcea_cons 3 "laxis_arena_cons")
          (bceip_car 2 "laxis_arena_car") (bceip_cdr 2 "laxis_arena_cdr")
          (bceip_payload 2 "laxis_arena_scalar_payload")
          (bceip_symbol 3 "laxis_arena_symbol_allocate")
          (bceip_closure 3 "laxis_native_closure_slot_new")
          (bceip_cell 2 "laxis_native_cell_slot_new")
          (bceip_cell_write 3 "laxis_native_cell_slot_store")
          (bcv_dispatch_one 3 "laxis_fixture_bceip_dispatch_one"))
          (if (candidate-joint? service)
              (list (list 'bceo_unmap 2 (if (eq? service "joint-restart-runtime") "munmap"
                                               "laxis_reader_bcjp_unmap_event"))
                    '(bcv_invoke_one 6 "laxis_reader_bcv_invoke_one"))
              '((bceo_unmap 2 "munmap")))
          (if (eq? service "no") nil
              '((bcaa_view 1 "laxis_reader_bcaa_view") (bcaa_get 2 "laxis_reader_bcaa_get")
                (bcg_session_offset 0 "laxis_reader_bcg_session_offset")
                (bcg_zero 3 "laxis_reader_bcg_zero") (bcg_borrow_session 2 "laxis_reader_bcg_borrow_session")))
          (if (candidate-joint-values? service)
              '((bct_queue 1 "laxis_reader_bct_queue") (bct_locator 1 "laxis_reader_bct_locator")
                (bct_witness 2 "laxis_reader_bct_witness")
                (bct_alias_op 2 "laxis_reader_bct_alias_op") (bcta_arity 1 "laxis_reader_bcta_arity")
                (bct_alias_call 4 "laxis_reader_bct_alias_call") (bcv_local_value 2 "laxis_reader_bcv_local_value")
                (bct_cancel 2 "laxis_reader_bct_cancel") (bct_advance 2 "laxis_reader_bct_advance")
                (bct_run 2 "laxis_reader_bct_run")
                (bcta_registered_arity 2 "laxis_reader_bcta_registered_arity")
                (bcta_rooted_apply 5 "laxis_reader_bcta_rooted_apply")) nil)
          (if (candidate-event-values? service)
              '((bcfa_descriptor 1 "laxis_fixture_bcfa_descriptor")
                (bcfa_new 3 "laxis_native_closure_new")
                (bcfa_dispatch 4 "laxis_native_closure_dispatch"))
              nil)))
        ".text\n.hidden laxis_reader_boxed_candidate_event_attach_image\n.hidden laxis_reader_boxed_candidate_event_on\n.hidden laxis_reader_boxed_candidate_event_off\n.hidden laxis_reader_boxed_candidate_event_emit\n"
        "laxis_fixture_bceip_dispatch_one:\n    stp x29,x30,[sp,#-32]!\n    str x2,[sp,#16]\n    add x2,sp,#16\n    mov x3,#1\n"
        "    bl laxis_native_closure_dispatch\n    ldp x29,x30,[sp],#32\n    ret\n"
        (if (candidate-event-values? service) (candidate-event-callable-thunks) ""))))
(defn event-activation-profile-reference (form)
    (if (cons? form)
        (cons (event-activation-profile-reference (car form))
              (event-activation-profile-reference (cdr form)))
        (if (eq? form 'bcaa_allowed_import) 'bceep_allowed form)))
(defn event-result-profile-reference (form)
    (if (cons? form)
        (cons (event-result-profile-reference (car form))
              (event-result-profile-reference (cdr form)))
        (if (eq? form 'boxed_candidate_copy_result) 'bcaa_copy_authenticated_event_result form)))

(defn event-activation-profile-row (form)
    (let ((name (at form 1)))
        (if (eq? name 'bcaa_allowed_rows)
            (event-activation-profile-reference form)
            (if (eq? name 'bcaa_execute) (event-result-profile-reference form) form))))

(defn event-activation-result-leaf ()
    '((defn bcaa_copy_authenticated_event_result ((ctl :i64) (generation :i64) (dst :i64)
                                                  (words :i64) (value :i64)) :i64
        ; bcee_locate checks the still-running child, exact receipt,
        ; coordinator identity and generation before exposing the locator.
        (let ((loc (bcee_locate (bcaa_get ctl 1))))
            (if (< 0 loc)
                (if (if (= (word_buffer_get loc 2 5) ctl)
                        (= (word_buffer_get loc 3 5) generation) 0)
                    (boxed_candidate_copy_selected_event_result ctl generation dst words value) -52)
                -52)))))

(defn emit-boxed-candidate-activation-probe (src special)
    (list true (text+ (arm64-standalone-reader-unit
        (cond ((eq? special "plain") (read src))
              ((eq? special "event-flat")
                (append (map event-activation-profile-row (read src)) (event-activation-result-leaf)))
              (else (map (fn (form) (if (eq? (at form 1) 'bcaa_execute) form
                                      (event-activation-profile-row form))) (read src))))
        (append '((native_buffer_capability 0 "")
          (bcv_scalar 3 "laxis_arena_scalar")
          (bcr_map 6 "mmap") (bcr_unmap 2 "munmap")
          (bcr_text 3 "laxis_arena_text") (bcr_cons 3 "laxis_arena_cons")
          (bcr_box 3 "laxis_arena_scalar") (bcr_intern 4 "laxis_reader_introspect_intern")
          (bcr_condition_new 2 "laxis_native_condition_slot_new")
          (bcaa_map 6 "mmap")
          (bap_real_unmap 2 "munmap")
          (bcaa_stock_header 2 "laxis_reader_worker_child_header")
          (bcaa_protect 3 "mprotect") (bcaa_cache 2 "__clear_cache")
          (bcaa_stage 7 "laxis_reader_boxed_full_stage")
          (bcaa_page_mode 0 "laxis_reader_bcaa_stock_page_mode")
          (bcaa_platform_span 2 "laxis_reader_bcaa_stock_platform_span")
          (bcaa_parent_arena 1 "laxis_reader_circular_session_arena")
          (bcaa_parent_words 1 "laxis_reader_circular_session_words")
          (bap_metadata_open 0 "laxis_reader_boxed_run_metadata_open")
          (bap_worker_span 0 "laxis_reader_worker_program_span")
          (bap_listing_box 3 "laxis_native_startup_literal_text")
          (bap_run 2 "laxis_reader_bcpr_run_listing")
          (bap_kind 2 "laxis_arena_kind") (bap_word 2 "laxis_arena_scalar_payload")
          (bap_expected 0 "laxis_fixture_bap_expected")
          (bap_listing 0 "laxis_fixture_bpp_listing")
          (bap_listing_size 0 "laxis_fixture_bpp_listing_size"))
          (if (not (eq? special "plain"))
             '((bcaa_unmap 2 "munmap") (bcaa_entry 4 "laxis_reader_bceep_entry")
               (bceep_stock_entry 4 "laxis_reader_boxed_run_entry_with_ro") (bcee_at 1 "laxis_reader_bcee_at")
               (bcee_locate 1 "laxis_reader_bcee_locate")
               (bcee_open 4 "laxis_reader_bcee_open") (bcee_close 4 "laxis_reader_bcee_close")
               (bceep_car 2 "laxis_arena_car") (bceep_cdr 2 "laxis_arena_cdr") (bceep_write 3 "write")
               (event_field 2 "laxis_reader_event_field")
               (bceep_condition_fields 2 "laxis_native_condition_slot_fields")
               (bceep_capacity_message 0 "laxis_fixture_bceep_capacity_message")
               (boxed_candidate_event_owner_borrow 3 "laxis_reader_boxed_candidate_event_owner_borrow"))
             '((bcaa_unmap 2 "laxis_reader_bap_unmap") (bcaa_entry 4 "laxis_reader_boxed_run_entry_with_ro")))))
        (if (not (eq? special "plain"))
          ".text\n.global main\n.set main,laxis_reader_boxed_candidate_event_service_probe\n.global laxis_boxed_candidate_activation_borrow\n.set laxis_boxed_candidate_activation_borrow,laxis_reader_bceep_activated\nlaxis_fixture_bceep_capacity_message:\n adrp x0,.Lbceep_capacity_message\n add x0,x0,:lo12:.Lbceep_capacity_message\n ret\n.pushsection .rodata\n.Lbceep_capacity_message:\n .ascii \"event subscription limit exceeded\"\n.popsection\n"
          ".text\n.global main\n.set main,laxis_reader_boxed_candidate_activation_probe\n.global laxis_boxed_candidate_activation_borrow\n.set laxis_boxed_candidate_activation_borrow,laxis_reader_bap_activated\n"))))

(defn emit-boxed-candidate-timer-aliases (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (bcg_arena_offset 0 "laxis_reader_bcg_arena_offset")
          (bcv_slot 2 "laxis_reader_bcv_slot")
          (bct_queue 1 "laxis_reader_bct_queue")
          (bct_locator 1 "laxis_reader_bct_locator")
          (bct_after 3 "laxis_reader_bct_after") (bct_every 3 "laxis_reader_bct_every")
          (bct_cancel 2 "laxis_reader_bct_cancel") (bct_clock 1 "laxis_reader_bct_clock")
          (bct_advance 2 "laxis_reader_bct_advance") (bct_run 2 "laxis_reader_bct_run")
          (bct_arity 2 "laxis_reader_bct_arity") (bct_apply 5 "laxis_reader_bct_apply")
          (bcta_closure 3 "laxis_native_closure_slot_new")
          (bcta_descriptor 1 ".Lbcta_lookup")))
        ".text\n.p2align 2\n.Lbcta_lookup:\n    cmp x0,#5\n    b.hi .Lbcta_deny\n    adrp x9,.Lbcta_descriptors\n"
        "    add x9,x9,:lo12:.Lbcta_descriptors\n    mov x10,#24\n    madd x0,x0,x10,x9\n    ret\n"
        ".Lbcta_deny:\n    mov x0,#-52\n    ret\n"
        ".pushsection .data.rel.ro.laxis_candidate_timer_aliases,\"aw\",%progbits\n.balign 8\n.Lbcta_descriptors:\n"
        ".quad 2,0,.Lbcta_deny,2,0,.Lbcta_deny,1,0,.Lbcta_deny,0,0,.Lbcta_deny,1,0,.Lbcta_deny,1,0,.Lbcta_deny\n.popsection\n")))

(defn private-candidate-replace-symbol (form old new)
    (if (cons? form)
        (cons (private-candidate-replace-symbol (car form) old new)
              (private-candidate-replace-symbol (cdr form) old new))
        (if (eq? form old) new form)))

(defn expanded-service-activate-form (def mode)
    (if (eq? (at def 1) 'bcaa_allowed_import)
        (let ((old (at def 4)))
            (list (at def 0) (at def 1) (at def 2) (at def 3)
                (list 'if (if (candidate-joint? mode) (if (candidate-joint-values? mode)
                                     (if (candidate-restart? mode)
                                         '(if (= id 6) 1 (if (if (< 9 id) (< id 24) 0) 1 (if (< 25 id) (< id 30) 0)))
                                         '(if (= id 6) 1 (if (if (< 14 id) (< id 24) 0) 1 (if (< 25 id) (< id 30) 0))))
                                     (if (candidate-restart? mode)
                                         '(if (= id 6) 1 (if (< 9 id) (< id 24) 0))
                                         '(if (= id 6) 1 (if (< 14 id) (< id 24) 0))))
                                 (if (eq? mode "aliases")
                                     '(if (= id 26) 1 (if (if (< 14 id) (< id 20) 0) 1 (= id 23)))
                                     '(if (if (< 14 id) (< id 20) 0) 1 (= id 23)))) 1 old)))
        (if (candidate-restart? mode)
            (cond ((eq? (at def 1) 'bcjp_activated)
                    (private-candidate-replace-symbol def 'bcjj_services_open 'bcrrp_services_open))
                  ((eq? (at def 1) 'bcaa_execute)
                    (let ((projected (private-candidate-replace-symbol def 'boxed_candidate_copy_condition 'bcjr_parent_condition)))
                        (if (eq? mode "joint-restart-runtime") projected
                            (private-candidate-replace-symbol projected 'bcaa_entry 'bcrrp_entry))))
                  ((eq? (at def 1) 'boxed_candidate_joint_probe)
                    (private-candidate-replace-symbol
                        (private-candidate-replace-symbol def 'bctp_condition_ok 'bcrrp_condition_ok)
                        'bap_expected 'bcrrp_expected))
                  ((eq? (at def 1) 'bcjj_close)
                    ; Check/clear the restart locator before the canonical service teardown.
                    (list (at def 0) (at def 1) (at def 2) (at def 3)
                        (list 'let '((restart_status (bcjr_close_restart ctl generation)))
                            (list 'if '(= restart_status 0) (at def 4) 'restart_status))))
                  (else def))
            def)))

(defn emit-boxed-candidate-restart-scope (src service)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        (append '((native_buffer_capability 0 "")
          (bca_slots 0 "laxis_reader_bca_slots")
          (bcaa_get 2 "laxis_reader_bcaa_get") (bcaa_view 1 "laxis_reader_bcaa_view")
          (bcg_zero 3 "laxis_reader_bcg_zero") (bcg_arena_offset 0 "laxis_reader_bcg_arena_offset")
          (bcg_session_offset 0 "laxis_reader_bcg_session_offset")
          (bcv_slot 2 "laxis_reader_bcv_slot") (bcv_arena 3 "laxis_reader_bcv_arena")
          (bcw_ready 4 "laxis_reader_bcw_ready")
          )
          (map (fn (row)
                    (list (at row 0) (at row 1)
                        (text+ (if (eq? service "joint-restart-runtime")
                                   "laxis_boxed_candidate_restart_impl_" "laxis_boxed_restart_impl_") (at row 2))))
                '((bcrs_impl_make 3 "make") (bcrs_impl_names 3 "names")
                  (bcrs_impl_find 3 "find") (bcrs_impl_invoke 3 "invoke")
                  (bcrs_impl_run 3 "run")))))
        ".text\n.hidden laxis_reader_bcrs_owner\n.hidden laxis_reader_bcrs_invoke\n.hidden laxis_reader_bcrs_run\n.hidden laxis_reader_bcrs_find\n.hidden laxis_reader_bcrs_names\n"
        ".global laxis_fixture_bcrrp_condition_text\n.hidden laxis_fixture_bcrrp_condition_text\n"
        "laxis_fixture_bcrrp_condition_text:\n adrp x1,.Lbcrrp_strings\n add x1,x1,:lo12:.Lbcrrp_strings\n add x0,x1,x0,lsl #5\n ret\n"
        ".pushsection .rodata\n.balign 32\n.Lbcrrp_strings:\n.ascii \":runtime-error\"\n.balign 32\n"
        ".ascii \"incorrect restart argument count\"\n.popsection\n")))

(defn emit-run-driver (source)
    (list true (text+ (arm64-standalone-reader-unit (read source)
       '((native_buffer_capability 0 "")
         (driver_parent 0 "laxis_reader_boxed_run_metadata_open")
         (driver_arena 1 "laxis_reader_circular_session_arena")
         (driver_bytes 0 "laxis_fixture_bpp_listing")
         (driver_size 0 "laxis_fixture_bpp_listing_size")
         (driver_expected 0 "laxis_fixture_bap_expected")
         (driver_listing 3 "laxis_native_startup_literal_text")
         (driver_studio 4 "laxis_reader_bcjo_studio_listing")
         (driver_cleanup 2 "laxis_reader_bcjo_cleanup")
         (driver_kind 2 "laxis_arena_kind") (driver_payload 2 "laxis_arena_scalar_payload")
         (driver_car 2 "laxis_arena_car") (driver_cdr 2 "laxis_arena_cdr")
         (driver_fields 2 "laxis_native_condition_slot_fields")))
       "\n.text\n.global main\n.set main,laxis_reader_driver_main\n")))

(defn emit-boxed-candidate-timers-probe (src timer mode fixture)
    (list true (text+ (arm64-standalone-reader-unit
        (append (map (fn (def)
                    (if (if (eq? mode "aliases") (eq? (at def 1) 'bctp_activated) false)
                        (private-candidate-replace-symbol def 'bctp_observe 'bctap_observe)
                        (expanded-service-activate-form def mode))) (read src))
            (if (if (candidate-joint? mode) (not (eq? mode "joint-restart-runtime")) false)
                (filter (fn (def)
                    (let ((name (at def 1)))
                        (if (eq? name 'bctp_bytes_equal) true
                            (if (eq? name 'bctp_named_bytes) true (eq? name 'bctp_condition_ok))))) (read fixture)) nil))
        (append '((native_buffer_capability 0 "")
          (bcv_scalar 3 "laxis_arena_scalar")
          (bcr_map 6 "mmap") (bcr_unmap 2 "munmap")
          (bcr_text 3 "laxis_arena_text") (bcr_cons 3 "laxis_arena_cons")
          (bcr_box 3 "laxis_arena_scalar") (bcr_intern 4 "laxis_reader_introspect_intern")
          (bcr_condition_new 2 "laxis_native_condition_slot_new")
          (bcaa_map 6 "mmap") (bcaa_unmap 2 "munmap") (bap_real_unmap 2 "munmap")
          (bcaa_stock_header 2 "laxis_reader_worker_child_header")
          (bcaa_protect 3 "mprotect") (bcaa_cache 2 "__clear_cache")
          (bcaa_page_mode 0 "laxis_reader_bcaa_stock_page_mode")
          (bcaa_platform_span 2 "laxis_reader_bcaa_stock_platform_span")
          (bcaa_entry 4 "laxis_reader_boxed_run_entry_with_ro")
          (bcaa_parent_arena 1 "laxis_reader_circular_session_arena")
          (bcaa_parent_words 1 "laxis_reader_circular_session_words")
          (bap_metadata_open 0 "laxis_reader_boxed_run_metadata_open")
          (bap_worker_span 0 "laxis_reader_worker_program_span")
          (bap_listing_box 3 "laxis_native_startup_literal_text")
          (bap_run 2 "laxis_reader_bcpr_run_listing")
          (bap_kind 2 "laxis_arena_kind") (bap_word 2 "laxis_arena_scalar_payload")
          (bap_expected 0 "laxis_fixture_bap_expected")
          (bap_listing 0 "laxis_fixture_bpp_listing")
          (bap_listing_size 0 "laxis_fixture_bpp_listing_size")
          (bctp_car 2 "laxis_arena_car") (bctp_cdr 2 "laxis_arena_cdr")
          (bctp_condition_fields 2 "laxis_native_condition_slot_fields")
          (bctp_byte_at 2 "laxis_fixture_bctp_byte_at")
          (bctp_expected_string 1 "laxis_fixture_bctp_expected_string")
          (bct_open 3 "laxis_reader_bct_open") (bct_close 3 "laxis_reader_bct_close")
          (bct_queue 1 "laxis_reader_bct_queue") (ti_header 2 "laxis_reader_ti_header")
          (ti_heap 2 "laxis_reader_ti_heap") (ti_row 3 "laxis_reader_ti_row")
          (bct_after 3 "laxis_reader_bct_after") (bct_advance 2 "laxis_reader_bct_advance")
          (bct_word_slot 2 "laxis_reader_bct_word_slot") (bct_box 2 "laxis_reader_bct_box")
          (bct_witness 2 "laxis_reader_bct_witness")
          (bctp_clone 3 "laxis_native_closure_slot_new")
          (bcv_dispatch_one 3 "laxis_fixture_bct_dispatch_one"))
          (if (candidate-joint? mode)
              '((bcee_open 4 "laxis_reader_bcee_open") (bcee_close 4 "laxis_reader_bcee_close")
                (bcee_at 1 "laxis_reader_bcee_at") (bct_locator 1 "laxis_reader_bct_locator")
                (bcpr_claim_backing 3 "laxis_reader_bcpr_claim_backing")
                (bcpr_release_backing 1 "laxis_reader_bcpr_release_backing"))
              (if (eq? mode "aliases")
                  '((bct_value 2 "laxis_reader_bct_value") (bcta_arity 1 "laxis_reader_bcta_arity")
                    (bct_alias_op 2 "laxis_reader_bct_alias_op") (bct_alias_id 2 "laxis_reader_bct_alias_id")) nil))
          (if (candidate-restart? mode)
              '((bcrs_open 3 "laxis_reader_bcrs_open") (bcrs_close 3 "laxis_reader_bcrs_close") (bcrs_at 1 "laxis_reader_bcrs_at")
                (bcrrp_native_entry 4 "laxis_reader_boxed_run_entry_with_ro")
                (bcrs_owner 3 "laxis_reader_bcrs_owner") (bcrs_names 3 "laxis_reader_bcrs_names")
                (bcrs_field 3 "laxis_reader_bcrs_field")
                (bcee_locate 1 "laxis_reader_bcee_locate") (event_field 2 "laxis_reader_event_field")
                (boxed_candidate_event_owner_borrow 3 "laxis_reader_boxed_candidate_event_owner_borrow")
                (bcrrp_condition_text 1 "laxis_fixture_bcrrp_condition_text")) nil)
          (if (eq? mode "joint-restart-runtime")
              '((bcaa_stage 7 "laxis_reader_boxed_candidate_stage_boxed_full_stage")
                (bcpr_run_listing_with_owner 4 "laxis_reader_bcpr_run_listing_with_owner")
                (boxed_producer_reply 3 "laxis_reader_boxed_producer_reply")
                (boxed_producer_box_i64 2 "laxis_native_box_literal_i64"))
              '((bcaa_stage 7 "laxis_reader_boxed_full_stage")))))
        (arm64-standalone-reader-unit
          (if (candidate-timer-values? mode)
              (map (fn (def) (if (eq? (at def 1) 'bct_schedule)
                    (private-candidate-replace-symbol def 'bct_arity
                       (if (candidate-joint-values? mode) 'bcjc_timer_arity 'bcta_registered_arity)) def)) (read timer))
              (read timer))
          (append '((native_buffer_capability 0 "")
            (bcg_session_offset 0 "laxis_reader_bcg_session_offset")
            (bcg_arena_offset 0 "laxis_reader_bcg_arena_offset")
            (bcg_span 0 "laxis_reader_bcg_span") (bcg_zero 3 "laxis_reader_bcg_zero")
            (bcv_outside 4 "laxis_reader_bcv_outside")
            (bcw_ready 4 "laxis_reader_bcw_ready") (bcw_acquire 6 "laxis_reader_bcw_acquire")
            (bcv_arena 3 "laxis_reader_bcv_arena") (bcv_slot 2 "laxis_reader_bcv_slot")
            (bcv_invoke_one 6 "laxis_reader_bcv_invoke_one")
            (bcv_scalar 3 "laxis_arena_scalar")
            (bct_map 6 "mmap")
            (bct_bool 2 "laxis_native_startup_bool")
            (bct_project 3 "laxis_reader_virtual_core_timer_project_status")
            (timer_sidecar_queue 3 "laxis_reader_bct_drain_queue")
            (tsi_guest_box 2 "laxis_reader_bct_box")
            (owned_wall_capture 1 "laxis_reader_owned_wall_capture")
            (owned_wall_wait 2 "laxis_reader_owned_wall_wait"))
            (if (if (candidate-joint? mode) (not (eq? mode "joint-restart-runtime")) false)
                '((bct_unmap 2 "laxis_reader_bcjp_unmap_timer"))
                '((bct_unmap 2 "munmap")))
            (cond ((candidate-joint-values? mode)
                   '((bcjc_timer_arity 2 "laxis_reader_bcjc_timer_arity")
                     (tsi_guest_arity 2 "laxis_reader_bcjc_timer_arity")
                     (tsi_guest_apply 5 "laxis_reader_bcjc_timer_apply")))
                  ((eq? mode "aliases")
                   '((bcta_registered_arity 2 "laxis_reader_bcta_registered_arity")
                     (tsi_guest_arity 2 "laxis_reader_bcta_registered_arity")
                     (tsi_guest_apply 5 "laxis_reader_bcta_rooted_apply")))
                  (else '((tsi_guest_arity 2 "laxis_reader_bct_arity")
                          (tsi_guest_apply 5 "laxis_reader_bct_apply"))))))
        (cond ((eq? mode "joint-restart-runtime")
          ".text\n.global laxis_boxed_candidate_activation_borrow\n.hidden laxis_boxed_candidate_activation_borrow\n.set laxis_boxed_candidate_activation_borrow,laxis_reader_bcjo_activated\n.hidden laxis_reader_bcjo_studio_listing\n.hidden laxis_reader_bcjo_cleanup\n")
          ((candidate-joint? mode)
          ".text\n.global main\n.set main,laxis_reader_boxed_candidate_joint_probe\n.global laxis_boxed_candidate_activation_borrow\n.set laxis_boxed_candidate_activation_borrow,laxis_reader_bcjp_activated\n")
          (else
          ".text\n.global main\n.set main,laxis_reader_boxed_candidate_timers_probe\n.global laxis_boxed_candidate_activation_borrow\n.set laxis_boxed_candidate_activation_borrow,laxis_reader_bctp_activated\n"))
        "laxis_fixture_bct_dispatch_one:\n    stp x29,x30,[sp,#-32]!\n    str x2,[sp,#16]\n    add x2,sp,#16\n    mov x3,#1\n"
        "    bl laxis_native_closure_dispatch\n    ldp x29,x30,[sp],#32\n    ret\n"
        "laxis_fixture_bctp_byte_at:\n    ldrb w0,[x0,x1]\n    ret\n"
        "laxis_fixture_bctp_expected_string:\n    adrp x1,.Lbctp_strings\n    add x1,x1,:lo12:.Lbctp_strings\n    add x0,x1,x0,lsl #5\n    ret\n"
        ".section .rodata\n.balign 32\n.Lbctp_strings:\n.ascii \":error\"\n.balign 32\n.ascii \"nested clock advancement\"\n.balign 32\n.ascii \"incorrect argument count\"\n.balign 32\n.ascii \"timer limit exceeded\"\n.text\n")))

(defn indexed-timer-wrap (original alternate)
    (text+ ".global __wrap_" original "\n.set __wrap_" original ",laxis_reader_" alternate "\n"))

(defn emit-boxed-indexed-route (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (tsi_platform_map 6 "mmap") (tsi_platform_unmap 2 "munmap")
          (bit_map 6 "mmap") (bit_unmap 2 "munmap")
          (bit_stock_span 0 "laxis_reader_worker_program_span")
          (bit_stock_session 1 "laxis_reader_worker_program_session")
          (bit_stock_arena 1 "laxis_reader_worker_child_arena")
          (bit_stock_header 2 "laxis_reader_worker_child_header")
          (bit_stock_arena_init 4 "laxis_app_arena_init")
          (bit_stock_timer_bind 4 "laxis_reader_owned_timer_bind")
          (bit_stock_timer_words 1 "laxis_reader_owned_timer_words")
          (bit_stock_restart_open 1 "laxis_reader_boxed_restart_open")
          (owned_wall_capture 1 "laxis_reader_owned_wall_capture") (owned_wall_wait 2 "laxis_reader_owned_wall_wait")
          (tsi_guest_arity 2 "laxis_native_callable_arity") (tsi_guest_box 2 "laxis_native_box_i64")
          (tsi_guest_apply 5 "laxis_reader_native_apply")
          (bir_kind 2 "laxis_arena_kind") (bir_payload 2 "laxis_arena_scalar_payload")
          (bir_box_bool 2 "laxis_native_startup_bool")
          (bir_condition 3 "laxis_reader_virtual_core_timer_project_status")
          (bir_stock_after 3 "__real_laxis_reader_owned_timer_after")
          (bir_stock_every 3 "__real_laxis_reader_owned_timer_every")
          (bir_stock_cancel 2 "__real_laxis_reader_owned_timer_cancel")
          (bir_stock_clock 1 "__real_laxis_reader_owned_timer_clock")
          (bir_stock_advance 2 "__real_laxis_reader_owned_timer_advance")
          (bir_stock_run 2 "__real_laxis_reader_owned_timer_run")
          (bir_stock_value 2 "__real_laxis_reader_disposable_timer_value")
          (bir_entry 4 "laxis_reader_boxed_run_entry_with_ro")
          (bir_copy 3 "laxis_reader_boxed_restart_copy_result")))
        ".text\n.p2align 2\n.global laxis_boxed_indexed_child\n.hidden laxis_boxed_indexed_child\nlaxis_boxed_indexed_child:\n"
        "    sub sp,sp,#48\n    str x30,[sp,#40]\n    stp xzr,xzr,[sp]\n    stp xzr,xzr,[sp,#16]\n"
        "    mov x5,sp\n    bl laxis_reader_bir_run_child\n    ldr x30,[sp,#40]\n    add sp,sp,#48\n    ret\n"
        (indexed-timer-wrap "laxis_reader_owned_timer_after" "bir_after")
        (indexed-timer-wrap "laxis_reader_owned_timer_every" "bir_every")
        (indexed-timer-wrap "laxis_reader_owned_timer_cancel" "bir_cancel")
        (indexed-timer-wrap "laxis_reader_owned_timer_clock" "bir_clock")
        (indexed-timer-wrap "laxis_reader_owned_timer_advance" "bir_advance")
        (indexed-timer-wrap "laxis_reader_owned_timer_run" "bir_run")
        (indexed-timer-wrap "laxis_reader_disposable_timer_value" "bir_value"))))

(defn emit-boxed-indexed-timer-owner (src probe)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        (append '((native_buffer_capability 0 "")
                  (tsi_platform_map 6 "mmap") (tsi_platform_unmap 2 "munmap")
                  (bit_stock_span 0 "laxis_reader_worker_program_span")
                  (bit_stock_session 1 "laxis_reader_worker_program_session")
                  (bit_stock_arena 1 "laxis_reader_worker_child_arena")
                  (bit_stock_header 2 "laxis_reader_worker_child_header")
                  (bit_stock_arena_init 4 "laxis_app_arena_init")
                  (bit_stock_timer_bind 4 "laxis_reader_owned_timer_bind")
                  (bit_stock_timer_words 1 "laxis_reader_owned_timer_words")
                  (bit_stock_restart_open 1 "laxis_reader_boxed_restart_open"))
            (if (eq? probe "yes")
                '((bit_map 6 "laxis_reader_bip_map") (bit_unmap 2 "laxis_reader_bip_unmap")
                  (bip_real_map 6 "mmap") (bip_real_unmap 2 "munmap"))
                '((bit_map 6 "mmap") (bit_unmap 2 "munmap")))))
        (if (eq? probe "yes")
            ".text\n.global main\n.set main,laxis_reader_boxed_indexed_timer_owner_probe_main\n" ""))))

(defn emit-timer-index-drain (src probe)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        (append '((native_buffer_capability 0 "")
                  (tsi_platform_map 6 "mmap") (tsi_platform_unmap 2 "munmap"))
            (if (eq? probe "restart")
                '((owned_wall_capture 1 "laxis_reader_owned_wall_capture") (owned_wall_wait 2 "laxis_reader_owned_wall_wait")
                  (tsi_guest_arity 2 "laxis_native_callable_arity") (tsi_guest_box 2 "laxis_native_box_i64")
                  (tsi_guest_apply 5 "laxis_reader_trp_apply")
                  (trp_real_apply 5 "laxis_reader_native_apply")
                  (trp_real_arity 2 "laxis_native_callable_arity")
                  (trp_real_retire 3 "__real_laxis_reader_boxed_restart_retire_result")
                  (trp_restart_field 3 "laxis_reader_restart_transport_field")
                  (trp_kind 2 "laxis_arena_kind") (trp_payload 2 "laxis_arena_scalar_payload")
                  (trp_box 2 "laxis_native_box_i64") (trp_car 2 "laxis_arena_car")
                  (trp_cdr 2 "laxis_arena_cdr") (trp_write 3 "write"))
                (if (eq? probe "yes")
                '((owned_wall_gettime 2 "laxis_reader_tdp_clock")
                  (owned_wall_clock_nanosleep 4 "laxis_reader_tdp_wait")
                  (tsi_guest_arity 2 "laxis_reader_tdp_guest_arity")
                  (tsi_guest_box 2 "laxis_reader_tdp_guest_box")
                  (tsi_guest_apply 5 "laxis_reader_tdp_guest_apply"))
                '((owned_wall_gettime 2 "clock_gettime") (owned_wall_clock_nanosleep 4 "clock_nanosleep")
                  (tsi_guest_arity 2 "laxis_native_callable_arity") (tsi_guest_box 2 "laxis_native_box_i64")
                  (tsi_guest_apply 5 "laxis_reader_native_apply"))))))
        (if (eq? probe "yes") ".text\n.global main\n.set main,laxis_reader_timer_sidecar_drain_probe_main\n"
            (if (eq? probe "restart")
                (text+ ".text\n.global __wrap_laxis_reader_owned_timer_after\n.set __wrap_laxis_reader_owned_timer_after,laxis_reader_trp_after\n"
                       ".global __wrap_laxis_reader_owned_timer_advance\n.set __wrap_laxis_reader_owned_timer_advance,laxis_reader_trp_advance\n"
                       ".global __wrap_laxis_reader_boxed_restart_retire_result\n.set __wrap_laxis_reader_boxed_restart_retire_result,laxis_reader_trp_retire\n")
                "")))))

(defn emit-timer-index-sidecar (src probe)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        (cons '(native_buffer_capability 0 "")
            (if (eq? probe "yes")
                '((tsi_platform_map 6 "laxis_reader_tsi_probe_map")
                  (tsi_platform_unmap 2 "laxis_reader_tsi_probe_unmap")
                  (tsi_probe_real_map 6 "mmap") (tsi_probe_real_unmap 2 "munmap"))
                '((tsi_platform_map 6 "mmap") (tsi_platform_unmap 2 "munmap")))))
        (if (eq? probe "yes") ".text\n.global main\n.set main,laxis_reader_timer_sidecar_probe_main\n" ""))))

(defn emit-timer-index-storage (src probe)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")))
        (if (eq? probe "yes") ".text\n.global main\n.set main,laxis_reader_timer_index_probe_main\n" ""))))

(defn emit-elf-local-link (src)
    (list true (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")))))

(defn emit-elf-android-crt (src probe)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        (append '((native_buffer_capability 0 ""))
            (if (eq? probe "yes")
                '((crt_probe_open 2 "open") (crt_probe_stat 2 "fstat") (crt_probe_map 6 "mmap")
                  (crt_probe_close 1 "close") (crt_probe_unmap 2 "munmap") (crt_probe_fill 3 "memset"))
                nil)))
        (if (eq? probe "yes") ".text\n.global main\n.set main,laxis_reader_crt_probe_main\n" ""))))

(defn emit-elf-dynamic-import (src probe)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        (append '((native_buffer_capability 0 "") (elf_dyn_literal 1 "laxis_dyn_literal"))
            (if (if (eq? probe "yes") true (eq? probe "editor"))
                '((dyn_probe_fill 3 "memset") (dyn_probe_open 2 "open") (dyn_probe_stat 2 "fstat")
                  (dyn_probe_close 1 "close") (dyn_probe_map 6 "mmap") (dyn_probe_unmap 2 "munmap"))
                (if (if (eq? probe "pie") true (eq? probe "dso"))
                    '((pie_probe_open 2 "open") (pie_probe_stat 2 "fstat") (pie_probe_map 6 "mmap")
                      (pie_probe_close 1 "close") (pie_probe_unmap 2 "munmap") (pie_probe_write 3 "write"))
                    nil))))
        ".text\n.hidden laxis_dyn_literal\nlaxis_dyn_literal:\n"
        "    cmp x0,#" (if (eq? probe "editor") 17 13) "\n    b.hi 1f\n    adrp x9,.Ldyn_table\n"
        "    add x9,x9,:lo12:.Ldyn_table\n    ldr w10,[x9,x0,lsl #2]\n"
        "    add x0,x9,w10,sxtw\n    ret\n1: mov x0,#0\n    ret\n"
        ".section .rodata\n.balign 4\n.Ldyn_table:\n"
        ".word .Ldyn0-.Ldyn_table,.Ldyn1-.Ldyn_table,.Ldyn2-.Ldyn_table,.Ldyn3-.Ldyn_table\n"
        ".word .Ldyn4-.Ldyn_table,.Ldyn5-.Ldyn_table,.Ldyn6-.Ldyn_table,.Ldyn7-.Ldyn_table,.Ldyn8-.Ldyn_table\n"
        ".word .Ldyn9-.Ldyn_table,.Ldyn10-.Ldyn_table,.Ldyn11-.Ldyn_table,.Ldyn12-.Ldyn_table,.Ldyn13-.Ldyn_table\n"
        (if (eq? probe "editor")
            ".word .Ldyn14-.Ldyn_table,.Ldyn15-.Ldyn_table,.Ldyn16-.Ldyn_table,.Ldyn17-.Ldyn_table\n" "")
        ".Ldyn0: .asciz \"\"\n.Ldyn1: .asciz \"/system/bin/linker64\"\n"
        ".Ldyn2: .asciz \"libc.so\"\n.Ldyn3: .asciz \"libm.so\"\n.Ldyn4: .asciz \"libdl.so\"\n"
        ".Ldyn5: .asciz \"LIBC\"\n.Ldyn6: .asciz \"liblisp_studio.so\"\n"
        ".Ldyn7: .asciz \"laxis_reader_studio_sparse_observe_queue\"\n"
        ".Ldyn8: .asciz \"laxis_platform_read_memory\"\n"
        ".Ldyn9: .asciz \"Java_org_nativelisp_studio_StudioActivity_nativeStartLinked\"\n"
        ".Ldyn10: .asciz \"Java_org_nativelisp_studio_StudioActivity_nativeCloseLinked\"\n"
        ".Ldyn11: .asciz \"Java_org_nativelisp_studio_StudioActivity_requiresNativeStartup\"\n"
        ".Ldyn12: .asciz \"Java_org_nativelisp_studio_StudioActivity_nativeReadDiagnosticsLinked\"\n"
        ".Ldyn13: .asciz \"Java_org_nativelisp_studio_StudioActivity_nativeRequestLinked\"\n"
        (if (eq? probe "editor")
            (text+ ".Ldyn14: .asciz \"liblaxis_editor.so\"\n"
                ".Ldyn15: .asciz \"laxis_reader_editor_delimiter\"\n"
                ".Ldyn16: .asciz \"Java_org_nativelisp_studio_EditorAnalysis_nativeEditorAnalyze\"\n"
                ".Ldyn17: .asciz \"Java_org_nativelisp_studio_EditorAnalysis_nativeInlineSuggestion\"\n"
                ".text\n.global main\n.set main,laxis_reader_editor_probe_main\n") "")
        (if (eq? probe "yes") ".text\n.global main\n.set main,laxis_reader_dyn_probe_main\n"
            (if (eq? probe "pie") ".text\n.global main\n.set main,laxis_reader_pie_probe_main\n"
                (if (eq? probe "dso") ".text\n.global main\n.set main,laxis_reader_dso_probe_main\n" ""))))))

(defn emit-elf-archive-probe (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (archive_probe_open 2 "open") (archive_probe_stat 2 "fstat") (archive_probe_close 1 "close")
          (archive_probe_map 6 "mmap") (archive_probe_copy 3 "memcpy") (archive_probe_fill 3 "memset")))
        ".text\n.global main\n.set main,laxis_reader_archive_probe_main\n")))

(defn emit-elf-cross-link-probe (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (cross_probe_open 2 "open") (cross_probe_stat 2 "fstat") (cross_probe_close 1 "close")
          (cross_probe_map 6 "mmap")))
        ".text\n.global main\n.set main,laxis_reader_cross_probe_main\n")))

(defn emit-elf-local-link-probe (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (local_probe_open 2 "open") (local_probe_stat 2 "fstat") (local_probe_close 1 "close")
          (local_probe_map 6 "mmap") (local_probe_unmap 2 "munmap")))
        ".text\n.global main\n.set main,laxis_reader_local_probe_main\n")))

(defn emit-elf-object-probe (src)
    (list true (text+ (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (elf_probe_open 2 "open") (elf_probe_fstat 2 "fstat") (elf_probe_close 1 "close")
          (elf_probe_map 6 "mmap") (elf_probe_unmap 2 "munmap")
          (elf_probe_memset 3 "memset") (elf_probe_memcpy 3 "memcpy")))
        ".text\n.global main\n.set main,laxis_reader_elf_probe_main\n")))

(defn emit-active-probe (src)
    (list true (arm64-standalone-reader-unit (read src)
        '((workspace_entry_mode 2 "laxis_native_studio_workspace_entry_mode")
          (native_arena 1 "laxis_native_arena")
          (native_text_size 2 "laxis_native_text_size")
          (native_text_byte 3 "laxis_native_text_byte")
          (native_box_bool 2 "laxis_native_startup_bool")))))

(defn emit-workspace-enumeration (src)
    (list true
        (text+ (arm64-standalone-reader-unit (read src)
                   '((workspace_listing_load 2 "laxis_native_arena_load_word_at")
                     (workspace_listing_store 3 "laxis_native_arena_store_word_at")
                     (workspace_listing_fd 1 "laxis_workspace_listing_fd")
                     (workspace_listing_calloc 2 "calloc") (workspace_listing_free 1 "free")
                     (workspace_listing_strlen 1 "strlen")
                     (workspace_listing_sort 2 "laxis_workspace_listing_sort")
                     (workspace_listing_allowed 2 "laxis_reader_seed_project_name")
                     (workspace_listing_openat 4 "laxis_workspace_listing_openat")
                     (workspace_listing_fstatat 4 "laxis_workspace_listing_fstatat")
                     (workspace_listing_error 0 "laxis_workspace_listing_error")
                     (workspace_listing_clear_error 0 "laxis_workspace_listing_clear_error")
                     (workspace_listing_mode 1 "laxis_workspace_listing_mode")
                     (workspace_listing_dot 0 "laxis_workspace_listing_dot")
                     (workspace_listing_byte 2 "laxis_workspace_listing_byte")
                     (workspace_listing_put_byte 3 "laxis_workspace_listing_put_byte")
                     (workspace_listing_next 1 "readdir") (workspace_listing_fdopendir 1 "fdopendir")
                     (workspace_listing_close 1 "close") (workspace_listing_closedir 1 "closedir")
                     (workspace_listing_copy 3 "memcpy") (workspace_listing_strdup 1 "strdup")
                     (workspace_listing_text 3 "laxis_native_startup_literal_text")
                     (workspace_listing_pair 3 "laxis_native_startup_pair")
                     (workspace_listing_begin 1 "laxis_environment_begin")
                     (workspace_listing_commit 1 "laxis_environment_commit")
                     (workspace_listing_rollback 1 "laxis_environment_rollback")))
            ".text\n.global laxis_native_studio_workspace_files\n.hidden laxis_native_studio_workspace_files\n"
            ".set laxis_native_studio_workspace_files,laxis_reader_workspace_listing_files\n"
            (apply text+ (map (fn (name) (text+ ".hidden laxis_reader_workspace_listing_" name "\n"))
                '("word" "box" "publish" "release" "open" "stat" "excluded"
                  "save" "entry" "items" "directory" "run" "files")))
            ".p2align 2\n.hidden laxis_workspace_listing_fd\nlaxis_workspace_listing_fd:\n"
            "    ldr w0,[x0,#120]\n    ret\n"
            ".p2align 2\n.hidden laxis_workspace_listing_compare\nlaxis_workspace_listing_compare:\n"
            "    ldr x0,[x0]\n    ldr x1,[x1]\n    b strcmp\n"
            ".p2align 2\n.hidden laxis_workspace_listing_sort\nlaxis_workspace_listing_sort:\n"
            "    mov x2,#8\n    adr x3,laxis_workspace_listing_compare\n    b qsort\n"
            ".p2align 2\n.hidden laxis_workspace_listing_mode\nlaxis_workspace_listing_mode:\n"
            "    ldr w0,[x0,#16]\n    ret\n"
            ".p2align 2\n.hidden laxis_workspace_listing_byte\nlaxis_workspace_listing_byte:\n"
            "    ldrb w0,[x0,x1]\n    ret\n"
            ".p2align 2\n.hidden laxis_workspace_listing_put_byte\nlaxis_workspace_listing_put_byte:\n"
            "    strb w2,[x0,x1]\n    mov x0,#0\n    ret\n"
            ".p2align 2\n.hidden laxis_workspace_listing_dot\nlaxis_workspace_listing_dot:\n"
            "    adr x0,.Lworkspace_listing_dot\n    ret\n.Lworkspace_listing_dot:\n    .asciz \".\"\n    .p2align 2\n"
            ".hidden laxis_workspace_listing_openat\nlaxis_workspace_listing_openat:\n"
            "    str x30,[sp,#-16]!\n    bl openat\n    sxtw x0,w0\n    ldr x30,[sp],#16\n    ret\n"
            ".hidden laxis_workspace_listing_fstatat\nlaxis_workspace_listing_fstatat:\n"
            "    str x30,[sp,#-16]!\n    bl fstatat\n    sxtw x0,w0\n    ldr x30,[sp],#16\n    ret\n"
            ".hidden laxis_workspace_listing_error\nlaxis_workspace_listing_error:\n"
            "    str x30,[sp,#-16]!\n    bl __errno\n    ldr w0,[x0]\n    ldr x30,[sp],#16\n    ret\n"
            ".hidden laxis_workspace_listing_clear_error\nlaxis_workspace_listing_clear_error:\n"
            "    str x30,[sp,#-16]!\n    bl __errno\n    str wzr,[x0]\n    mov x0,#0\n    ldr x30,[sp],#16\n    ret\n")))

(defn heap-test-support (forms)
    (if (null? forms) nil
        (if (arm64-control-name-member? (at (car forms) 1) '(cc_arena_ok cc_handle_ok cc_kind cc_field))
            (cons (car forms) (heap-test-support (cdr forms)))
            (heap-test-support (cdr forms)))))

(defn emit-heap-roots-test (support src)
    (list true (arm64-standalone-reader-unit
        (append (heap-test-support (read support)) (read src))
        '((native_buffer_capability 0 "")))))

(defn heap-worker-layout-support (forms)
    (if (null? forms) nil
        (if (arm64-control-name-member? (at (car forms) 1)
              '(worker_child_environment_bytes worker_child_frame_count worker_child_row_count
                worker_child_frames worker_child_rows worker_child_arena
                worker_services_session_bytes worker_services_timers_bytes worker_services_events_bytes
                worker_services_bytes worker_program_slots worker_program_text_bytes
                worker_program_arena_bytes worker_program_session worker_program_service_ledger
                worker_program_console_ranges worker_program_console_range_words
                worker_program_checkpoint_scope_slot worker_program_checkpoint_batch_slot
                worker_program_record_reuse_table worker_program_record_reuse_words
                worker_program_heap_temporary_ledger worker_program_heap_collect_context worker_program_span worker_program_allocate
                worker_program_timer_slot worker_program_event_slot worker_program_table_close
                worker_program_close heap_temp_ledger_words heap_temp_ledger_init
                worker_mixed_role worker_console_session_slot worker_console_start_reserved
                worker_console_init_heap_ledger))
            (cons (car forms) (heap-worker-layout-support (cdr forms)))
            (heap-worker-layout-support (cdr forms)))))

(defn emit-heap-live-test (support src)
    (list true (text+ (arm64-standalone-reader-unit
        (append (heap-test-support (read support)) (read src))
        '((native_buffer_capability 0 "")
          (fixture_map 6 "mmap") (fixture_unmap 2 "munmap")))
        "\n.text\n.global main\n.set main,laxis_reader_heap_live_fixture\n")))

(defn emit-heap-worker-layout-test (worker ledger src)
    (list true (text+ (arm64-standalone-reader-unit
            (append (heap-worker-layout-support (read worker))
                    (heap-worker-layout-support (read ledger)) (read src))
            '((native_buffer_capability 0 "")
              (worker_platform_map 6 "mmap") (worker_platform_unmap 2 "munmap")))
            "\n.text\n.global main\n.set main,laxis_reader_fixture_worker_heap_suite\n")))

(defn heap-console-scope-support (forms)
    (append
        (filter (fn (form) (not (arm64-control-name-member? (at form 1)
            '(worker_console_start_reserved worker_console_init_heap_ledger))))
            (heap-worker-layout-support forms))
        (filter (fn (form) (arm64-control-name-member? (at form 1)
            '(worker_console_heap_roots_ledger worker_console_heap_roots_admit worker_console_heap_roots_begin
              worker_console_heap_roots_add worker_console_heap_roots_end
              circular_session_arena circular_session_words cc_arena_ok cc_handle_ok
              cc_kind heap_temp_ledger_state heap_temp_ledger_handles
              heap_temp_ledger_frame heap_temp_ledger_push heap_temp_ledger_top
              heap_temp_ledger_add heap_temp_ledger_pop
              worker_console_scratch_words worker_console_retire_slots cc_box_scalar cc_field
              worker_console_heap_roots_boxed_begin worker_console_heap_roots_boxed_abort
              worker_console_heap_roots_boxed_token worker_console_heap_roots_boxed_add
              worker_console_heap_roots_boxed_end)))
            forms)))

(defn emit-heap-console-scope-test (worker ledger src)
    (list true (text+ (arm64-standalone-reader-unit
            (append (heap-console-scope-support (read worker))
                    (heap-console-scope-support (read ledger)) (read src))
            '((native_buffer_capability 0 "")
              (worker_platform_map 6 "mmap") (worker_platform_unmap 2 "munmap")))
            "\n.text\n.global main\n.set main,laxis_reader_fixture_console_heap_scope\n")))

(defn emit-heap-sparse-test (support src)
    (list true (arm64-standalone-reader-unit
        (append (heap-test-support (read support)) (read src))
        '((native_buffer_capability 0 "")
          (studio_box_owner_base 1 "laxis_reader_studio_box_owner_base")
          (studio_owner_mapping_bytes 1 "laxis_reader_studio_owner_mapping_bytes")
          (studio_owner_sparse_descriptor 1 "laxis_reader_studio_owner_sparse_descriptor")
          (studio_range_validate 1 "laxis_reader_studio_range_validate")
          (studio_box_attached 2 "laxis_reader_studio_box_attached")
          (studio_box_size 3 "laxis_reader_studio_box_size")
          (studio_box_at 4 "laxis_reader_studio_box_at")))))

(defn emit-layout-adaptive-count (source)
    (list true (arm64-standalone-reader-unit (read source)
        '((native_arena 1 "laxis_native_arena")
          (native_datum_car 2 "laxis_arena_car")
          (native_datum_cdr 2 "laxis_arena_cdr")
          (native_value_kind 2 "laxis_arena_kind")
          (native_layout_identity 5 "laxis_reader_native_identity_equal")
          (native_box_bool 2 "laxis_reader_scalar_cache_bool")))))

(defn emit-completion-spans (src)
    (list true (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (native_text_byte 3 "laxis_native_text_byte")
          (native_text_size 2 "laxis_native_text_size")
          (ss_skip 3 "laxis_reader_ss_skip")
          (ss_open 1 "laxis_reader_ss_open")
          (ss_declaration 3 "laxis_reader_ss_declaration")
          (ss_second 3 "laxis_reader_ss_second")
          (ss_atom_end 3 "laxis_reader_ss_atom_end")
          (ss_symbol 4 "laxis_reader_ss_symbol")
          (ss_proper_tail 4 "laxis_reader_ss_proper_tail")
          (ss_form 4 "laxis_reader_ss_form")))))

(defn emit (src memory)
    (list true (text+
        (emit-guest-reader-descriptor "phase" -2)
        (emit-guest-reader-descriptor "runtime" -2)
        (emit-guest-reader-descriptor "runtime_next" 3)
        ".text\n.p2align 2\n.hidden laxis_guest_read_no_input\nlaxis_guest_read_no_input:\n    cbnz x1, .Lguest_read_runtime_failure\n    adrp x1, .Lguest_read_no_input\n    add x1, x1, :lo12:.Lguest_read_no_input\n    mov x2, #46\n    b laxis_native_startup_literal_text\n.Lguest_read_runtime_failure:\n    adrp x1, .Lguest_read_runtime_message\n    add x1, x1, :lo12:.Lguest_read_runtime_message\n    mov x2, #(.Lguest_read_runtime_end - .Lguest_read_runtime_message)\n    b laxis_native_startup_literal_text\n.hidden laxis_guest_reader_error_type\nlaxis_guest_reader_error_type:\n    adrp x1, .Lguest_reader_error_type\n    add x1, x1, :lo12:.Lguest_reader_error_type\n    mov x2, #6\n    b laxis_native_intern_build_symbol\n.pushsection .rodata,\"a\",%progbits\n.Lguest_read_no_input:\n    .ascii \"interactive read unavailable in compiler phase\"\n.Lguest_read_runtime_message:\n    .ascii \"no interactive input source is set\"\n.Lguest_read_runtime_end:\n.Lguest_reader_error_type:\n    .ascii \":error\"\n.popsection\n"
        ; Stack arguments are private to the call, including reentrant readers.
        ".text\n.p2align 2\n.hidden laxis_guest_reader_dispatch\nlaxis_guest_reader_dispatch:\n    stp x29, x30, [sp, #-32]!\n    mov x29, sp\n    stp x2, x3, [sp, #16]\n    mov x2, #-1\n    add x3, sp, #16\n    mov x4, #2\n    bl laxis_reader_native_apply\n    ldp x29, x30, [sp], #32\n    ret\n"
        ".text\n.p2align 2\n.hidden laxis_guest_read_path\nlaxis_guest_read_path:\n    adrp x1, .Lguest_read_path\n    add x1, x1, :lo12:.Lguest_read_path\n    mov x2, #6\n    b laxis_native_startup_literal_text\n.pushsection .rodata,\"a\",%progbits\n.Lguest_read_path:\n    .ascii \"<read>\"\n.popsection\n"
        ".text\n.p2align 2\n.global laxis_reader_native_host_symbols\n.hidden laxis_reader_native_host_symbols\n.type laxis_reader_native_host_symbols,%function\nlaxis_reader_native_host_symbols:\n    mov x2, #0\n    b laxis_reader_native_host_scan_symbols\n.size laxis_reader_native_host_symbols, .-laxis_reader_native_host_symbols\n"
        ; Only the AAPCS64 adaptation remains at the process boundary:
        ; reserve six private, zeroed words and call the optional provider.
        ".text\n.p2align 2\n.global laxis_native_studio_memory_values\n.hidden laxis_native_studio_memory_values\n"
        ".type laxis_native_studio_memory_values,%function\nlaxis_native_studio_memory_values:\n"
        "    stp x29,x30,[sp,#-64]!\n    add x1,sp,#16\n"
        "    stp xzr,xzr,[x1]\n    stp xzr,xzr,[x1,#16]\n    stp xzr,xzr,[x1,#32]\n"
        "    bl laxis_reader_studio_memory_values\n    ldp x29,x30,[sp],#64\n    ret\n"
        ".size laxis_native_studio_memory_values,.-laxis_native_studio_memory_values\n"
        ".p2align 2\n.weak laxis_platform_read_memory\nlaxis_memory_platform:\n"
        "    adrp x9,:got:laxis_platform_read_memory\n"
        "    ldr x9,[x9,:got_lo12:laxis_platform_read_memory]\n    cbz x9,1f\n"
        "    stp x29,x30,[sp,#-16]!\n    blr x9\n    uxtw x0,w0\n"
        "    ldp x29,x30,[sp],#16\n    ret\n1:  mov x0,#0\n    ret\n"
        (arm64-standalone-reader-unit (read memory)
            '((native_buffer_capability 0 "")
              (memory_platform 1 "laxis_memory_platform")
              (memory_begin 1 "laxis_environment_begin")
              (memory_commit 1 "laxis_environment_commit")
              (memory_rollback 1 "laxis_environment_rollback")
              (native_box_word 2 "laxis_native_box_i64")
              (native_box_bool 2 "laxis_native_startup_bool")
              (native_pair 3 "laxis_native_startup_pair")))
        (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (native_text_byte 3 "laxis_native_text_byte")
          (native_arena 1 "laxis_native_arena")
          (native_callable_arity 2 "laxis_reader_native_callable_arity")
          (native_reader_dispatch 4 "laxis_guest_reader_dispatch")
          (native_guest_read_path 1 "laxis_guest_read_path")
          (native_guest_read_no_input 2 "laxis_guest_read_no_input")
          (native_reader_error_type 1 "laxis_guest_reader_error_type")
          (native_raise_reader_error 3 "laxis_reader_native_raise_error_value")
          (native_syntax_location 2 "laxis_reader_native_syntax_location")
          (native_syntax_with_source 6 "laxis_reader_native_syntax_with_source")
          (native_pair_with_origin 3 "laxis_native_pair_with_origin")
          (native_datum_car 2 "laxis_arena_car")
          (native_datum_cdr 2 "laxis_arena_cdr")
          (native_box_word 2 "laxis_native_box_i64")
          (native_box_bool 2 "laxis_native_startup_bool")
          (native_box_unit 1 "laxis_native_box_unit")
          (native_bigint_decimal 3 "laxis_reader_bigint_from_decimal")
          (decimal_reader_token 7 "laxis_reader_decimal_reader_token")
          (native_source_symbol 4 "laxis_native_source_symbol")
          (native_source_prefix 2 "laxis_native_source_prefix")
          (native_text_size 2 "laxis_native_text_size")
          (native_text_copy_slice 4 "laxis_native_text_copy_slice")
          (native_pair 3 "laxis_native_startup_pair")
          (native_text_sink_new 0 "laxis_native_text_sink_new")
          (native_text_sink_byte 2 "laxis_native_text_sink_byte")
          (native_value_kind 2 "laxis_arena_kind")
          (native_scalar_payload 2 "laxis_arena_scalar_payload")
          (native_utf8_emit 2 "laxis_reader_native_utf8_emit")
          (native_text_sink_done 3 "laxis_native_text_sink_done")
          (native_utf8_next 4 "laxis_reader_native_utf8_next")
          (native_utf8_valid_tail 4 "laxis_reader_native_utf8_valid_tail")
          (native_utf8_scalar 5 "laxis_reader_native_utf8_scalar")
          (native_array_list_add 3 "laxis_reader_array_list_add_value")
          (ss_name_start 3 "laxis_reader_ss_name_start")
          (native_reverse_tail 4 "laxis_reader_native_reverse_tail"))))))
LXS
    cat "$root/integrated/managed/arm64-studio-scalar-owner-emitter.lxs"
    if [[ $profile == heap-counted-collect-unit || $profile == heap-compiled-safepoint-unit ]]; then
        cat "$root/tests/native-heap-counted-collect-emitter.lxs"
    fi
    if [[ $profile == heap-compiled-safepoint-unit ]]; then
        if [[ $safepoint_variant == source* ]]; then
            cat -- "$root/integrated/managed"/arm64-closed-{source-units,library-set,callbacks,startup}.lxs
            if [[ $safepoint_variant == source-guarded || $safepoint_variant == source-direct-collect || $safepoint_variant == source-retained-boot ]]; then
                if [[ $safepoint_variant == source-direct-collect || $safepoint_variant == source-retained-boot ]]; then
                    cat "$root/integrated/managed/arm64-worker-reservation-abi.lxs"
                fi
                cat -- "$root/integrated/managed/arm64-closed-boxed-startup.lxs" \
                    "$root/integrated/managed/arm64-boxed-gc-lowering.lxs" \
                    "$root/integrated/managed/arm64-boxed-gc-profile.lxs"
            elif [[ $safepoint_variant == source-unrooted ]]; then
                cat -- "$root/integrated/managed/arm64-closed-boxed-startup.lxs"
            else
                compiler_substitutions=(-e 's/^(defn arm64-boxed-indirect-call /(defn fixture-stock-boxed-indirect-call /')
                fixture_substitutions=(-e 's/^(defn boxed-gc-indirect-call /(defn arm64-boxed-indirect-call /')
                if [[ $safepoint_variant == source-binary ]]; then
                    compiler_substitutions+=(-e 's/^(defn arm64-boxed-binary /(defn fixture-stock-boxed-binary /')
                    fixture_substitutions+=(-e 's/^(defn boxed-gc-binary /(defn arm64-boxed-binary /')
                elif [[ $safepoint_variant == source-let || $safepoint_variant == source-mutable ]]; then
                    compiler_substitutions+=(-e 's/^(defn arm64-boxed-let-bindings /(defn fixture-stock-boxed-let-bindings /')
                    fixture_substitutions+=(-e 's/^(defn boxed-gc-let-bindings /(defn arm64-boxed-let-bindings /')
                fi
                if [[ $safepoint_variant == source-values || $safepoint_variant == source-mutable ]]; then
                    compiler_substitutions+=(-e 's/^(defn arm64-boxed-let-values /(defn fixture-stock-boxed-let-values /')
                    fixture_substitutions+=(-e 's/^(defn boxed-gc-let-values /(defn arm64-boxed-let-values /')
                fi
                sed "${compiler_substitutions[@]}" "$root/integrated/managed/arm64-closed-boxed-startup.lxs"
                if (( ${#fixture_substitutions[@]} )); then
                    sed "${fixture_substitutions[@]}" "$root/integrated/managed/arm64-boxed-gc-lowering.lxs"
                else
                    cat -- "$root/integrated/managed/arm64-boxed-gc-lowering.lxs"
                fi
            fi
        else
            grep -E '^\(defn arm64-boxed-(slot|param-slot) ' "$root/integrated/managed/arm64-closed-boxed-startup.lxs"
        fi
        cat "$root/integrated/managed/arm64-boxed-gc-root-plan.lxs" \
            "$root/tests/native-heap-compiled-safepoint-emitter.lxs"
    fi
} > compiler.lxs
if [[ $profile == voice ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-voice-lexer "($(cat "$root/android-runtime/studio_voice_lexer.lxs")
)" > generated.S
elif [[ $profile == structure ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-structure-spans "($(cat "$root/android-runtime/studio_structure_spans.lxs")
)" > generated.S
elif [[ $profile == boxed-candidate-joint-restart-runtime-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-run-driver "($(cat "$root/tests/native-boxed-candidate-studio-run.lxs")
)" > generated.S
elif [[ $profile == boxed-candidate-joint-restart-runtime || $profile == boxed-candidate-timers-probe || $profile == boxed-candidate-joint-restart-probe || $profile == boxed-candidate-joint-restart-callable-probe || $profile == boxed-candidate-joint-probe || $profile == boxed-candidate-joint-callable-probe || $profile == boxed-candidate-timer-aliases-probe ]]; then
    services=timer
    if [[ $profile == boxed-candidate-joint-restart-runtime ]]; then services=joint-restart-runtime; fi
    if [[ $profile == boxed-candidate-joint-restart-callable-probe ]]; then services=joint-restart-values; fi
    if [[ $profile == boxed-candidate-joint-restart-probe ]]; then services=joint-restart; fi
    if [[ $profile == boxed-candidate-joint-probe ]]; then services=joint; fi
    if [[ $profile == boxed-candidate-joint-callable-probe ]]; then services=joint-values; fi
    if [[ $profile == boxed-candidate-timer-aliases-probe ]]; then services=aliases; fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-timers-probe "($(cat "$root/android-runtime/"{native_boxed_candidate_arena,native_boxed_candidate_geometry,native_boxed_candidate_values,native_boxed_candidate_witness,native_boxed_candidate_result,native_boxed_candidate_activation,native_boxed_candidate_call}.lxs)
$(if [[ $services == joint-restart-runtime ]]; then cat "$root/android-runtime/"{native_boxed_candidate_joint,native_boxed_candidate_studio_run}.lxs; elif [[ $services == joint || $services == joint-values || $services == joint-restart || $services == joint-restart-values ]]; then cat "$root/android-runtime/native_boxed_candidate_joint.lxs" "$root/tests/native-boxed-candidate-joint-probe.lxs"; else cat "$root/tests/native-boxed-candidate-timers-probe.lxs"; fi)
$(if [[ $services == aliases ]]; then cat "$root/tests/native-boxed-candidate-timer-alias-probe.lxs"; fi)
$(if [[ $services == joint-restart-runtime ]]; then cat "$root/android-runtime/native_boxed_candidate_joint_restart.lxs"; elif [[ $services == joint-restart || $services == joint-restart-values ]]; then cat "$root/android-runtime/native_boxed_candidate_joint_restart.lxs" "$root/tests/native-boxed-candidate-restart-probe.lxs"; fi)
)" "($(cat "$root/android-runtime/"{native_timer_index_storage,native_timer_index_drain,native_boxed_candidate_timers}.lxs)
)" "$services" "($(cat "$root/tests/native-boxed-candidate-timers-probe.lxs")
)" > generated.S
    if [[ $services == aliases || $services == joint-values || $services == joint-restart-values || $services == joint-restart-runtime ]]; then
        "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-timer-aliases "($(cat "$root/android-runtime/native_boxed_candidate_timer_aliases.lxs")
)" >> generated.S
    fi
    if [[ $services == joint || $services == joint-values || $services == joint-restart || $services == joint-restart-values || $services == joint-restart-runtime ]]; then
        "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-event-image-probe "($(cat "$root/android-runtime/"{event_registry,native_boxed_candidate_event,native_boxed_candidate_event_owner,native_boxed_candidate_event_adapter,native_boxed_candidate_event_image,native_boxed_candidate_event_service}.lxs)
$(if [[ $services == joint-values || $services == joint-restart-values || $services == joint-restart-runtime ]]; then cat "$root/android-runtime/"{native_boxed_candidate_event_callable,native_boxed_candidate_joint_callable}.lxs; fi)
(defn bcea_bool ((arena :i64) (truth :i64)) :i64 (bcv_scalar arena 4 truth))
)" "$services" >> generated.S
    fi
    if [[ $services == joint-restart || $services == joint-restart-values || $services == joint-restart-runtime ]]; then
        "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-restart-scope "($(cat "$root/android-runtime/"{native_boxed_candidate_restart_transfer,native_boxed_candidate_restart_scope}.lxs)
)" "$services" >> generated.S
    fi
elif [[ $profile == boxed-candidate-activation-probe || $profile == boxed-candidate-event-service-probe || $profile == boxed-candidate-event-flat-probe || $profile == boxed-candidate-event-callable-probe ]]; then
    special=plain
    if [[ $profile == boxed-candidate-event-service-probe ]]; then special=events; fi
    if [[ $profile == boxed-candidate-event-flat-probe ]]; then special=event-flat; fi
    if [[ $profile == boxed-candidate-event-callable-probe ]]; then special=firstclass; fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-activation-probe "($(cat "$root/android-runtime/"{native_boxed_candidate_arena,native_boxed_candidate_geometry,native_boxed_candidate_values,native_boxed_candidate_witness,native_boxed_candidate_result,native_boxed_candidate_activation}.lxs)
$(if [[ $special != plain ]]; then cat "$root/tests/native-boxed-candidate-event-service-probe.lxs"; if [[ $special == firstclass ]]; then printf '%s\n' '(defn bceep_extra_import ((id :i64)) :i64 (if (< 26 id) (< id 30) 0))'; else printf '%s\n' '(defn bceep_extra_import ((id :i64)) :i64 0)'; fi; else cat "$root/tests/native-boxed-candidate-activation-probe.lxs"; fi)
)" "$special" > generated.S
    if [[ $special != plain ]]; then
        service=yes
        if [[ $special == firstclass ]]; then service=firstclass; fi
        "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-event-image-probe "($(cat "$root/android-runtime/"{event_registry,native_boxed_candidate_event,native_boxed_candidate_call,native_boxed_candidate_event_owner,native_boxed_candidate_event_adapter,native_boxed_candidate_event_image,native_boxed_candidate_event_service}.lxs)
$(if [[ $special == firstclass ]]; then cat "$root/android-runtime/native_boxed_candidate_event_callable.lxs"; fi)
(defn bcea_bool ((arena :i64) (truth :i64)) :i64 (bcv_scalar arena 4 truth))
)" "$service" >> generated.S
    fi
elif [[ $profile == boxed-candidate-witness-probe || $profile == boxed-candidate-producer-probe || $profile == boxed-candidate-event-image-probe ]]; then
    producer=no
    hook=default
    if [[ $profile != boxed-candidate-witness-probe ]]; then producer=yes; fi
    if [[ $profile == boxed-candidate-event-image-probe ]]; then hook=event; fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-witness-probe "($(cat "$root/android-runtime/"{native_boxed_candidate_arena,native_boxed_candidate_geometry,native_boxed_candidate_values,native_boxed_candidate_witness}.lxs "$root/tests/"{native-boxed-candidate-values-probe,native-boxed-candidate-witness-probe}.lxs)
$(if [[ $producer == yes ]]; then cat "$root/tests/native-boxed-candidate-producer-probe.lxs"; fi)
)" "$producer" "$hook" > generated.S
    if [[ $hook == event ]]; then
        "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-event-image-probe "($(cat "$root/android-runtime/"{event_registry,native_boxed_candidate_event,native_boxed_candidate_call,native_boxed_candidate_event_owner,native_boxed_candidate_event_adapter,native_boxed_candidate_event_image}.lxs "$root/tests/native-boxed-candidate-event-image-probe.lxs")
)" no >> generated.S
    fi
elif [[ $profile == boxed-candidate-call-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-call-probe "($(cat "$root/android-runtime/"{native_boxed_candidate_arena,native_boxed_candidate_geometry,native_boxed_candidate_values,native_boxed_candidate_call}.lxs "$root/tests/"{native-boxed-candidate-values-probe,native-boxed-candidate-call-probe}.lxs)
)" > generated.S
elif [[ $profile == boxed-candidate-values-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-values-probe "($(cat "$root/android-runtime/"{native_boxed_candidate_arena,native_boxed_candidate_geometry,native_boxed_candidate_values}.lxs "$root/tests/native-boxed-candidate-values-probe.lxs")
)" > generated.S
elif [[ $profile == boxed-candidate-result-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-result-probe "($(cat "$root/android-runtime/"{native_boxed_candidate_arena,native_boxed_candidate_geometry,native_boxed_candidate_result}.lxs "$root/tests/native-boxed-candidate-result-probe.lxs")
)" > generated.S
elif [[ $profile == boxed-candidate-list-display-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-list-display-probe "($(cat "$root/android-runtime/"{native_boxed_candidate_arena,native_boxed_candidate_list_display}.lxs "$root/tests/native-boxed-candidate-list-display-probe.lxs")
)" > generated.S
elif [[ $profile == boxed-candidate-event-adapter-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-event-adapter-probe "($(cat "$root/android-runtime/"{event_registry,native_boxed_candidate_event,native_boxed_candidate_arena,native_boxed_candidate_geometry,native_boxed_candidate_values,native_boxed_candidate_call,native_boxed_candidate_event_owner,native_boxed_candidate_event_adapter,native_boxed_candidate_event_failure}.lxs "$root/tests/native-boxed-candidate-event-adapter-probe.lxs")
)" "($(cat "$root/android-runtime/native_boxed_candidate_result.lxs")
)" > generated.S
elif [[ $profile == boxed-candidate-event-owner-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-event-owner-probe "($(cat "$root/android-runtime/"{event_registry,native_boxed_candidate_event,native_boxed_candidate_arena,native_boxed_candidate_event_owner}.lxs "$root/tests/"native-boxed-candidate-event{,-owner}-probe.lxs)
)" > generated.S
elif [[ $profile == boxed-candidate-event-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-event-probe "($(cat "$root/android-runtime/"{event_registry,native_boxed_candidate_event}.lxs "$root/tests/native-boxed-candidate-event-probe.lxs")
)" > generated.S
elif [[ $profile == boxed-candidate-geometry-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-geometry-probe "($(cat "$root/android-runtime/"{native_boxed_candidate_arena,native_boxed_candidate_geometry}.lxs "$root/tests/native-boxed-candidate-geometry-probe.lxs")
)" > generated.S
elif [[ $profile == boxed-candidate-arena-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-candidate-arena-probe "($(cat "$root/android-runtime/native_boxed_candidate_arena.lxs" "$root/tests/native-boxed-candidate-arena-probe.lxs")
)" > generated.S
elif [[ $profile == boxed-indexed-timer-route ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-indexed-route "($(cat "$root/android-runtime/"{native_timer_index_storage,native_timer_index_sidecar,native_timer_index_drain,native_boxed_indexed_timer_owner,native_boxed_indexed_timer_route}.lxs)
)" > generated.S
elif [[ $profile == boxed-indexed-timer-owner || $profile == boxed-indexed-timer-owner-probe ]]; then
    probe=no
    if [[ $profile == boxed-indexed-timer-owner-probe ]]; then probe=yes; fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-boxed-indexed-timer-owner "($(cat "$root/android-runtime/native_timer_index_storage.lxs" "$root/android-runtime/native_timer_index_sidecar.lxs" "$root/android-runtime/native_boxed_indexed_timer_owner.lxs")
$(if [[ $probe == yes ]]; then cat "$root/tests/native-boxed-indexed-timer-owner-probe.lxs"; fi)
)" "$probe" > generated.S
elif [[ $profile == timer-index-drain || $profile == timer-index-drain-probe || $profile == timer-index-restart-probe ]]; then
    probe=no
    if [[ $profile == timer-index-drain-probe ]]; then probe=yes; fi
    if [[ $profile == timer-index-restart-probe ]]; then probe=restart; fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-timer-index-drain "($(cat "$root/android-runtime/native_timer_index_storage.lxs" "$root/android-runtime/native_timer_index_sidecar.lxs" "$root/android-runtime/native_timer_index_drain.lxs")
$(if [[ $probe != restart ]]; then cat "$root/android-runtime/native_owned_wall_clock.lxs"; fi)
$(if [[ $probe == yes ]]; then cat "$root/tests/native-timer-sidecar-drain-probe.lxs"; fi)
$(if [[ $probe == restart ]]; then cat "$root/tests/native-timer-sidecar-restart-probe.lxs"; fi)
)" "$probe" > generated.S
elif [[ $profile == timer-index-sidecar || $profile == timer-index-sidecar-probe ]]; then
    probe=no
    if [[ $profile == timer-index-sidecar-probe ]]; then probe=yes; fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-timer-index-sidecar "($(cat "$root/android-runtime/native_timer_index_storage.lxs" "$root/android-runtime/native_timer_index_sidecar.lxs")
$(if [[ $probe == yes ]]; then cat "$root/tests/native-timer-sidecar-probe.lxs"; fi)
)" "$probe" > generated.S
elif [[ $profile == timer-index-storage || $profile == timer-index-storage-probe ]]; then
    probe=no
    if [[ $profile == timer-index-storage-probe ]]; then probe=yes; fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-timer-index-storage "($(cat "$root/android-runtime/native_timer_index_storage.lxs")
$(if [[ $probe == yes ]]; then cat "$root/tests/native-timer-index-storage-probe.lxs"; fi)
)" "$probe" > generated.S
elif [[ $profile == elf-local-link-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-elf-local-link-probe "($(cat "$root/android-runtime/studio_elf_object.lxs" "$root/android-runtime/studio_elf_local_link.lxs" "$root/tests/studio-elf-local-link-probe.lxs")
)" > generated.S
elif [[ $profile == elf-cross-link-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-elf-cross-link-probe "($(cat "$root/android-runtime/studio_elf_object.lxs" "$root/android-runtime/studio_elf_local_link.lxs" "$root/android-runtime/studio_elf_cross_link.lxs" "$root/tests/studio-elf-cross-link-probe.lxs")
)" > generated.S
elif [[ $profile == elf-archive-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-elf-archive-probe "($(cat "$root/android-runtime/studio_elf_object.lxs" "$root/android-runtime/studio_elf_local_link.lxs" "$root/android-runtime/studio_elf_cross_link.lxs" "$root/android-runtime/studio_elf_archive.lxs" "$root/android-runtime/studio_elf_archive_select.lxs" "$root/tests/studio-elf-archive-probe.lxs")
)" > generated.S
elif [[ $profile == elf-android-crt || $profile == elf-android-crt-probe ]]; then
    probe=no
    if [[ $profile == elf-android-crt-probe ]]; then probe=yes; fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-elf-android-crt "($(cat "$root/android-runtime/studio_elf_object.lxs" "$root/android-runtime/native_request_sha256.lxs" "$root/android-runtime/studio_elf_android_crt.lxs")
$(if [[ $probe == yes ]]; then cat "$root/tests/studio-elf-android-crt-probe.lxs"; fi)
)" "$probe" > generated.S
elif [[ $profile == elf-dso-gnu-hash || $profile == elf-dso-gnu-hash-probe ]]; then
    probe=no
    if [[ $profile == elf-dso-gnu-hash-probe ]]; then probe=dso; fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-elf-dynamic-import "($(cat "$root/android-runtime/studio_elf_object.lxs" "$root/android-runtime/studio_elf_local_link.lxs" "$root/android-runtime/studio_elf_cross_link.lxs" "$root/android-runtime/studio_elf_dynamic_role.lxs" "$root/android-runtime/studio_elf_pie_tables.lxs" "$root/android-runtime/studio_elf_dso_gnu_hash.lxs")
$(if [[ $probe == dso ]]; then cat "$root/tests/studio-elf-dso-gnu-hash-probe.lxs"; fi)
)" "$probe" > generated.S
elif [[ $profile == elf-pie-tables || $profile == elf-pie-tables-probe ]]; then
    probe=no
    if [[ $profile == elf-pie-tables-probe ]]; then probe=pie; fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-elf-dynamic-import "($(cat "$root/android-runtime/studio_elf_object.lxs" "$root/android-runtime/studio_elf_local_link.lxs" "$root/android-runtime/studio_elf_cross_link.lxs" "$root/android-runtime/studio_elf_pie_tables.lxs")
$(if [[ $probe == pie ]]; then cat "$root/tests/studio-elf-pie-tables-probe.lxs"; fi)
)" "$probe" > generated.S
elif [[ $profile == elf-editor-role-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-elf-dynamic-import "($(cat "$root/android-runtime/studio_elf_object.lxs" "$root/android-runtime/studio_elf_local_link.lxs" "$root/android-runtime/studio_elf_cross_link.lxs" "$root/android-runtime/studio_elf_dynamic_role.lxs" "$root/android-runtime/studio_elf_dynamic_import.lxs" "$root/android-runtime/studio_elf_dynamic_editor.lxs" "$root/tests/studio-elf-editor-role-probe.lxs")
)" editor > generated.S
elif [[ $profile == elf-dynamic-import || $profile == elf-dynamic-import-probe ]]; then
    probe=no
    if [[ $profile == elf-dynamic-import-probe ]]; then probe=yes; fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-elf-dynamic-import "($(cat "$root/android-runtime/studio_elf_object.lxs" "$root/android-runtime/studio_elf_local_link.lxs" "$root/android-runtime/studio_elf_cross_link.lxs" "$root/android-runtime/studio_elf_dynamic_role.lxs" "$root/android-runtime/studio_elf_dynamic_import.lxs")
$(if [[ $probe == yes ]]; then cat "$root/tests/studio-elf-dynamic-import-probe.lxs"; fi)
)" "$probe" > generated.S
elif [[ $profile == elf-archive ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-elf-local-link "($(cat "$root/android-runtime/studio_elf_object.lxs" "$root/android-runtime/studio_elf_local_link.lxs" "$root/android-runtime/studio_elf_cross_link.lxs" "$root/android-runtime/studio_elf_archive.lxs" "$root/android-runtime/studio_elf_archive_select.lxs")
)" > generated.S
elif [[ $profile == elf-cross-link ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-elf-local-link "($(cat "$root/android-runtime/studio_elf_object.lxs" "$root/android-runtime/studio_elf_local_link.lxs" "$root/android-runtime/studio_elf_cross_link.lxs")
)" > generated.S
elif [[ $profile == elf-local-link ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-elf-local-link "($(cat "$root/android-runtime/studio_elf_object.lxs" "$root/android-runtime/studio_elf_local_link.lxs")
)" > generated.S
elif [[ $profile == elf-object-probe ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-elf-object-probe "($(cat "$root/android-runtime/studio_elf_object.lxs" "$root/tests/studio-elf-object-probe.lxs")
)" > generated.S
elif [[ $profile == elf-object ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-elf-object "($(cat "$root/android-runtime/studio_elf_object.lxs")
)" > generated.S
elif [[ $profile == active ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-active-probe "($(cat "$root/android-runtime/studio_workspace_active_probe.lxs")
)" > generated.S
elif [[ $profile == launch-source-owner ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-launch-source-owner         "$(cat -- "$root/android-runtime/studio-launch-source-owner.lxs")" \
        "$(cat -- "$root/android-runtime/studio-launch-request-owner.lxs")" \
        "$(cat -- "$root/android-runtime/studio-launch-boot-owner.lxs")" "$owned_launch_services" > generated.S
elif [[ $profile == scalar-owner-test ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-scalar-owner-test "($(cat "$root/tests/studio-scalar-owner.lxs")
)" > generated.S
elif [[ $profile == scalar-owner ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-scalar-owner "($(cat "$root/android-runtime/studio-scalar-owner.lxs")
)" > generated.S
elif [[ $profile == workspace-enumeration ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-workspace-enumeration "($(cat "$root/android-runtime/studio-workspace-enumeration.lxs")
)" > generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-workspace-read-owner "($(cat "$root/android-runtime/studio-workspace-read-owner.lxs" "$root/android-runtime/native_managed_console_capture.lxs")
)" >> generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-workspace-write-owner "($(cat "$root/android-runtime/studio-workspace-write-owner.lxs")
)" >> generated.S
elif [[ $profile == heap-compiled-safepoint-unit ]]; then
    unit_sources=("$root/android-runtime/native_heap_collect_rooted.lxs" "$root/tests/native-heap-counted-collect-unit.lxs")
    if [[ $safepoint_variant == unwind ]]; then
        unit_sources+=("$root/tests/native-heap-compiled-unwind-unit.lxs")
    elif [[ $safepoint_variant == call ]]; then
        unit_sources+=("$root/tests/native-heap-compiled-call-unit.lxs")
    elif [[ $safepoint_variant == cleanup ]]; then
        unit_sources+=("$root/tests/native-heap-compiled-cleanup-unit.lxs")
    elif [[ $safepoint_variant == source* ]]; then
        if [[ $safepoint_variant == source-retained-boot ]]; then
            awk '/^\(defn / { keep = ($2 ~ /^(session_owner_(environment_bytes|timer_bytes|frames|rows|timer_slot|event_slot|arena|arena_bytes|lock|fd_slot|console_slot|console_gate)|checkpoint_serial_console_current|checkpoint_owner_role|worker_runtime_root_read|bindings_(assign_root|in_range|find_row|scan_frame|scan_scope|lookup)|binding_(address|put|get|faddr|raddr)|storage_(control|store_row_value|value_kind|frame|row|symbol_equal|name_equal)|circular_session_(arena|words)|worker_child_(environment_bytes|frame_count|row_count|frames|rows|arena|header)|worker_services_(bytes|session_bytes|timers_bytes|events_bytes)|worker_program_(slots|text_bytes|arena_bytes|session|service_ledger|console_ranges|console_range_words|checkpoint_scope_slot|checkpoint_batch_slot|record_reuse_table|record_reuse_words|heap_temporary_ledger|heap_collect_context|span|allocate|initialize|timer_slot|event_slot|table_open|table_close|close|open_tables)|worker_mixed_role|worker_console_(session_slot|init_heap_ledger|start_reserved|heap_roots_ledger|heap_roots_admit|scratch_words|slot_kind|dead_slot|run_end|record_unmarked|dead_record_width|fill_ranges|fill_record_runs|publish_runs|scope_record|count_scopes|retired_scopes|scope_population|collection_tables_ok|publish_scope_collection|allocation_ranges|take_slot)|studio_(services_slot|services_storage_ok|services_publish|public_services_attach|worker_program_services)|owned_timer_(magic|rows_end|core_words|disjoint|blank|arena|arena_words|attachable|wall_state_for_capacity)|owned_wall_(words|milliseconds|sample|capture)|trace_env_(words|head_slot)|stack_trace_(frame|enter|leave)|owned_event_(magic|disjoint|live_span|live_bind|arena_words|blank|owner_ok))$/) } keep' \
                "$root"/android-runtime/{studio_session_owner,native_checkpoint_serial_guard,native_checkpoint_console,native_worker_call,runtime-bindings,runtime-bindings-storage,native_circular_cons_calls,native_worker_environment,native_worker_program,native_worker_mixed_retention,native_studio_console_owner,native_studio_live_services,native_owned_virtual_timer,native_owned_wall_clock,native_owned_event,native_stack_trace}.lxs > "$work/retained-boot.lxs"
            unit_sources=("$root/android-runtime/native_heap_collect_rooted.lxs"
                "$root/android-runtime/native_heap_collect_request.lxs" "$work/retained-boot.lxs"
                "$root/tests/native-heap-retained-worker-boot-unit.lxs")
        elif [[ $safepoint_variant == source-direct-collect ]]; then
            awk '/^\(defn / { keep = ($2 ~ /^fixture_source_trace_(enter|leave)$/) } keep' \
                "$root/tests/native-heap-compiled-source-unit.lxs" > "$work/source-trace.lxs"
            awk '/^\(defn / { keep = ($2 ~ /^(session_owner_(environment_bytes|timer_bytes|frames|rows|timer_slot|event_slot|arena|arena_bytes|lock|fd_slot|console_slot|console_gate)|checkpoint_serial_console_current|checkpoint_owner_role|worker_runtime_root_read|bindings_(in_range|find_row|scan_frame|scan_scope|lookup)|binding_(address|get|faddr|raddr)|storage_(control|frame|row|symbol_equal|name_equal))$/) } keep' \
                "$root"/android-runtime/{studio_session_owner,native_checkpoint_serial_guard,native_checkpoint_console,native_worker_call,runtime-bindings,runtime-bindings-storage}.lxs > "$work/collect-owner.lxs"
            unit_sources+=("$work/source-trace.lxs" "$work/collect-owner.lxs"
                "$root/android-runtime/native_heap_collect_request.lxs"
                "$root/tests/native-heap-compiled-direct-collect-unit.lxs"
                "$root/tests/native-heap-collect-request-unit.lxs")
        elif [[ $safepoint_variant == source-mutable || $safepoint_variant == source-guarded ]]; then
            awk '/^\(defn / { keep = ($2 ~ /^fixture_source_trace_(enter|leave)$/) } keep' \
                "$root/tests/native-heap-compiled-source-unit.lxs" > "$work/source-trace.lxs"
            unit_sources+=("$work/source-trace.lxs" "$root/android-runtime/native-cell-record-storage.lxs"
                          "$root/tests/native-heap-compiled-mutable-unit.lxs")
        else
            unit_sources+=("$root/tests/native-heap-compiled-source-unit.lxs")
        fi
        if [[ $safepoint_variant == source-values* || $safepoint_variant == source-mutable || $safepoint_variant == source-guarded ]]; then
            awk '/^\(defn / { keep = ($2 ~ /^(native_require_values|native_read_car|native_read_cdr|native_map_list_size)$/) } keep' \
                "$root/android-runtime/native_callable.lxs" > "$work/values-readers.lxs"
            unit_sources+=("$work/values-readers.lxs")
        fi
    fi
    if [[ $safepoint_variant == call ]]; then
        emit_task=emit-compiled-safepoint-call-unit
    elif [[ $safepoint_variant == cleanup ]]; then
        emit_task=emit-compiled-safepoint-cleanup-unit
    elif [[ $safepoint_variant == source-retained-boot ]]; then
        emit_task=emit-compiled-safepoint-retained-boot-unit
    elif [[ $safepoint_variant == source-direct-collect ]]; then
        emit_task=emit-compiled-safepoint-source-direct-collect-unit
    elif [[ $safepoint_variant == source-mutable || $safepoint_variant == source-guarded ]]; then
        emit_task=emit-compiled-safepoint-source-mutable-unit
    elif [[ $safepoint_variant == source* ]]; then
        emit_task=emit-compiled-safepoint-source-unit
    else
        emit_task=emit-compiled-safepoint-unit
    fi
    "$bootstrap" call-task "$work/compiler.lxs" "$emit_task" \
        "($(cat "$root/native_circular_cons.lxs")
)" \
        "($(cat "$root"/android-runtime/native_timer_event_layout.lxs "$root"/android-runtime/native_heap_{mark,roots,temporary_ledger}.lxs)
)" \
        "($(cat "$root/android-runtime/native_studio_console_owner.lxs")
)" \
        "($(cat "${unit_sources[@]}")
)" \
        "$safepoint_variant" > generated.S
elif [[ $profile == heap-counted-collect-unit ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-counted-collect \
        "($(cat "$root/native_circular_cons.lxs")
)" \
        "($(cat "$root"/android-runtime/native_timer_event_layout.lxs "$root"/android-runtime/native_heap_{mark,roots,temporary_ledger}.lxs)
)" \
        "($(cat "$root/android-runtime/native_studio_console_owner.lxs")
)" \
        "($(cat "$root/android-runtime/native_heap_collect_rooted.lxs" "$root/tests/native-heap-counted-collect-unit.lxs")
)" > generated.S
elif [[ $profile == heap-live-test ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-heap-live-test "($(cat "$root/native_circular_cons.lxs")
)" "($(cat "$root"/android-runtime/native_timer_event_layout.lxs "$root"/android-runtime/native_heap_{mark,roots,temporary_ledger}.lxs "$root/tests/native-heap-live-owner-fixture.lxs")
)" > generated.S
elif [[ $profile == heap-worker-layout-test ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-heap-worker-layout-test "($(cat "$root"/android-runtime/native_worker_{environment,program,mixed_retention}.lxs "$root/android-runtime/native_studio_console_owner.lxs")
)" "($(cat "$root/android-runtime/native_heap_temporary_ledger.lxs")
)" "($(cat "$root/tests/native-heap-worker-layout-fixture.lxs")
)" > generated.S
elif [[ $profile == heap-console-scope-test ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-heap-console-scope-test "($(cat "$root"/android-runtime/native_worker_{environment,program,mixed_retention}.lxs "$root/android-runtime/native_studio_console_owner.lxs" "$root/android-runtime/native_circular_cons_calls.lxs" "$root/native_circular_cons.lxs")
)" "($(cat "$root/android-runtime/native_heap_temporary_ledger.lxs")
)" "($(cat "$root/tests/native-heap-console-scope-fixture.lxs")
)" > generated.S
elif [[ $profile == heap-test ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-heap-roots-test "($(cat "$root/native_circular_cons.lxs")
)" "($(cat "$root"/android-runtime/native_timer_event_layout.lxs "$root"/android-runtime/native_heap_{mark,roots}.lxs "$root/tests/native-heap-roots-fixture.lxs")
)" > generated.S
elif [[ $profile == heap-sparse-test ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-heap-sparse-test "($(cat "$root/native_circular_cons.lxs")
)" "($(cat "$root"/android-runtime/native_heap_{mark,sparse_mark}.lxs)
)" > generated.S
else
    "$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/android-runtime/studio-source-reader.lxs" "$root/android-runtime/studio-memory-policy.lxs" "$root/../../lib/laxon-strings.lxs" "$root/../../lib/laxon-numbers.lxs")
)" "($(cat "$root/android-runtime/studio-memory-owner.lxs")
)" > generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-completion-spans "($(cat "$root/android-runtime/studio-completion-spans.lxs")
)" >> generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-native-decimal-reader "($(cat "$root/android-runtime/native-decimal-reader.lxs")
)" >> generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-layout-adaptive-count "($(cat "$root/android-runtime/studio-layout-adaptive-count.lxs")
)" >> generated.S
fi
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
