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
    "$root"/android-runtime/{native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S,activation-data-generated.S,linked-calls-generated.S,linked-function-slots.S} \
    "$root/standalone-runtime/value-arena.S" "$root/standalone-proof/bionic-test-tls.S" -lm -o startup-test
mkdir -p pristine custom/src/lib
printf '; customized\n' > custom/src/lib/bytecode.lxs
printf "; custom math\n" > custom/src/lib/math.lxs
timeout 15 "$qemu" ./startup-test pristine shipped
timeout 15 "$qemu" ./startup-test custom custom
[[ -s pristine/src/lib/math.lxs ]]
printf "; custom math\n" | cmp - custom/src/lib/math.lxs
[[ -z $(find pristine custom -name ".laxis-seed-*") ]]

# A real nested project wins over bootstrap sources. A repository-private
# marker or a symlink alone does not count as a project.
mkdir -p existing/projects existing/src/lib hidden/.git
printf '; customized\n' > existing/src/lib/bytecode.lxs
printf '; project marker\n' > existing/projects/existing.lxp
timeout 15 "$qemu" ./startup-test existing custom
[[ ! -e existing/src/main.lxs && ! -e existing/tests/core.lxs ]]
printf '; not a workspace project\n' > hidden/.git/hidden.lxp
ln -s .git/hidden.lxp hidden/symlink.lxp
timeout 15 "$qemu" ./startup-test hidden shipped
[[ -f hidden/src/main.lxs && -f hidden/tests/core.lxs ]]
