#!/usr/bin/env bash
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
llvm=$(realpath -- "$2")
qemu=$(realpath -- "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
"$root/build-studio-layout-preferences-assembly.sh" "$bootstrap" preferences.S
bash "$root/build-studio-source-reader-assembly.sh" "$bootstrap" source-reader.S
managed="$root/integrated/managed"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' \
        'control-global-name?' closed-phase independent-ir-program standalone-reader-backend; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    sed -n '/^(defn arm64-startup-utf8 /,/^(defn arm64-startup-dashed-name-tail?/p' \
        "$managed/arm64-closed-startup.lxs" | sed '$d'
    cat -- "$root/tests/native-wiki-datum-emitter.lxs"
} > fixture-emitter.lxs
cp -- "$root/../../lib/wiki-entries.lxd" "$root/../../lib/wiki-terms.lxd" .
"$bootstrap" call-task "$w/fixture-emitter.lxs" emit-native-wiki-datum-fixture \
    "$root/tests/native-wiki-datum-fixture.lxs" > fixture.lxd
"$llvm/aarch64-linux-android26-clang" -static -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
    -x assembler fixture.lxd -x none preferences.S source-reader.S \
    "$root"/android-runtime/{native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S} \
    "$root"/standalone-runtime/{value-arena.S,layout-lex-driver.S,studio-layout-lex-generated.S,layout-lexeme.S,layout-token-cursor.S,layout-token-buffer.S,studio-wire-buffer.S} \
    "$root/standalone-proof/bionic-test-tls.S" -lm -o wiki-datum.lxc
status=0
timeout 15 "$qemu" ./wiki-datum.lxc || status=$?
if (( status != 0 )); then echo "Native Wiki datum assertion failed ($status)" >&2; exit "$status"; fi
printf '%s\n' 'PASS: native LAXIS verifies source spans, strings, decimal atoms and both Wiki catalogues'
