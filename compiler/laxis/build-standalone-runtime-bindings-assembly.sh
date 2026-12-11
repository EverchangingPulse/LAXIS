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
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/standalone-runtime/../android-runtime/runtime-bindings.lxs")
)" > generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
