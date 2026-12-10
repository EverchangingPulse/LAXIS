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
    echo '(defn emit (src) (list true (arm64-standalone-reader-unit (read src) (quote ((cp_source_byte 2 "laxis_cp_source_byte") (cp_token 4 "laxis_cp_token") (cp_state 2 "laxis_cp_state") (cp_find_parameter 3 "laxis_cp_find_parameter") (cp_save_parameter 3 "laxis_cp_save_parameter") (cp_function_name 3 "laxis_cp_function_name") (cp_reserve 2 "laxis_cp_reserve") (cp_emit 8 "laxis_cp_emit") (cp_patch_target 3 "laxis_cp_patch_target") (cp_find_local 3 "laxis_cp_find_local") (cp_save_local 5 "laxis_cp_save_local") (cp_find_peer 3 "laxis_cp_find_peer") (cp_peer_arity 2 "laxis_cp_peer_arity") (cp_scope 3 "laxis_cp_scope") (cp_linked_arity 1 "laxis_reader_linked_arity"))))))'
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/standalone-runtime/../android-runtime/compile-defn.lxs")
)" > generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
