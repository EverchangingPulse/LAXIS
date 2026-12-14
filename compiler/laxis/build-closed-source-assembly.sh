#!/usr/bin/env bash
# Offline bootstrap driver only; no target or Studio runtime links the bootstrap.
set -euo pipefail

callbacks='()'
library_entry=''
mode=0
test_root=
owned_test=false
if [[ ${1:-} == --closed-library || ${1:-} == --closed-library-words || ${1:-} == --closed-library-envelope-fixture ]]; then
    (( $# >= 2 )) || exit 2
    library_entry="$2"
    [[ "$library_entry" =~ ^[a-z0-9_]{1,68}[.]lxs$ ]] || {
        echo "Expected a closed library entry basename (.lxs)" >&2; exit 2;
    }
    mode=7
    if [[ $1 == --closed-library-words ]]; then mode=8; fi
    if [[ $1 == --closed-library-envelope-fixture ]]; then mode=9; fi
    shift 2
elif [[ ${1:-} == --boxed-app || ${1:-} == --boxed-app-session || ${1:-} == --boxed-app-profile ]]; then
    case "$1" in
        --boxed-app) mode=5 ;;
        --boxed-app-session) mode=6 ;;
        --boxed-app-profile) mode=10 ;;
    esac
    shift
elif [[ ${1:-} == --boxed-test || ${1:-} == --boxed-owned-test ]]; then
    if [[ $1 == --boxed-owned-test ]]; then owned_test=true; fi
    (( $# >= 5 )) || { echo "Usage: $0 [--boxed-test|--boxed-owned-test] PROJECT_ROOT LAXIS_BOOTSTRAP OUTPUT [DEPENDENCY.lxs ...] TEST.lxs" >&2; exit 2; }
    test_root=$(realpath -e -- "$2")
    [[ -d "$test_root" && "$test_root" != / ]] || { echo "Expected a specific project directory" >&2; exit 2; }
    mode=4
    shift 2
elif [[ ${1:-} == --startup-data && ${2:-} == - ]]; then
    mode=2
    shift 2
elif [[ ${1:-} == --callbacks || ${1:-} == --native-entries || ${1:-} == --startup-data || ${1:-} == --boxed-entries ]]; then
    (( $# >= 2 )) || exit 2
    case "$1" in
        --native-entries) mode=1 ;;
        --startup-data) mode=2 ;;
        --boxed-entries) mode=3 ;;
    esac
    [[ "$2" =~ ^[a-z0-9_.:,?-]+$ && "${#2}" -le 4096 ]] || {
        echo "Expected a bounded comma-separated list of unit.lxs:function callbacks" >&2
        exit 2
    }
    IFS=, read -r -a specs <<< "$2"
    (( ${#specs[@]} >= 1 && ${#specs[@]} <= 32 )) && [[ "$2" != *, ]] || exit 2
    callbacks='('
    for spec in "${specs[@]}"; do
        if ! [[ "$spec" =~ ^([a-z0-9_]{1,68}[.]lxs):([a-z_][a-z0-9_?-]{0,67})$ ]]; then
            echo "Invalid build-owned callback descriptor: $spec" >&2
            exit 2
        fi
        callbacks+="(\"${BASH_REMATCH[1]}\" \"${BASH_REMATCH[2]}\") "
    done
    callbacks+=')'
    shift 2
fi
max_args=34
if [[ $mode == 5 || $mode == 6 || $mode == 10 ]]; then max_args=66; fi
if (( $# < 3 || $# > max_args )); then
    echo "Usage: $0 [--callbacks|--native-entries|--startup-data|--boxed-entries UNIT.lxs:FUNCTION,...|--boxed-app|--boxed-app-session|--boxed-app-profile|--closed-library ENTRY.lxs|--closed-library-words ENTRY.lxs|--closed-library-envelope-fixture ENTRY.lxs] LAXIS_BOOTSTRAP OUTPUT DEPENDENCY_FIRST_LXS..." >&2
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
test_paths='('
index=0
remaining=1048576
if [[ $mode == 5 || $mode == 6 || $mode == 10 ]]; then remaining=262144; fi
for source in "$@"; do
    name=$(basename -- "$source")
    if [[ $mode == 4 ]]; then
        source=$(realpath -e -- "$source")
        [[ "$source" == "$test_root/"* && -f "$source" && -r "$source" ]] || {
            printf 'Native test source is outside the project or unreadable: %s\n' "$source" >&2
            exit 2
        }
        path=${source#"$test_root/"}
        [[ "$path" =~ ^[A-Za-z0-9._/-]+\.lxs$ && ${#path} -le 240 ]] || {
            printf 'Expected a relative LAXIS test source path: %s\n' "$path" >&2
            exit 2
        }
        test_paths+="\"$path\" "
        name="source_$index.lxs"
    elif [[ $mode == 5 || $mode == 6 || $mode == 10 ]]; then
        [[ "$name" =~ ^[A-Za-z0-9_][A-Za-z0-9_-]{0,67}\.lxs$ && -f "$source" && -r "$source" && ! -L "$source" ]] || {
            printf 'Expected a regular standalone app source: %s\n' "$source" >&2
            exit 2
        }
        name="app_$index.lxs"
    elif [[ ( $mode == 7 || $mode == 8 || $mode == 9 ) && -L "$source" ]]; then
        printf 'Closed library inputs may not be symlinks: %s\n' "$name" >&2
        exit 2
    elif ! [[ "$name" =~ ^[abcdefghijklmnopqrstuvwxyz0123456789_]{1,68}\.lxs$ && -f "$source" && -r "$source" ]]; then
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
test_paths+=')'
if [[ $mode == 4 ]]; then
    cp -- "$root/android-runtime/native_test.lxs" "$work/native_test.lxs"
fi

cd "$work"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
        standalone-reader-backend closed-source-units closed-library-set closed-callbacks closed-startup closed-boxed-startup closed-boxed-test closed-boxed-app; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    if [[ $mode == 8 || $mode == 9 ]]; then
        cat -- "$managed"/arm64-{relative,closed-library-record}.lxs \
            "$root"/integrated/boxed-restart-{link-plan,text-words}.lxs
        cat <<'LXS'
(defn staged_library_words (record)
    (let ((out nil) (remaining (at record 2)))
        (loop (cons? remaining)
            (set out (cons (text+ ".word " (car remaining) "\n") out))
            (set remaining (cdr remaining)))
        (text+ ".text\n// Graph and export offsets: " (at record 1) "\n"
            ".p2align 2\n.global laxis_library_image_base\nlaxis_library_image_base:\n"
            (apply text+ (reverse out))
            ".section .note.GNU-stack,\"\",%progbits\n")))
LXS
    fi
    if [[ $mode == 9 ]]; then
        cat -- "$managed"/arm64-codepoint-octets.lxs "$root"/integrated/{artifact-writer.lxs,managed/arm64-closed-library-envelope.lxs}
        cat <<'LXS'
(defn staged_library_snapshots (names index)
    (if (null? names) nil
        (cons (list (car names) (read-text-file (text+ "source_" index ".lxs")))
            (staged_library_snapshots (cdr names) (+ index 1)))))

; A test fixture only, assembled/read by the existing binary test toolchain.
; The writer above returns the actual file's octets without assembly.
(defn staged_library_envelope_fixture (octets)
    (let ((out nil))
        (loop (cons? octets)
            (set out (cons (text+ ".byte " (car octets) "\n") out))
            (set octets (cdr octets)))
        (text+ ".section .rodata.laxlib,\"a\",%progbits\n"
            (apply text+ (reverse out))
            ".section .note.GNU-stack,\"\",%progbits\n")))
LXS
    fi
    cat <<'LXS'
(defn staged_source_units (names index)
    (if (null? names) nil
        (let ((source (read-text-file (text+ "source_" index ".lxs"))))
            (cons (list (car names) (read (text+ "(" source "\n)")))
                (staged_source_units (cdr names) (+ index 1))))))
(defn collect_unit_assembly (units)
    (if (null? units) "" (text+ (at (car units) 2) (collect_unit_assembly (cdr units)))))
(defn emit (names callbacks mode paths owned-test library-entry)
    (let ((sources (staged_source_units (read names) 0))
          (descriptors (read callbacks)) (profile (read mode)))
        (if (= profile 10)
            (list true (arm64-app-export-profile sources))
        (if (= profile 9)
            (list true (staged_library_envelope_fixture
                (arm64-closed-library-envelope library-entry (staged_library_snapshots (read names) 0))))
            (if (= profile 8)
            (list true (staged_library_words (arm64-closed-library-record library-entry sources)))
            (if (= profile 7)
            (list true (collect_unit_assembly (arm64-closed-library-set library-entry sources)))
            (if (if (= profile 5) true (= profile 6))
            (list true (arm64-app-closed-assembly sources (= profile 6)))
            (if (= profile 2)
            (let ((units (arm64-closed-source-data-units (arm64-startup-code-units sources))))
                (list true (text+ (collect_unit_assembly units)
                    (arm64-closed-startup sources units descriptors))))
            (if (= profile 4)
                (list true (arm64-test-catalogue sources (read paths)
                    (read (text+ "(" (read-text-file "native_test.lxs") "\n)")) (read owned-test)))
                (if (= profile 3)
                    (list true (arm64-boxed-linked-catalogue sources descriptors))
                    (let ((units (arm64-closed-source-units sources)))
                        (list true (text+ (collect_unit_assembly units)
                            (arm64-closed-callbacks units descriptors profile))))))))))))))

LXS
} > compiler.lxs

pending=$(mktemp -- "$out_dir/.laxis-assembly.XXXXXXXX")
"$bootstrap" call-task "$work/compiler.lxs" emit "$names" "$callbacks" "$mode" "$test_paths" "$owned_test" "$library_entry" > emitted.S
sed '$ {/^[[:space:]]*$/d;}' emitted.S > "$pending"
test -s "$pending"
mv -fT -- "$pending" "$out"
pending=
