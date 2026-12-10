#!/usr/bin/env bash
# Offline extraction and direct ARM64 lowering of a build-owned Studio seed.
set -euo pipefail
profile=0
if [[ ${1:-} == --first-stage ]]; then
    profile=1
    shift
fi
if (( $# != 3 )); then echo "Usage: $0 [--first-stage] LAXIS_BOOTSTRAP STUDIO_SOURCE OUTPUT_ASSEMBLY" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
source=$(realpath -- "$2")
out=$(realpath -- "$(dirname -- "$3")")/$(basename -- "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
work=$(mktemp -d)
pending=
trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -f -- "$pending"; fi' EXIT
[[ ! -L "$out" && ( ! -e "$out" || -f "$out" ) ]] || exit 2
cd "$work"
head -c 1048577 -- "$source" > studio.lxs
size=$(wc -c < studio.lxs)
(( size > 0 && size <= 1048576 )) || { echo "Studio seed source size limit" >&2; exit 2; }
cp "$root/android-runtime/workspace_seed_policy.lxs" policy.lxs
if (( profile )); then cp "$root/android-runtime/studio_first_stage.lxs" first_stage.lxs; fi
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
        standalone-reader-backend closed-source-units closed-callbacks closed-startup closed-boxed-startup workspace-seed-producer; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    cat <<'LXS'
(defn stage-policy ()
    (arm64-standalone-reader-unit (read (text+ "(" (read-text-file "first_stage.lxs") "\n)"))
        '((stage_session_valid 1 "laxis_studio_first_stage_session_valid")
          (stage_fd_valid 1 "laxis_studio_first_stage_fd_valid")
          (stage_activate 2 "laxis_studio_first_stage_activate")
          (stage_seed 1 "laxis_aot_seed_workspace")
          (stage_companions 1 "laxis_aot_seed_companions")
          (stage_check_bytecode 1 "laxis_aot_studio_check_bytecode")
          (stage_imports 2 "laxis_studio_first_stage_imports")
          (stage_report 4 "laxis_studio_first_stage_report"))))
(defn emit (profile)
    (let ((forms (read (text+ "(" (read-text-file "studio.lxs") "\n)"))))
        (list true (text+
            (arm64-standalone-reader-unit (read (text+ "(" (read-text-file "policy.lxs") "\n)")) nil)
            (arm64-workspace-seed forms)
            (if (= (read profile) 1) (text+ (arm64-workspace-first-state forms) (arm64-workspace-companion-assembly forms) (stage-policy)) "")))))

LXS
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "$profile" > generated.S
test -s generated.S
pending=$(mktemp -- "$(dirname -- "$out")/.laxis-seed-assembly.XXXXXXXX")
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$pending"
mv -fT -- "$pending" "$out"
pending=
