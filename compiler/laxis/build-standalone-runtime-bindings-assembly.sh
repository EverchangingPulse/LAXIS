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
    echo '(defn emit (src) (list true (arm64-standalone-reader-unit (read src) (quote ((binding_control 2 "laxis_binding_control") (binding_transaction 2 "laxis_binding_transaction") (binding_restore_row 2 "laxis_binding_restore_row") (binding_append_frame 2 "laxis_binding_append_frame") (binding_append_row 4 "laxis_binding_append_row") (binding_frame 3 "laxis_binding_frame") (binding_row 3 "laxis_binding_row") (binding_store_row_value 3 "laxis_binding_store_row_value") (binding_value_kind 2 "laxis_binding_value_kind") (binding_name_length 2 "laxis_binding_name_length") (binding_name_address 2 "laxis_binding_name_address") (binding_symbol_slot_count 1 "laxis_binding_symbol_slot_count") (binding_symbol_equal 4 "laxis_binding_symbol_equal") (binding_symbol_allocate 3 "laxis_binding_symbol_allocate") (binding_name_equal 4 "laxis_binding_name_equal"))))))'

    cat <<'LXS'
(defn storage-alias (name target)
    (text+ ".global laxis_" name "\n.hidden laxis_" name "\n.set laxis_" name ",laxis_reader_" target "\n.hidden laxis_reader_" target "\n"))
(defn storage-aliases (pairs)
    (if (null? pairs) ""
        (text+ (storage-alias (car (car pairs)) (car (cdr (car pairs)))) (storage-aliases (cdr pairs)))))
(defn storage-view-length (name target)
    (text+ ".hidden " name "\n" name ":\n    str x30, [sp, #-16]!\n    bl " target
           "\n    mov x0, x1\n    ldr x30, [sp], #16\n    ret\n"))
(defn emit-storage (src)
    (list true (text+
        (arm64-standalone-reader-unit (read src)
            '((binding_load 1 "laxis_binding_storage_load")
              (binding_store 2 "laxis_binding_storage_store")
              (binding_zero 3 "memset")
              (binding_arena_kind 2 "laxis_arena_kind")
              (binding_text_length 2 "laxis_binding_storage_text_length")
              (binding_text_address 2 "laxis_arena_text_view")
              (binding_symbol_length 2 "laxis_binding_storage_symbol_length")
              (binding_symbol_address 2 "laxis_arena_symbol_view")
              (binding_symbol_alloc 3 "laxis_arena_symbol_allocate")
              (binding_symbol_scope 2 "laxis_native_symbol_scope_data")
              (binding_equal_bytes 3 "memcmp")
              (bindings_begin 1 "laxis_reader_bindings_begin")
              (bindings_commit 1 "laxis_reader_bindings_commit")
              (bindings_rollback 1 "laxis_reader_bindings_rollback")
              (bindings_new_frame 2 "laxis_reader_bindings_new_frame")
              (bindings_intern 3 "laxis_reader_bindings_intern")
              (bindings_define 4 "laxis_reader_bindings_define")
              (bindings_lookup 5 "laxis_reader_bindings_lookup")
              (bindings_assign_root 4 "laxis_reader_bindings_assign_root")))
        ".text\n.p2align 2\n.hidden laxis_binding_storage_load\nlaxis_binding_storage_load:\n    ldr x0, [x0]\n    ret\n"
        ".hidden laxis_binding_storage_store\nlaxis_binding_storage_store:\n    str x1, [x0]\n    mov x0, xzr\n    ret\n"
        (storage-view-length "laxis_binding_storage_text_length" "laxis_arena_text_view")
        (storage-view-length "laxis_binding_storage_symbol_length" "laxis_arena_symbol_view")
        (storage-aliases '((environment_init environment_init) (environment_intern environment_intern)
          (environment_begin environment_begin) (environment_commit environment_commit)
          (environment_rollback environment_rollback) (environment_new_frame environment_new_frame)
          (environment_define environment_define) (environment_lookup environment_lookup)
          (environment_assign_root environment_assign_root) (native_intern_build_symbol native_intern_build_symbol)
          (binding_control storage_control) (binding_transaction storage_transaction)
          (binding_restore_row storage_restore_row) (binding_append_frame storage_append_frame)
          (binding_append_row storage_append_row) (binding_frame storage_frame) (binding_row storage_row)
          (binding_store_row_value storage_store_row_value) (binding_value_kind storage_value_kind)
          (binding_name_length storage_name_length) (binding_name_address storage_name_address)
          (binding_symbol_slot_count storage_symbol_slot_count) (binding_symbol_allocate storage_symbol_allocate)
          (binding_symbol_equal storage_symbol_equal) (binding_name_equal storage_name_equal))))))
LXS
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/standalone-runtime/../android-runtime/runtime-bindings.lxs")
)" > generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-storage "$(printf '(%s\n)' "$(cat "$root/android-runtime/runtime-bindings-storage.lxs")")" >> generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
