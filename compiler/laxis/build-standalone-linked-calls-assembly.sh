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
    echo '(defn emit (src) (list true (arm64-standalone-reader-unit (read src) (quote ((linked_lookup 5 "laxis_environment_lookup") (linked_alloc_function 2 "laxis_linked_alloc_function") (linked_function_id 2 "laxis_linked_function_id") (linked_arg 2 "laxis_linked_arg") (linked_kind 2 "laxis_arena_kind") (linked_payload 2 "laxis_arena_scalar_payload") (linked_scalar 3 "laxis_arena_scalar") (linked_cons 3 "laxis_arena_cons") (linked_car 2 "laxis_arena_car") (linked_cdr 2 "laxis_arena_cdr"))))))'
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/standalone-runtime/../android-runtime/linked-calls.lxs")
)" > generated.S
test -s generated.S
cat >> generated.S <<'ASM'
.text
.p2align 2
.global laxis_linked_arg
.hidden laxis_linked_arg
.type laxis_linked_arg,%function
laxis_linked_arg:
    ldr x0,[x0,x1,lsl #3]
    ret
.size laxis_linked_arg, .-laxis_linked_arg
.global laxis_linked_primitive_new
.set laxis_linked_primitive_new,laxis_reader_linked_function_new
.global laxis_linked_call_expected
.set laxis_linked_call_expected,laxis_reader_linked_call_expected
.global laxis_linked_call_binding
.set laxis_linked_call_binding,laxis_reader_linked_call_binding
ASM
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
