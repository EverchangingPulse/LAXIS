#!/usr/bin/env bash
# Offline-only fixture for compiled Studio startup without interpreter bytecode.
set -euo pipefail
if (( $# != 3 )); then
    echo "Usage: $0 LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64" >&2
    exit 2
fi
bootstrap=$(realpath -- "$1")
llvm=$(realpath -- "$2")
qemu=$(realpath -- "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
studio="$root/../../android/app/src/main/assets/studio.lxs"
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
"$root/build-native-workspace-seed-assembly.sh" --first-stage "$bootstrap" "$studio" startup.S
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined \
    -I"$root/android-runtime" "$root/tests-android-studio-no-bytecode.c" startup.S \
    "$root"/android-runtime/{studio-first-stage-transport.c,workspace-seed-transport.c,native-callables.c,native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S,runtime-bindings-transport.c,activation-data-generated.S,activation-data-transport.c,linked-calls-generated.S,linked-calls-transport.c,linked-function-slots.S} \
    "$root/standalone-runtime/value-arena.S" "$root/standalone-proof/bionic-test-tls.S" -lm -o startup-test
mkdir -p pristine custom/src/lib
printf '; customized\n' > custom/src/lib/bytecode.lxs
timeout 15 "$qemu" ./startup-test pristine shipped
timeout 15 "$qemu" ./startup-test custom custom
