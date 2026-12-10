#!/usr/bin/env bash
# Offline bootstrap driver only; no target or Studio runtime links the bootstrap.
set -euo pipefail

callbacks='()'
mode=0
if [[ ${1:-} == --callbacks || ${1:-} == --native-entries ]]; then
    if [[ $1 == --native-entries ]]; then mode=1; fi
    (( $# >= 2 )) || exit 2
    [[ "$2" =~ ^[a-z0-9_.:,]+$ && "${#2}" -le 4096 ]] || {
        echo "Expected a bounded comma-separated list of unit.lxs:function callbacks" >&2
        exit 2
    }
    IFS=, read -r -a specs <<< "$2"
    (( ${#specs[@]} >= 1 && ${#specs[@]} <= 32 )) && [[ "$2" != *, ]] || exit 2
    callbacks='('
    for spec in "${specs[@]}"; do
        if ! [[ "$spec" =~ ^([a-z0-9_]{1,68}[.]lxs):([a-z_][a-z0-9_]{0,67})$ ]]; then
            echo "Invalid build-owned callback descriptor: $spec" >&2
            exit 2
        fi
        callbacks+="(\"${BASH_REMATCH[1]}\" \"${BASH_REMATCH[2]}\") "
    done
    callbacks+=')'
    shift 2
fi
if (( $# < 3 || $# > 34 )); then
    echo "Usage: $0 [--callbacks|--native-entries UNIT.lxs:FUNCTION,...] LAXIS_BOOTSTRAP OUTPUT DEPENDENCY_FIRST_LXS..." >&2
    exit 2
fi
bootstrap=$(realpath -- "$1")
out_dir=$(realpath -- "$(dirname -- "$2")")
out="$out_dir/$(basename -- "$2")"
shift 2
[[ ! -L "$out" && ( ! -e "$out" || -f "$out" ) ]] || {
    echo "Output must be a regular file, not a symlink or directory" >&2
    exit 2
}
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
work=$(mktemp -d)
pending=
trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -f -- "$pending"; fi' EXIT

names='('
index=0
remaining=1048576
for source in "$@"; do
    name=$(basename -- "$source")
    if ! [[ "$name" =~ ^[abcdefghijklmnopqrstuvwxyz0123456789_]{1,68}\.lxs$ && -f "$source" && -r "$source" ]]; then
        printf 'Expected a readable closed source unit: %s\n' "$source" >&2
        exit 2
    fi
    # Stage at most the allowed budget plus one byte, so oversized inputs
    # cannot expand the temporary source set or the bootstrap argument.
    head -c "$((remaining + 1))" -- "$source" > "$work/source_$index.lxs"
    size=$(wc -c < "$work/source_$index.lxs")
    if (( size == 0 || size > remaining )); then
        printf 'Closed source size budget exceeded or empty input: %s\n' "$name" >&2
        exit 2
    fi
    remaining=$((remaining - size))
    names+="\"$name\" "
    index=$((index + 1))
done
names+=')'

cd "$work"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
        standalone-reader-backend closed-source-units closed-callbacks; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    cat <<'LXS'
(defn staged_source_units (names index)
    (if (null? names) nil
        (let ((source (read-text-file (text+ "source_" index ".lxs"))))
            (cons (list (car names) (read (text+ "(" source "\n)")))
                (staged_source_units (cdr names) (+ index 1))))))
(defn collect_unit_assembly (units)
    (if (null? units) "" (text+ (at (car units) 2) (collect_unit_assembly (cdr units)))))
(defn emit (names callbacks mode)
    (let ((units (arm64-closed-source-units (staged_source_units (read names) 0))))
        (list true (text+ (collect_unit_assembly units)
            (arm64-closed-callbacks units (read callbacks) (read mode))))))
LXS
} > compiler.lxs

pending=$(mktemp -- "$out_dir/.laxis-assembly.XXXXXXXX")
"$bootstrap" call-task "$work/compiler.lxs" emit "$names" "$callbacks" "$mode" > emitted.S
sed '$ {/^[[:space:]]*$/d;}' emitted.S > "$pending"
test -s "$pending"
mv -fT -- "$pending" "$out"
pending=
