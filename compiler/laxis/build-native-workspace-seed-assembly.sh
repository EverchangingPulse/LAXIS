#!/usr/bin/env bash
# Offline extraction and direct ARM64 lowering of a build-owned Studio seed.
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 LAXIS_BOOTSTRAP STUDIO_SOURCE OUTPUT_ASSEMBLY" >&2; exit 2; fi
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
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
        standalone-reader-backend closed-source-units closed-callbacks closed-startup workspace-seed-producer; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    cat <<'LXS'
(defn emit ()
    (list true (text+
        (arm64-standalone-reader-unit (read (text+ "(" (read-text-file "policy.lxs") "\n)")) nil)
        (arm64-workspace-seed (read (text+ "(" (read-text-file "studio.lxs") "\n)"))))))
LXS
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit > generated.S
test -s generated.S
pending=$(mktemp -- "$(dirname -- "$out")/.laxis-seed-assembly.XXXXXXXX")
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$pending"
mv -fT -- "$pending" "$out"
pending=
