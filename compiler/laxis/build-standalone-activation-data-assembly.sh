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
    echo '(defn emit (src) (list true (arm64-standalone-reader-unit (read src) (quote ((activation_load 2 "laxis_activation_load") (activation_store 3 "laxis_activation_store") (activation_arena_scalar 3 "laxis_arena_scalar") (activation_intern 3 "laxis_environment_intern") (activation_arena_text 3 "laxis_arena_text") (activation_linked_primitive 2 "laxis_linked_primitive_new") (activation_native 2 "laxis_native_function_new") (activation_initializer 2 "laxis_native_initializer") (activation_begin 1 "laxis_environment_begin") (activation_commit 1 "laxis_environment_commit") (activation_rollback 1 "laxis_environment_rollback") (activation_new_frame 2 "laxis_environment_new_frame") (activation_define 4 "laxis_environment_define") (activation_lookup 5 "laxis_environment_lookup"))))))'
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/standalone-runtime/../android-runtime/activation-data.lxs")
)" > generated.S
test -s generated.S
cat >> generated.S <<'ASM'
.text
.p2align 2
.hidden laxis_activation_load
laxis_activation_load:
    ldr x0,[x0,x1,lsl #3]
    ret
.p2align 2
.hidden laxis_activation_store
laxis_activation_store:
    str x2,[x0,x1,lsl #3]
    mov x0,#0
    ret
.global laxis_activate_verified_data
.set laxis_activate_verified_data,laxis_reader_activation_data_entry
ASM
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
