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
    echo '(defn emit-core (src) (list true (arm64-standalone-reader-unit (read src) (quote ((native_installed 1 "laxis_native_installed") (native_pristine 1 "laxis_native_pristine") (native_store 3 "laxis_native_store_catalogue") (native_descriptor_arity 2 "laxis_native_descriptor_arity") (native_arity 2 "laxis_native_arity") (native_arena 1 "laxis_native_arena") (native_arg_kind 3 "laxis_native_arg_kind") (native_dispatch 4 "laxis_native_dispatch") (native_closure_arity 2 "laxis_native_closure_arity") (native_closure_dispatch 4 "laxis_native_closure_dispatch") (native_slot_new 2 "laxis_native_slot_new") (native_slot_index 2 "laxis_native_slot_index") (native_kind 2 "laxis_arena_kind") (native_bool_payload 2 "laxis_arena_scalar_payload") (native_car 2 "laxis_arena_car") (native_cdr 2 "laxis_arena_cdr") (native_pair 3 "laxis_native_startup_pair") (native_condition_new 2 "laxis_native_condition_slot_new") (native_condition_capture_trace 3 "laxis_reader_native_condition_capture_trace") (native_condition_fields 2 "laxis_native_condition_slot_fields") (native_box_bool 2 "laxis_native_startup_bool") (native_box_word 2 "laxis_native_box_i64") (native_text_eq 3 "laxis_native_text_equal") (native_text_search 4 "laxis_native_text_search") (native_text_find_offset 3 "laxis_native_text_find") (native_text_size 2 "laxis_native_text_size") (native_text_next_lf 3 "laxis_native_text_next_lf") (native_text_byte 3 "laxis_native_text_byte") (native_text_copy_slice 4 "laxis_native_text_copy_slice") (native_line_buffer 1 "laxis_native_line_buffer") (native_line_store 3 "laxis_native_line_store") (native_line_finish 3 "laxis_native_line_finish") (native_line_words 2 "laxis_native_line_words") (native_line_load 3 "laxis_native_line_load") (native_f64_eq 2 "laxis_native_f64_eq") (native_word_float_eq 2 "laxis_native_word_float_eq") (native_float_order 4 "laxis_native_float_order") (native_word_div10 1 "laxis_native_word_div10") (native_text_sink_new 0 "laxis_native_text_sink_new") (native_text_sink_byte 2 "laxis_native_text_sink_byte") (native_text_sink_value 4 "laxis_native_text_sink_value") (native_text_sink_done 3 "laxis_native_text_sink_done") (native_text_arg 2 "laxis_native_text_arg") (native_map_unary_call 3 "laxis_native_map_unary_call") (native_reduce_call 5 "laxis_native_reduce_call") (native_map_store 3 "laxis_native_map_store") (native_map_storage 4 "laxis_native_map_storage") (native_filter_storage 4 "laxis_native_filter_storage") (native_append_storage 4 "laxis_native_append_storage") (native_add_real 6 "laxis_native_add_real") (native_big_equal 3 "laxis_native_bigint_equal") (native_big_width 2 "laxis_native_bigint_width") (native_big_byte 3 "laxis_native_bigint_byte") (native_word_byte 3 "laxis_native_word_byte") (native_big_buffer 1 "laxis_native_bigint_buffer") (native_big_store 3 "laxis_native_bigint_store") (native_big_load 2 "laxis_native_bigint_load") (native_big_release 2 "laxis_native_bigint_release") (native_big_box 3 "laxis_native_box_bigint") (record_room 2 "laxis_native_record_room") (record_meta 3 "laxis_native_record_meta") (record_allocate 4 "laxis_native_record_allocate") (record_class_allocate 4 "laxis_native_class_allocate") (record_args_tail 1 "laxis_native_record_args_tail") (record_read 3 "laxis_native_record_read") (record_write 4 "laxis_native_record_write") (dictionary_find_slot 3 "laxis_reader_dictionary_find_slot") (dictionary_read 4 "laxis_native_dictionary_read"))))))'
    cat <<'LXS'
(defn emit (src product utf8 dictionary trace)
    (list true (text+ (at (emit-core src) 1)
        (arm64-standalone-reader-unit (read utf8)
            '((native_text_sink_byte 2 "laxis_native_text_sink_byte")))
        (arm64-standalone-reader-unit (read trace)
            '((native_arena 1 "laxis_native_arena")
              (native_kind 2 "laxis_arena_kind")
              (native_pair 3 "laxis_native_startup_pair")
              (native_box_word 2 "laxis_native_box_i64")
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
              (dictionary_read 4 "laxis_native_dictionary_read")))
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
              (native_condition_make 5 "laxis_reader_native_condition_make")
              (native_condition_raise 2 "laxis_reader_native_condition_raise")
              (native_cdr 2 "laxis_arena_cdr")
              (native_mul_real 5 "laxis_native_mul_real")
              (native_div_real 6 "laxis_native_div_real")
              (native_numeric_condition 2 "laxis_native_numeric_condition")
              (native_text_size 2 "laxis_native_text_size")
              (native_text_byte 3 "laxis_native_text_byte"))))))
LXS
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/android-runtime/native_callable.lxs")
)" "($(cat "$root/android-runtime/native_product.lxs")
)" "($(cat "$root/../../lib/native-text-utf8.lxs")
)" "($(cat "$root/android-runtime/native_dictionary.lxs")
)" "($(cat "$root/android-runtime/native_condition_trace.lxs")
)" > generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
