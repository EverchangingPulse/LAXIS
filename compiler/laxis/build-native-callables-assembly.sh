#!/usr/bin/env bash
# Offline-only compiler invocation; the resulting reader has no C++ dependency.
set -euo pipefail
profile=default
case ${1:-} in
    --sparse-backing) profile=sparse; shift ;;
    --sparse-fixture) profile=fixture; shift ;;
    --retained-worker-fixture) profile=retained; shift ;;
    --studio-reserve) profile=reserve; shift ;;
    --studio-sparse-boxes) profile=boxes; shift ;;
    --studio-random) profile=studio-random; shift ;;
    --studio-random-unit) profile=studio-random-unit; shift ;;
    --standalone-graph) profile=standalone-graph; shift ;;
    --project-named-currentness-probe) profile=project-named-currentness; shift ;;
    --debug-compile-boxed-close-latch) profile=debug-compile-boxed-close-latch; shift ;;
    --debug-compile-boxed-close-latch-probe) profile=debug-compile-boxed-close-latch-probe; shift ;;
    --debug-compile-boxed-bridge-data) profile=debug-compile-boxed-bridge-data; shift ;;
    --debug-compile-boxed-bridge-probe) profile=debug-compile-boxed-bridge-probe; shift ;;
    --debug-compile-boxed-poll-probe) profile=debug-compile-boxed-poll-probe; shift ;;
    --debug-studio-canonical-freeze) profile=debug-studio-canonical-freeze; shift ;;
    --debug-studio-canonical-fixture) profile=debug-studio-canonical-fixture; shift ;;
    --debug-studio-canonical-native-probe) profile=debug-studio-canonical-native-probe; shift ;;

esac
if (( $# != 2 )); then echo "Usage: $0 [--project-named-currentness-probe|--sparse-backing|--sparse-fixture|--retained-worker-fixture|--studio-reserve|--studio-sparse-boxes|--studio-random|--studio-random-unit|--standalone-graph|--debug-compile-boxed-bridge-data|--debug-compile-boxed-bridge-probe|--debug-compile-boxed-poll-probe|--debug-compile-boxed-close-latch|--debug-compile-boxed-close-latch-probe|--debug-studio-canonical-freeze|--debug-studio-canonical-fixture|--debug-studio-canonical-native-probe] LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2; exit 2; fi
bootstrap=$(realpath "$1")
out=$(realpath -m "$2")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
standalone_reader_sources() {
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
}

if [[ $profile == standalone-graph ]]; then
    {
        standalone_reader_sources
        cat -- "$managed/arm64-graph-runtime-emitter.lxs"
    } > compiler.lxs
    "$bootstrap" call-task compiler.lxs emit-standalone-graph-runtime "$root" > graph.S
    test -s graph.S
    awk '/^[.]global laxis_reader_/ {
        if ($2 ~ /^laxis_reader_graph_session_(make|add_vertex|add_edge|neighbors)$/) {
            print; print ".hidden " $2
        } else print ".local " $2
        next
    } { print }' graph.S > "$out"
    exit 0
fi

if [[ $profile == project-named-currentness ]]; then
    {
        standalone_reader_sources
        cat -- "$managed/arm64-worker-reservation-abi.lxs" \
            "$root/tests/native-project-named-currentness-emitter.lxs"
    } > compiler.lxs
    runtime="$root/android-runtime"
    {
        # The selected joint layout owns session_owner_bytes.
        cat -- "$runtime"/studio_session_{joint_run,owner}.lxs \
            "$runtime"/studio-launch-request-owner.lxs \
            "$runtime"/native_project_compiler_{retained,controller,pair,transfer}.lxs \
            "$runtime"/native_project_named_{stage,lease,run}.lxs \
            "$root/tests/native-project-compiler-retained-unit.lxs" \
            "$root/tests/native-project-named-currentness-unit.lxs"
    } > forms.lxs
    "$bootstrap" call-task compiler.lxs emit-named-currentness "($(cat forms.lxs)
)" > probe.S
    test -s probe.S
    cat probe.S > "$out"
    exit 0
fi

if [[ $profile == debug-studio-canonical-freeze || $profile == debug-studio-canonical-fixture ||
      $profile == debug-studio-canonical-native-probe ]]; then
    {
        standalone_reader_sources
        cat -- "$managed/arm64-debug-compile-boxed-bridge-emitter.lxs"
        cat -- "$root/standalone-proof/debug-studio-canonical-emitter.lxs"
    } > compiler.lxs
    if [[ $profile == debug-studio-canonical-freeze ]]; then
        sources=("$root/standalone-proof/debug-studio-canonical-freeze.lxs")
        entry=emit-debug-studio-canonical-freeze
    else
        sources=("$root/android-runtime/native_debug_compile_boxed_bridge.lxs"
                 "$root/standalone-proof/debug-studio-canonical-fixture.lxs")
        entry=emit-debug-studio-canonical-fixture
        if [[ $profile == debug-studio-canonical-native-probe ]]; then
            sources+=("$root/standalone-proof/debug-studio-canonical-native-probe.lxs")
            entry=emit-debug-studio-canonical-native-probe
        fi
    fi
    "$bootstrap" call-task "$work/compiler.lxs" "$entry" "($(cat "${sources[@]}")
)" > generated.S
    test -s generated.S
    if [[ $profile == debug-studio-canonical-freeze ]]; then
        cp generated.S "$out"
    else
        sed -E '/^\.global laxis_reader_debug_(compile_boxed_(open|submit|stop|close|poll)|studio_fixture_boxed_copy)$/ {p;s/^\.global /.hidden /;b;};
            s/^\.global (laxis_reader_)/.hidden \1/' generated.S > "$out"
    fi
    exit 0
fi

if [[ $profile == debug-compile-boxed-close-latch* ]]; then
    {
        standalone_reader_sources
        cat -- "$managed/arm64-debug-compile-boxed-close-latch-emitter.lxs"
    } > compiler.lxs
    cp "$root/android-runtime/native_debug_compile_boxed_close_latch.lxs" latch.lxs
    entry=emit-debug-boxed-close-latch
    if [[ $profile == debug-compile-boxed-close-latch-probe ]]; then
        cat "$root/standalone-proof/debug-compile-boxed-close-latch-probe.lxs" >> latch.lxs
        entry=emit-debug-boxed-close-latch-probe
    fi
    "$bootstrap" call-task "$work/compiler.lxs" "$entry"         "($(cat "$root/android-runtime/native_debug_compile_boxed_bridge.lxs")
)" "($(cat latch.lxs)
)" > generated.S
    test -s generated.S
    sed -E '/^\.global laxis_reader_debug_compile_boxed_(open_deferred|submit_deferred|request_close)$/ {p;s/^\.global /.hidden /;b;};
        s/^\.global (laxis_reader_)/.hidden \1/' generated.S > "$out"
    exit 0
fi

if [[ $profile == debug-compile-boxed-bridge-data || $profile == debug-compile-boxed-bridge-probe ||
      $profile == debug-compile-boxed-poll-probe ]]; then
    {
        standalone_reader_sources
        cat -- "$managed/arm64-debug-compile-boxed-bridge-emitter.lxs"
    } > compiler.lxs
    cp "$root/android-runtime/native_debug_compile_boxed_bridge.lxs" bridge.lxs
    entry=emit-debug-compile-boxed-bridge
    if [[ $profile == debug-compile-boxed-bridge-probe ]]; then
        cat "$root/standalone-proof/debug-compile-boxed-bridge-probe.lxs" >> bridge.lxs
        entry=emit-debug-compile-boxed-bridge-probe
    elif [[ $profile == debug-compile-boxed-poll-probe ]]; then
        cat "$root/standalone-proof/debug-compile-boxed-poll-probe.lxs" >> bridge.lxs
        entry=emit-debug-compile-boxed-poll-probe
    fi
    "$bootstrap" call-task "$work/compiler.lxs" "$entry" "($(cat bridge.lxs)
)" > generated.S
    test -s generated.S
    sed -E '/^\.global laxis_reader_debug_compile_boxed_(open|submit|stop|close|poll)$/ {p;s/^\.global /.hidden /;b;};
        s/^\.global (laxis_reader_)/.hidden \1/' generated.S > "$out"
    exit 0
fi

if [[ $profile == studio-random || $profile == studio-random-unit ]]; then
    {
        standalone_reader_sources
        cat -- "$managed"/arm64-native-{random-scalar,random-stream,random-bounded,bigint-random,studio-random-owner}-emitter.lxs
    } > compiler.lxs
    "$bootstrap" call-task "$work/compiler.lxs" arm64-emit-studio-random-owner         "($(cat "$root/android-runtime/native_bigint_random.lxs")
)" "$profile" > generated.S
    test -s generated.S
    sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
    exit 0
fi

if [[ $profile == retained ]]; then
    {
        standalone_reader_sources
        cat -- "$managed/arm64-worker-reservation-abi.lxs" "$root/tests/native-worker-retained-fixture-driver.lxs" \
            "$root/tests/native-worker-cleanup-fixture-driver.lxs" "$managed/arm64-worker-cleanup-pump-abi.lxs" \
            "$root/tests/native-worker-cleanup-pump-fixture-driver.lxs" \
            "$root/tests/native-stock-worker-disposal-fixture-driver.lxs" \
            "$root/tests/native-worker-cleanup-admission-fixture-driver.lxs"
    } > compiler.lxs
    runtime="$root/android-runtime"
    "$bootstrap" call-task "$work/compiler.lxs" emit-retained-fixture \
        "($(cat "$runtime/native_worker_coordinator.lxs" "$runtime/native_worker_transport.lxs")
)" "($(cat "$runtime/native_worker_environment.lxs")
)" "($(cat "$runtime/native_worker_batch.lxs")
)" "($(cat "$runtime/studio_sparse_owner_storage.lxs" "$runtime/studio_sparse_queue_ranges.lxs")
)" "($(cat "$runtime/studio_sparse_queue_boxes.lxs")
)" "($(cat "$runtime/studio_sparse_live_owner.lxs")
)" "($(cat "$runtime/native_worker_retained_row.lxs" "$root/tests/native-worker-retained-row.lxs")
)" "($(cat "$runtime/native_worker_reservation.lxs" "$root/tests/native-worker-reservation.lxs")
)" > generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-cleanup-fixture \
        "($(cat "$runtime/native_worker_cleanup_handoff.lxs" "$root/tests/native-worker-cleanup-handoff.lxs")
)" >> generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-cleanup-pump-fixture \
        "($(cat "$runtime/native_worker_cleanup_pump.lxs" "$root/tests/native-worker-cleanup-pump.lxs")
)" >> generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-stock-worker-disposal-fixture \
        "($(cat "$runtime/native_worker_environment.lxs")
)" "($(cat "$runtime/native_worker_call.lxs")
)" "($(cat "$runtime/native_worker_batch.lxs")
)" "($(cat "$runtime/native_worker_result.lxs")
)" "($(cat "$root/tests/native-stock-worker-disposal.lxs")
)" >> generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-cleanup-admission-fixture \
        "($(cat "$runtime/native_worker_cleanup_admission.lxs" "$runtime/native_worker_cleanup_pool.lxs" "$root/tests/native-worker-cleanup-admission.lxs" "$root/tests/native-worker-cleanup-pool.lxs")
)" >> generated.S
    test -s generated.S
    sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
    exit 0
fi

{
    standalone_reader_sources
    if [[ $profile != default ]]; then
        cat <<'LXS'
(defn sparse-platform-imports (profile)
    (if (eq? profile "fixture")
        '((sparse_map 6 "laxis_test_sparse_mmap") (sparse_unmap 2 "laxis_test_sparse_munmap")
          (sparse_test_map_fail 0 "laxis_test_sparse_map_fail")
          (sparse_test_unmap_fail 0 "laxis_test_sparse_unmap_fail")
          (sparse_test_resident 2 "laxis_test_sparse_resident")
          (sparse_test_unmapped 1 "laxis_test_sparse_unmapped")
          (studio_owner_map 6 "laxis_test_sparse_mmap")
          (studio_owner_unmap 2 "laxis_test_sparse_munmap")
          (sparse_test_fail_releases 1 "laxis_test_sparse_fail_releases")
          (studio_range_discard 3 "laxis_test_studio_discard")
          (studio_test_fail_discard 0 "laxis_test_fail_discard")
          (studio_box_test_arena_init 4 "laxis_app_arena_init")
          (studio_box_test_scalar 3 "laxis_arena_scalar"))
        (if (if (eq? profile "reserve") true (eq? profile "boxes"))
            '((studio_owner_map 6 "mmap") (studio_owner_unmap 2 "munmap")
              (studio_range_discard 3 "madvise"))
            '((sparse_map 6 "mmap") (sparse_unmap 2 "munmap")))))

(defn emit (src profile)
    (list true (arm64-standalone-reader-unit (read src)
        (append '((native_buffer_capability 0 "")
                  (sparse_load 2 "laxis_native_arena_load_word_at")
                  (sparse_store 3 "laxis_native_arena_store_word_at"))
            (sparse-platform-imports profile)))))
LXS
    else
    cat "$root/android-runtime/bounded-queue-literals.lxs"; printf '\n'
    echo '(defn emit-core (src) (list true (arm64-standalone-reader-unit (read src) (quote ((native_installed 1 "laxis_native_installed") (native_pristine 1 "laxis_native_pristine") (native_store 3 "laxis_native_store_catalogue") (native_descriptor_arity 2 "laxis_native_descriptor_arity") (native_arity 2 "laxis_native_arity") (native_arena 1 "laxis_native_arena") (native_arg_kind 3 "laxis_native_arg_kind") (native_dispatch 4 "laxis_native_dispatch") (native_closure_arity 2 "laxis_native_closure_arity") (native_closure_dispatch 4 "laxis_native_closure_dispatch") (native_slot_new 2 "laxis_native_slot_new") (native_slot_index 2 "laxis_native_slot_index") (native_kind 2 "laxis_arena_kind") (native_bool_payload 2 "laxis_arena_scalar_payload") (native_car 2 "laxis_arena_car") (native_cdr 2 "laxis_arena_cdr") (native_pair 3 "laxis_native_startup_pair") (native_condition_new 2 "laxis_native_condition_slot_new") (native_signal 2 "laxis_reader_native_signal") (native_signal_expected_condition 1 "laxis_reader_native_signal_expected_condition") (native_condition_expected_symbol 1 "laxis_reader_native_condition_expected_symbol") (native_condition_payload_failure 2 "laxis_reader_native_condition_payload_failure") (native_condition_fields 2 "laxis_native_condition_slot_fields") (native_box_bool 2 "laxis_native_startup_bool") (native_box_word 2 "laxis_native_box_i64") (native_text_eq 3 "laxis_native_text_equal") (native_text_search 4 "laxis_native_text_search") (native_text_find_offset 3 "laxis_native_text_find") (native_text_size 2 "laxis_native_text_size") (native_text_next_lf 3 "laxis_native_text_next_lf") (native_text_byte 3 "laxis_native_text_byte") (native_text_copy_slice 4 "laxis_native_text_copy_slice") (native_line_buffer 1 "laxis_native_line_buffer") (native_line_store 3 "laxis_native_line_store") (native_line_finish 3 "laxis_native_line_finish") (native_line_words 2 "laxis_native_line_words") (native_line_load 3 "laxis_native_line_load") (native_f64_eq 2 "laxis_native_f64_eq") (native_scoped_symbol_equal 3 "laxis_reader_native_scoped_symbol_equal") (native_word_float_eq 2 "laxis_native_word_float_eq") (native_mixed_numeric_condition 1 "laxis_native_mixed_numeric_condition") (native_float_order 4 "laxis_native_float_order") (native_word_div10 1 "laxis_native_word_div10") (native_text_sink_new 0 "laxis_native_text_sink_new") (native_text_sink_byte 2 "laxis_native_text_sink_byte") (native_queue_count 2 "laxis_reader_ring_storage_count") (native_sparse_queue_observe 2 "laxis_native_sparse_queue_observe") (native_text_sink_value 4 "laxis_native_text_sink_value") (native_bigint_datum_write 3 "laxis_native_bigint_datum_write") (native_float_datum_write 3 "laxis_native_float_datum_write") (native_text_sink_done 3 "laxis_native_text_sink_done") (native_text_arg 2 "laxis_native_text_arg") (native_map_unary_call 3 "laxis_native_map_unary_call") (native_reduce_call 5 "laxis_native_reduce_call") (native_map_store 3 "laxis_native_map_store") (native_map_storage 4 "laxis_native_map_storage") (native_filter_storage 4 "laxis_native_filter_storage") (native_append_storage 4 "laxis_native_append_storage") (native_add_real 6 "laxis_native_add_real") (native_big_equal 3 "laxis_native_bigint_equal") (native_big_width 2 "laxis_native_bigint_width") (native_big_byte 3 "laxis_native_bigint_byte") (native_word_byte 3 "laxis_native_word_byte") (native_big_buffer 1 "laxis_native_bigint_buffer") (native_big_store 3 "laxis_native_bigint_store") (native_big_load 2 "laxis_native_bigint_load") (native_big_release 2 "laxis_native_bigint_release") (native_big_box 3 "laxis_native_box_bigint") (record_room 2 "laxis_native_record_room") (record_meta 3 "laxis_native_record_meta") (record_allocate 4 "laxis_native_record_allocate") (record_try_reuse 4 "laxis_native_record_try_reuse") (record_class_allocate 4 "laxis_native_class_allocate") (record_args_tail 1 "laxis_native_record_args_tail") (record_read 3 "laxis_native_record_read") (record_write 4 "laxis_native_record_write") (dictionary_find_slot 3 "laxis_reader_dictionary_find_slot") (dictionary_read 4 "laxis_native_dictionary_read"))))))'
    cat -- "$managed/arm64-native-syntax-map-emitter.lxs"
    cat <<'LXS'
(defn emit-sparse-observer ()
    ; Pure optional ABI: without the verified owner hook report absent.
    (text+
        ".text\n.p2align 2\n.weak laxis_reader_studio_sparse_observe_queue\n"
        ".global laxis_native_sparse_queue_observe\n.hidden laxis_native_sparse_queue_observe\n"
        ".type laxis_native_sparse_queue_observe,%function\n"
        "laxis_native_sparse_queue_observe:\n"
        "    adrp x9, :got:laxis_reader_studio_sparse_observe_queue\n"
        "    ldr x9, [x9, :got_lo12:laxis_reader_studio_sparse_observe_queue]\n"
        "    cbz x9, 1f\n    br x9\n1:\n    mov x0, #-52\n    ret\n"
        ".size laxis_native_sparse_queue_observe, .-laxis_native_sparse_queue_observe\n"))
(defn emit-record-reuse-hook ()
    (text+
        ".text\n.p2align 2\n.weak laxis_reader_worker_console_record_reuse\n"
        ".global laxis_native_record_try_reuse\n.hidden laxis_native_record_try_reuse\n"
        ".type laxis_native_record_try_reuse,%function\nlaxis_native_record_try_reuse:\n"
        "    adrp x9, :got:laxis_reader_worker_console_record_reuse\n"
        "    ldr x9, [x9, :got_lo12:laxis_reader_worker_console_record_reuse]\n"
        "    cbz x9, 1f\n    br x9\n1:\n    mov x0, #0\n    ret\n"
        ".size laxis_native_record_try_reuse, .-laxis_native_record_try_reuse\n"))
(defn emit (src product utf8 dictionary trace syntax handlers origins forwarding codepoints indexed array-list bounded-queue)
    (list true (text+ (emit-record-reuse-hook) (emit-sparse-observer) (emit-syntax-map-abi) (at (emit-core src) 1)
        (arm64-standalone-reader-unit (read utf8)
            '((native_text_sink_byte 2 "laxis_native_text_sink_byte")))
        (arm64-standalone-reader-unit (read codepoints)
            '((native_arena 1 "laxis_native_arena")
              (native_value_kind 2 "laxis_arena_kind")
              (native_scalar_payload 2 "laxis_arena_scalar_payload")
              (native_box_word 2 "laxis_native_box_i64")
              (native_box_bool 2 "laxis_native_startup_bool")
              (native_text_byte 3 "laxis_native_text_byte")
              (native_text_size 2 "laxis_native_text_size")
              (native_text_copy_slice 4 "laxis_native_text_copy_slice")))
        (arm64-standalone-reader-unit (read indexed)
            '((native_arena 1 "laxis_native_arena")
              (native_kind 2 "laxis_arena_kind")
              (native_word 2 "laxis_arena_scalar_payload")
              (native_car 2 "laxis_arena_car")
              (native_cdr 2 "laxis_arena_cdr")
              (native_pair 3 "laxis_native_startup_pair")
              (native_box_word 2 "laxis_native_box_i64")
              (native_box_bool 2 "laxis_native_startup_bool")
              (native_list_size 3 "laxis_reader_native_map_list_size")
              (immutable_budget 4 "laxis_reader_dictionary_data_budget")
              (indexed_store 3 "laxis_native_map_store")
              (indexed_arg 2 "laxis_native_text_arg")
              (indexed_buffer 1 "laxis_native_indexed_buffer")
              (indexed_finish 5 "laxis_native_indexed_finish")
              (indexed_size 3 "laxis_native_indexed_size")
              (indexed_read 4 "laxis_native_indexed_read")
              (indexed_copy_replace 5 "laxis_native_indexed_copy_replace")))
        (arm64-standalone-reader-unit (read array-list)
            '((native_arena 1 "laxis_native_arena")
              (arena_kind 2 "laxis_arena_kind")
              (arena_word 2 "laxis_arena_scalar_payload")
              (make_pair 3 "laxis_native_startup_pair")
              (box_word 2 "laxis_native_box_i64")
              (box_bool 2 "laxis_native_startup_bool")
              (box_unit 1 "laxis_native_box_unit")
              (native_list_size 3 "laxis_reader_native_map_list_size")
              (immutable_budget 4 "laxis_reader_dictionary_data_budget")
              (indexed_values_fill 6 "laxis_reader_indexed_values_fill")
              (indexed_list_fill 5 "laxis_reader_indexed_list_fill")
              (index_position 3 "laxis_reader_indexed_checked_index")
              (indexed_buffer 1 "laxis_native_indexed_buffer")
              (buffer_finish 4 "laxis_native_array_list_finish")
              (buffer_meta 3 "laxis_native_array_list_meta")
              (buffer_get 3 "laxis_native_array_list_get")
              (buffer_put 4 "laxis_native_array_list_put")
              (buffer_count 3 "laxis_native_array_list_count")
              (buffer_grow 3 "laxis_native_array_list_grow")))
        (arm64-standalone-reader-unit (read bounded-queue)
            '((native_arena 1 "laxis_native_arena")
              (arena_kind 2 "laxis_arena_kind")
              (arena_word 2 "laxis_arena_scalar_payload")
              (box_bool 2 "laxis_native_startup_bool")
              (immutable_budget 4 "laxis_reader_dictionary_data_budget")
              (binding_control 2 "laxis_binding_control")
              (ring_load 2 "laxis_native_arena_load_word_at")
              (ring_store 3 "laxis_native_arena_store_word_at")
              (queue_fault_type 1 "laxis_bounded_queue_fault_type")
              (queue_fault_text 2 "laxis_bounded_queue_fault_text")
              (queue_raise 3 "laxis_reader_native_raise_error_value")))
        (bounded-queue-literal-assembly)
        (arm64-standalone-reader-unit (read forwarding)
            '((native_arena 1 "laxis_native_arena")
              (native_car 2 "laxis_arena_car")
              (native_cdr 2 "laxis_arena_cdr")
              (native_box_bool 2 "laxis_native_startup_bool")
              (native_get_argument 2 "laxis_native_text_arg")
              (native_store_argument 3 "laxis_native_map_store")
              (native_map_list_size 3 "laxis_reader_native_map_list_size")
              (native_callable_arity 2 "laxis_reader_native_callable_arity")
              (native_call 5 "laxis_native_call")
              (native_map_cons_results 4 "laxis_reader_native_map_cons_results")
              (native_map_zip_storage 5 "laxis_native_map_zip_storage")
              (native_map_partial_storage 7 "laxis_native_map_partial_storage")
              (native_kind 2 "laxis_arena_kind")
              (map_indexed_size 3 "laxis_reader_indexed_checked_size")
              (map_indexed_read 4 "laxis_native_indexed_read")
              (map_indexed_values 4 "laxis_reader_indexed_values")))
        (arm64-standalone-reader-unit (read origins)
            '((native_arena 1 "laxis_native_arena")
              (native_kind 2 "laxis_arena_kind")
              (native_pair 3 "laxis_native_startup_pair")
              (native_word 2 "laxis_arena_scalar_payload")
              (native_box_word 2 "laxis_native_box_i64")
              (native_box_bool 2 "laxis_native_startup_bool")
              (native_text_size 2 "laxis_native_text_size")
              (native_text_byte 3 "laxis_native_text_byte")
              (empty_text 1 "laxis_native_empty_syntax_text")
              (native_car 2 "laxis_arena_car")
              (native_cdr 2 "laxis_arena_cdr")
              (native_reverse_tail 4 "laxis_reader_native_reverse_tail")
              (syntax_map_load 2 "laxis_native_text_arg")
              (syntax_map_store 3 "laxis_native_map_store")
              (syntax_map_pair_label 2 "laxis_native_syntax_map_pair_label")
              (syntax_pair_label_bytes 0 "laxis_syntax_pair_label_bytes")
              (syntax_intern_label 3 "laxis_native_intern_build_symbol")
              (syntax_map_top 2 "laxis_native_syntax_map")
              (pair_origin 2 "laxis_native_pair_origin")
              (pair_with_origin 3 "laxis_native_pair_with_origin")))
        (arm64-standalone-reader-unit (read handlers)
            '((native_arena 1 "laxis_native_arena")
              (native_kind 2 "laxis_arena_kind")
              (native_car 2 "laxis_arena_car")
              (native_cdr 2 "laxis_arena_cdr")
              (native_callable_arity 2 "laxis_reader_native_callable_arity")
              (native_call_one 3 "laxis_native_map_unary_call")
              (native_condition_capture_trace 3 "laxis_reader_native_condition_capture_trace")
              (native_handler_matches 3 "laxis_native_handler_matches")
              (native_handlers_previous 1 "laxis_native_handlers_previous")
              (native_handlers_current 1 "laxis_native_handlers_current")
              (native_handlers_bindings 1 "laxis_native_handlers_bindings")
              (native_handlers_publish 2 "laxis_native_handlers_publish")
              (native_condition_make_raw 5 "laxis_reader_native_condition_make_raw")
              (native_condition_raise 2 "laxis_reader_native_condition_raise")
              (signal_runtime_error_type 1 ".Lsignal_runtime_error_type")
              (signal_expected_condition_text 1 ".Lsignal_expected_condition_text")
              (error_expected_text 1 ".Lerror_expected_text")
              (constructor_type_error_type 1 ".Lconstructor_type_error_type")
              (constructor_expected_symbol_text 1 ".Lconstructor_expected_symbol_text")
              (constructor_bad_cause_text 1 ".Lconstructor_bad_cause_text")))
        ".text\n"
        (bounded-queue-literal ".Lsignal_runtime_error_type" ":runtime-error"
            "laxis_native_intern_build_symbol")
        (bounded-queue-literal ".Lsignal_expected_condition_text" "expected condition"
            "laxis_native_startup_literal_text")
        (bounded-queue-literal ".Lerror_expected_text" "expected text"
            "laxis_native_startup_literal_text")
        (bounded-queue-literal ".Lconstructor_type_error_type" ":type-error"
            "laxis_native_intern_build_symbol")
        (bounded-queue-literal ".Lconstructor_expected_symbol_text" "expected symbol"
            "laxis_native_startup_literal_text")
        (bounded-queue-literal ".Lconstructor_bad_cause_text" "expected condition or nil cause"
            "laxis_native_startup_literal_text")
        (arm64-standalone-reader-unit (read syntax)
            '((native_arena 1 "laxis_native_arena")
              (native_kind 2 "laxis_arena_kind")
              (native_car 2 "laxis_arena_car")
              (native_cdr 2 "laxis_arena_cdr")
              (native_pair 3 "laxis_native_startup_pair")
              (native_box_bool 2 "laxis_native_startup_bool")
              (symbol_scope_data 2 "laxis_native_symbol_scope_data")
              (symbol_scope_clone 3 "laxis_native_symbol_scope_clone")
              (symbol_hygiene_prefix 2 "laxis_native_symbol_hygiene_prefix")
              (scope_owner 2 "laxis_native_syntax_scope_owner")
              (scope_allocate 2 "laxis_native_syntax_scope_allocate")
              (gensym_serial 1 "laxis_native_gensym_serial")
              (gensym_store 2 "laxis_native_gensym_store")
              (gensym_box 2 "laxis_native_gensym_box")))
        (arm64-standalone-reader-unit (read trace)
            '((native_arena 1 "laxis_native_arena")
              (native_kind 2 "laxis_arena_kind")
              (native_signal_expected_condition 1 "laxis_reader_native_signal_expected_condition")
              (native_pair 3 "laxis_native_startup_pair")
              (native_box_word 2 "laxis_native_box_i64")
              (native_condition_from_status 2 "laxis_reader_native_condition_from_status")
              (native_condition_field 3 "laxis_reader_native_condition_field")
              (native_condition_make 5 "laxis_reader_native_condition_make")
              (trace_load 2 "laxis_native_condition_trace_load")
              (trace_save 3 "laxis_native_condition_trace_save")
              (trace_current 1 "laxis_native_trace_current")
              (trace_previous 1 "laxis_native_trace_previous")
              (trace_name 2 "laxis_native_trace_name")
              (trace_label 2 "laxis_native_trace_label")))
        (arm64-standalone-reader-unit (read dictionary)
            '((native_arena 1 "laxis_native_arena")
              (native_kind 2 "laxis_arena_kind")
              (native_car 2 "laxis_arena_car")
              (native_cdr 2 "laxis_arena_cdr")
              (native_pair 3 "laxis_native_startup_pair")
              (native_bool_payload 2 "laxis_arena_scalar_payload")
              (native_box_bool 2 "laxis_native_startup_bool")
              (native_text_eq 3 "laxis_native_text_equal")
              (native_text_size 2 "laxis_native_text_size")
              (native_text_byte 3 "laxis_native_text_byte")
              (native_text_arg 2 "laxis_native_text_arg")
              (native_word_byte 3 "laxis_native_word_byte")
              (native_map_list_size 3 "laxis_reader_native_map_list_size")
              (dictionary_buffer 1 "laxis_native_dictionary_buffer")
              (dictionary_store 4 "laxis_native_dictionary_store")
              (dictionary_scratch_key 2 "laxis_native_dictionary_scratch_key")
              (dictionary_finish 4 "laxis_native_dictionary_finish")
              (dictionary_capacity 2 "laxis_native_dictionary_capacity")
              (dictionary_read 4 "laxis_native_dictionary_read")
              (symbol_scope_data 2 "laxis_native_symbol_scope_data")))
        (arm64-standalone-reader-unit (read product)
            '((native_arena 1 "laxis_native_arena")
              (native_kind 2 "laxis_arena_kind")
              (native_bool_payload 2 "laxis_arena_scalar_payload")
              (native_box_word 2 "laxis_native_box_i64")
              (native_add_supported 1 "laxis_reader_native_add_supported")
              (native_big_digit 4 "laxis_reader_native_big_digit")
              (native_big_normal_width 2 "laxis_reader_native_big_normal_width")
              (native_big_width 2 "laxis_native_bigint_width")
              (native_big_buffer 1 "laxis_native_bigint_buffer")
              (native_big_store 3 "laxis_native_bigint_store")
              (native_big_load 2 "laxis_native_bigint_load")
              (native_big_release 2 "laxis_native_bigint_release")
              (native_big_box 3 "laxis_native_box_bigint")
              (native_word_byte 3 "laxis_native_word_byte")
              (native_box_bool 2 "laxis_native_startup_bool")
              (native_less_raw 5 "laxis_reader_native_less_raw")
              (native_mixed_numeric_condition 1 "laxis_native_mixed_numeric_condition")
              (native_bigint_constructor_condition 2 "laxis_native_bigint_constructor_condition")
              (native_condition_make 5 "laxis_reader_native_condition_make")
              (native_condition_raise 2 "laxis_reader_native_condition_raise")
              (native_error_expected_text 1 "laxis_reader_native_error_expected_text")
              (native_cdr 2 "laxis_arena_cdr")
              (native_mul_real 5 "laxis_native_mul_real")
              (native_div_real 6 "laxis_native_div_real")
              (native_numeric_condition 2 "laxis_native_numeric_condition")
              (native_text_size 2 "laxis_native_text_size")
              (native_text_byte 3 "laxis_native_text_byte"))))))
LXS
    fi
    if [[ $profile == default ]]; then
        cat -- "$managed/arm64-native-text-storage-emitter.lxs" "$managed/arm64-native-gensym-emitter.lxs" "$managed/arm64-native-condition-storage-emitter.lxs" "$managed/arm64-native-condition-primitive-emitter.lxs" "$managed/arm64-native-startup-storage-emitter.lxs" "$managed/arm64-native-trace-storage-emitter.lxs" "$managed/arm64-native-scalar-cache-emitter.lxs" "$managed/arm64-native-float-storage-emitter.lxs" "$managed/arm64-native-line-storage-emitter.lxs" "$managed/arm64-native-text-writer-emitter.lxs" "$managed/arm64-native-indexed-storage-emitter.lxs" "$managed/arm64-native-wide-real-add-emitter.lxs" "$managed/arm64-native-array-list-storage-emitter.lxs" "$managed/arm64-native-bigint-storage-emitter.lxs" "$managed/arm64-native-cell-record-storage-emitter.lxs" "$managed/arm64-native-source-symbol-storage-emitter.lxs" "$managed/arm64-native-catalogue-storage-emitter.lxs" "$managed/arm64-native-higher-order-storage-emitter.lxs" "$managed/arm64-native-literal-cache-storage-emitter.lxs" "$managed/arm64-native-closure-storage-emitter.lxs" "$managed/arm64-studio-primitive-owner-emitter.lxs" "$managed/arm64-studio-collection-call-adapters.lxs" "$managed/arm64-studio-workspace-path-emitter.lxs" "$managed/arm64-native-list-dictionary-emitter.lxs"
        cat <<'LXS'
(defn dictionary-storage-abi (name stack keep)
    (text+ ".global laxis_native_dictionary_" name "\n.hidden laxis_native_dictionary_" name
           "\n.type laxis_native_dictionary_" name ",%function\nlaxis_native_dictionary_" name ":\n"
           "    str x30, [sp, #-" stack "]!\n"
           (if keep "    stp x2, x3, [sp, #16]\n" "")
           "    bl laxis_arena_dictionary_view\n"
           (if keep "    ldp x2, x3, [sp, #16]\n" "")
           "    ldr x30, [sp], #" stack "\n    b laxis_reader_dictionary_storage_" name "\n"
           ".size laxis_native_dictionary_" name ",.-laxis_native_dictionary_" name "\n"))
(defn dictionary-storage-aliases (names)
    (if (null? names) ""
        (let ((name (car names)))
            (text+ ".global laxis_native_dictionary_" name "\n.hidden laxis_native_dictionary_" name
                   "\n.set laxis_native_dictionary_" name ",laxis_reader_dictionary_storage_" name "\n"
                   ".hidden laxis_reader_dictionary_storage_" name "\n"
                   (dictionary-storage-aliases (cdr names))))))
(defn emit-dictionary-storage (source)
    (list true
        (text+ (arm64-standalone-reader-unit (read source)
                   '((dictionary_calloc 2 "calloc") (dictionary_free 1 "free")
                     (dictionary_allocate 3 "laxis_arena_dictionary_allocate")
                     (dictionary_store_pair 3 "laxis_dictionary_storage_stp")
                     (dictionary_load_word 1 "laxis_dictionary_storage_ldr")))
            ".text\n.p2align 2\n.hidden laxis_dictionary_storage_stp\nlaxis_dictionary_storage_stp:\n"
            "    stp x1, x2, [x0]\n    mov x0, xzr\n    ret\n"
            ".hidden laxis_dictionary_storage_ldr\nlaxis_dictionary_storage_ldr:\n    ldr x0, [x0]\n    ret\n"
            (dictionary-storage-aliases '("buffer" "store" "scratch_key" "finish"))
            ".hidden laxis_reader_dictionary_storage_address\n"
            ".hidden laxis_reader_dictionary_storage_capacity\n.hidden laxis_reader_dictionary_storage_read\n"
            (dictionary-storage-abi "capacity" 16 false)
            (dictionary-storage-abi "read" 32 true))))
LXS
    fi

} > compiler.lxs
if [[ $profile != default ]]; then
    inputs=("$root/android-runtime/native_sparse_bounded_queue.lxs")
    if [[ $profile == reserve || $profile == boxes ]]; then
        inputs=("$root/android-runtime/studio_sparse_owner_storage.lxs"
            "$root/android-runtime/studio_sparse_queue_ranges.lxs")
        if [[ $profile == boxes ]]; then
            inputs+=("$root/android-runtime/studio_sparse_queue_boxes.lxs")
        fi
    elif [[ $profile == fixture ]]; then
        inputs+=("$root/android-runtime/studio_sparse_owner_storage.lxs"
            "$root/android-runtime/studio_sparse_queue_ranges.lxs"
            "$root/tests/native-sparse-bounded-queue.lxs"
            "$root/android-runtime/studio_sparse_queue_boxes.lxs"
            "$root/tests/studio-sparse-queue-ranges.lxs"
            "$root/tests/studio-sparse-queue-boxes.lxs")
    fi
    "$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "${inputs[@]}")
)" "$profile" > generated.S
    test -s generated.S
    sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
    exit 0
fi
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/android-runtime/native_callable.lxs")
)" "($(cat "$root/android-runtime/native_product.lxs" "$root/android-runtime/native-bigint-quotient-digits.lxs")
)" "($(cat "$root/../../lib/native-text-utf8.lxs")
)" "($(cat "$root/android-runtime/native_dictionary.lxs")
)" "($(cat "$root/android-runtime/native_condition_trace.lxs")
)" "($(cat "$root/android-runtime/native_syntax_scope.lxs")
)" "($(cat "$root/android-runtime/native_condition_handlers.lxs")
)" "($(cat "$root/android-runtime/native_syntax_origins.lxs")
)" "($(cat "$root/android-runtime/native_forwarding.lxs")
)" "($(cat "$root/android-runtime/native_text_codepoints.lxs")
)" "($(cat "$root/android-runtime/native_indexed.lxs")
)" "($(cat "$root/android-runtime/native_array_list.lxs")
)" "($(cat "$root/android-runtime/native_bounded_queue.lxs")
)" > generated.S


"$bootstrap" call-task "$work/compiler.lxs" emit-dictionary-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-dictionary-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-native-text-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-text-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-gensym-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-gensym-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-condition-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-condition-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-startup-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-startup-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-trace-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-trace-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-scalar-cache "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-scalar-cache.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-float-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-float-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-line-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-line-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-text-writer "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-text-writer.lxs" "$root/android-runtime/native-bigint-datum-writer.lxs" "$root/android-runtime/native-float-datum-writer.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-native-indexed-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-indexed-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-wide-real-add "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-wide-real-add.lxs" "$root/android-runtime/native-wide-real-mul.lxs" "$root/android-runtime/native-wide-real-div.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-native-array-list-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-array-list-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-native-cell-record-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-cell-record-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-bigint-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-bigint-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-native-source-symbol-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-source-symbol-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-catalogue-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-catalogue-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-native-higher-order-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-higher-order-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-native-literal-cache-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-literal-cache-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-native-closure-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-closure-storage.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-studio-collection-call-adapters "$(printf '(%s\n)' "$(cat "$root/android-runtime/studio-collection-call-adapters.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-studio-workspace-path "$(printf '(%s\n)' "$(cat "$root/android-runtime/studio-workspace-path.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-studio-primitive-owner "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-studio-primitive-owner.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-native-condition-primitive "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-condition-primitive-owner.lxs")")" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-native-list-dictionary-adapters "$(printf '(%s\n)' "$(cat "$root/android-runtime/native-list-dictionary-adapters.lxs")")" >> generated.S
test -s generated.S
sed -e 's/^\.global laxis_reader_native_condition_make_raw$/&\n.hidden laxis_reader_native_condition_make_raw/' \
    -e '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
