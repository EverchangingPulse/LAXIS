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
    echo '(defn emit (src) (list true (arm64-standalone-reader-unit (read src) (quote ((native_installed 1 "laxis_native_installed") (native_pristine 1 "laxis_native_pristine") (native_store 3 "laxis_native_store_catalogue") (native_descriptor_arity 2 "laxis_native_descriptor_arity") (native_arity 2 "laxis_native_arity") (native_arena 1 "laxis_native_arena") (native_arg_kind 3 "laxis_native_arg_kind") (native_dispatch 4 "laxis_native_dispatch") (native_closure_arity 2 "laxis_native_closure_arity") (native_closure_dispatch 4 "laxis_native_closure_dispatch") (native_slot_new 2 "laxis_native_slot_new") (native_slot_index 2 "laxis_native_slot_index") (native_kind 2 "laxis_arena_kind") (native_bool_payload 2 "laxis_arena_scalar_payload") (native_car 2 "laxis_arena_car") (native_cdr 2 "laxis_arena_cdr") (native_box_bool 2 "laxis_native_startup_bool") (native_box_word 2 "laxis_native_box_i64") (native_text_eq 3 "laxis_native_text_equal") (native_f64_eq 2 "laxis_native_f64_eq") (native_add_real 5 "laxis_native_add_real") (native_big_equal 3 "laxis_native_bigint_equal") (native_big_width 2 "laxis_native_bigint_width") (native_big_byte 3 "laxis_native_bigint_byte") (native_word_byte 3 "laxis_native_word_byte") (native_big_buffer 1 "laxis_native_bigint_buffer") (native_big_store 3 "laxis_native_bigint_store") (native_big_load 2 "laxis_native_bigint_load") (native_big_release 2 "laxis_native_bigint_release") (native_big_box 3 "laxis_native_box_bigint"))))))'
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/android-runtime/native_callable.lxs")
)" > generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
