#!/usr/bin/env bash
# Build-owned source and ARM64 entry for the bundled Studio core test.
set -euo pipefail
test_profile=--boxed-test
if [[ ${1:-} == --owned-services ]]; then test_profile=--boxed-owned-test; shift; fi
if (( $# != 3 )); then echo "Usage: $0 [--owned-services] LAXIS_BOOTSTRAP STUDIO_SOURCE OUTPUT_ASSEMBLY" >&2; exit 2; fi
bootstrap=$(realpath -e -- "$1")
studio=$(realpath -e -- "$2")
out=$(realpath -m -- "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
temporary=
trap 'rm -rf -- "$work"; if [[ -n "$temporary" ]]; then rm -f -- "$temporary"; fi' EXIT
cd "$work"
cp -- "$studio" studio.lxs
mkdir -p project/src project/tests
"$bootstrap" call-task "$root/android-runtime/studio_stock_test_source.lxs" extract src/native.lxs | head -c -1 > project/src/native.lxs
"$bootstrap" call-task "$root/android-runtime/studio_stock_test_source.lxs" extract tests/core.lxs | head -c -1 > project/tests/core.lxs
"$root/build-closed-source-assembly.sh" "$test_profile" project "$bootstrap" program.S \
    project/src/native.lxs project/tests/core.lxs

{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
        standalone-reader-backend closed-source-units closed-callbacks closed-startup closed-boxed-startup; do
        cat -- "$root/integrated/managed/arm64-$unit.lxs"; printf '\n'
    done
    cat -- "$root/integrated/managed/arm64-studio-stock-test-owner-emitter.lxs"
} > owner-compiler.lxs
"$bootstrap" call-task owner-compiler.lxs emit-stock-test-owner \
    "$(printf '(%s\n)' "$(cat "$root/android-runtime/studio-stock-test-owner.lxs")")" > owner.S
test -s owner.S

emit_bytes() {
    local name=$1 source=$2
    printf '.global %s\n.hidden %s\n%s:\n' "$name" "$name" "$name"
    od -An -v -tu1 "$source" | awk 'NF { printf "    .byte %s", $1; for (i=2;i<=NF;i++) printf ",%s",$i; print "" }'
    printf '.p2align 3\n.global %s_size\n.hidden %s_size\n%s_size:\n    .quad %s\n' \
        "$name" "$name" "$name" "$(wc -c <"$source")"
}

temporary=$(mktemp -- "$(dirname -- "$out")/.laxis-stock-test.XXXXXXXX")
{
    sed -e 's/\<laxis_aot_install_native_entries\>/laxis_studio_stock_test_install/g' \
        -e 's/\<laxis_aot_test_bridge_index\>/laxis_studio_stock_test_bridge/g' \
        -e 's/\<laxis_aot_test_entry_index\>/laxis_studio_stock_test_entry/g' program.S
    printf '.pushsection .rodata.laxis_stock_test,"a",%%progbits\n'
    emit_bytes laxis_studio_stock_test_source project/tests/core.lxs
    emit_bytes laxis_studio_stock_test_dependency project/src/native.lxs
    printf '.popsection\n'
    cat -- owner.S
} >"$temporary"
mv -fT -- "$temporary" "$out"
temporary=
