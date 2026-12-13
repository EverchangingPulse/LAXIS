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
studio="$root/../../android/app/src/main/assets/studio.lxs"
awk '/^[(]def layout-(events|parts|roles|panels|navs) /' "$studio" > catalog-input.lxs
test "$(wc -l < catalog-input.lxs)" = 5
"$bootstrap" call-task "$rt/layout-schema-catalog.lxs" emit_layout_catalog "$work/catalog-input.lxs" > catalog.lxs
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
        cat -- "$root/integrated/managed/arm64-$unit.lxs"; printf '\n'
    done
    echo '(defn emit (src) (list true (arm64-standalone-reader-unit (read src) (quote ((arena_lexeme_length 2 "laxis_arena_lexeme_length") (arena_lexeme_byte 3 "laxis_arena_lexeme_byte") (agent_sink_new 0 "laxis_native_text_sink_new") (native_utf8_emit 2 "laxis_reader_native_utf8_emit") (agent_sink_done 3 "laxis_native_text_sink_done") (agent_box_i64 2 "laxis_native_box_i64") (agent_box_bool 2 "laxis_native_startup_bool") (agent_owner_arena 1 "laxis_native_arena") (agent_pair 3 "laxis_native_startup_pair") (agent_reverse 2 "laxis_reader_native_reverse_list") (wiki_catalogue_symbol 3 "laxis_native_wiki_catalogue_symbol") (wiki_box_unit 1 "laxis_native_box_unit") (preference_begin 1 "laxis_environment_begin") (preference_commit 1 "laxis_environment_commit") (preference_rollback 1 "laxis_environment_rollback") (preference_load 1 "laxis_studio_preference_load") (preference_bind_mode 2 "laxis_studio_preference_bind_mode") (preference_bind_accessory 2 "laxis_studio_preference_bind_accessory"))))))'
    echo '(defn emit-compare (src) (list true (arm64-standalone-reader-unit (read src) (quote ((layout_text_next 3 "laxis_reader_layout_text_next") (layout_number_bounded 3 "laxis_reader_layout_number_bounded"))))))'
    cat -- "$root/integrated/managed/arm64-studio-preference-binding-emitter.lxs"
    for unit in studio-agent-goal-view-emitter studio-agent-checkpoint-scan-emitter studio-agent-checkpoint-goal-emitter studio-agent-catalog-current-emitter studio-agent-memory-view-emitter; do
        cat -- "$root/integrated/managed/arm64-$unit.lxs"; printf '\n'
    done
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$rt/layout-tree.lxs" "$rt/layout-text.lxs" "$rt/layout-token-pack.lxs" "$rt/layout-numeric.lxs" "$rt/layout-manifest.lxs" "$rt/layout-schema.lxs" catalog.lxs "$root/android-runtime/layout-preferences.lxs" "$root/android-runtime/studio-agent-data.lxs" "$root/android-runtime/layout-preferences-apply.lxs")
)" > generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-compare "($(cat "$root/android-runtime/studio-layout-compare.lxs")
)" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-preference-binding "($(cat "$root/android-runtime/studio-preference-binding.lxs")
)" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-preference-reader "($(cat "$root/android-runtime/studio-preference-reader.lxs")
)" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-document-projection "($(cat "$root/android-runtime/studio-document-projection.lxs")
)" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-agent-goal-view "($(cat "$root/android-runtime/studio-agent-goal-view.lxs")
)" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-agent-checkpoint-scan "($(cat "$root/android-runtime/studio-agent-checkpoint-scan.lxs")
)" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-agent-checkpoint-goal "($(cat "$root/android-runtime/studio-agent-checkpoint-goal.lxs")
)" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-agent-catalog-current "($(cat "$root/android-runtime/studio-agent-catalog-current.lxs")
)" >> generated.S
"$bootstrap" call-task "$work/compiler.lxs" emit-agent-memory-view "($(cat "$root/android-runtime/studio-agent-memory-history.lxs" "$root/android-runtime/studio-agent-memory-view.lxs")
)" >> generated.S
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
