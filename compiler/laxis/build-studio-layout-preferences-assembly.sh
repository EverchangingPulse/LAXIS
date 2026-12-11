#!/usr/bin/env bash
set -euo pipefail
if (( $# != 2 )); then echo "Usage: $0 LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
out=$(realpath -m -- "$2")
root=$(cd -- "$(dirname -- "$0")" && pwd)
rt="$root/standalone-runtime"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
        cat -- "$root/integrated/managed/arm64-$unit.lxs"; printf '\n'
    done
    echo '(defn emit (src) (list true (arm64-standalone-reader-unit (filter (fn (form) (not (arm64-control-name-member? (at form 1) (quote (layout_style_rule layout_styles))))) (read src)) (quote ((arena_lexeme_length 2 "laxis_arena_lexeme_length") (arena_lexeme_byte 3 "laxis_arena_lexeme_byte") (agent_sink_new 0 "laxis_native_text_sink_new") (agent_sink_byte 2 "laxis_native_text_sink_byte") (agent_sink_done 3 "laxis_native_text_sink_done") (agent_box_i64 2 "laxis_native_box_i64") (agent_box_bool 2 "laxis_native_startup_bool") (agent_owner_arena 1 "laxis_native_arena") (agent_pair 3 "laxis_native_startup_pair") (agent_reverse 2 "laxis_reader_native_reverse_list") (wiki_catalogue_symbol 3 "laxis_native_wiki_catalogue_symbol") (wiki_box_unit 1 "laxis_native_box_unit") (preference_begin 1 "laxis_environment_begin") (preference_commit 1 "laxis_environment_commit") (preference_rollback 1 "laxis_environment_rollback") (preference_load 1 "laxis_studio_preference_load") (preference_bind_mode 2 "laxis_studio_preference_bind_mode") (preference_bind_accessory 2 "laxis_studio_preference_bind_accessory"))))))'
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$rt/layout-tree.lxs" "$rt/layout-text.lxs" "$rt/layout-token-pack.lxs" "$rt/layout-numeric.lxs" "$root/android-runtime/layout-preferences.lxs" "$root/android-runtime/studio-agent-data.lxs" "$root/android-runtime/layout-preferences-apply.lxs")
)" > generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
