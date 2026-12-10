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
    echo '(defn emit (src) (list true (arm64-standalone-reader-unit (read src) (quote ((activation_field 3 "laxis_activation_field") (activation_scalar 3 "laxis_activation_scalar") (activation_intern 3 "laxis_environment_intern") (activation_text 3 "laxis_activation_text") (activation_report 3 "laxis_activation_report") (activation_primitive 2 "laxis_activation_primitive") (activation_native 2 "laxis_native_function_new") (activation_initializer 2 "laxis_native_initializer") (activation_begin 1 "laxis_environment_begin") (activation_commit 1 "laxis_environment_commit") (activation_rollback 1 "laxis_environment_rollback") (activation_new_frame 2 "laxis_environment_new_frame") (activation_define 4 "laxis_environment_define") (activation_lookup 5 "laxis_environment_lookup"))))))'
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/standalone-runtime/../android-runtime/activation-data.lxs")
)" > generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
