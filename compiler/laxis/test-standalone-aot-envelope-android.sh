#!/usr/bin/env bash
set -euo pipefail
if [[ ${1:-} == --project-named-currentness ]]; then
    shift
    if (( $# != 3 )); then echo "Usage: $0 --project-named-currentness SDK_LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; fi
    llvm=$(realpath "$1") qemu=$(realpath "$2") bootstrap=$(realpath "$3")
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cd "$work"
    bash "$root/build-native-callables-assembly.sh" --project-named-currentness-probe "$bootstrap" currentness.S
    # Deliberately link against libc and the Bionic test TLS shim only.
    # No Studio dispatch, executable loader, or native-entry stubs can enter.
    "$llvm/aarch64-linux-android26-clang" -static currentness.S \
        "$root/standalone-proof/bionic-test-tls.S" -o currentness.lxc
    timeout 15 "$qemu" ./currentness.lxc
    echo "PASS: ARM64 retained named receipt currentness (no execution)"
    exit 0
fi
if (( $# != 4 )); then echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP STUDIO_IMAGE" >&2; exit 2; fi
llvm=$(realpath "$1") qemu=$(realpath "$2") bootstrap=$(realpath "$3") image=$(realpath "$4")
root=$(cd -- "$(dirname -- "$0")" && pwd)
rt="$root/standalone-runtime"
proof="$root/standalone-proof"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
bash "$root/build-standalone-aot-envelope-assembly.sh" "$bootstrap" regenerated.S
cmp regenerated.S "$rt/studio-aot-envelope-generated.S"
cc="$llvm/aarch64-linux-android26-clang"
"$cc" -shared -nostdlib -Wl,--no-undefined,-z,max-page-size=16384 regenerated.S "$rt/studio-aot-byte.S" "$proof/aot-envelope-sink-offline.c" -o envelope.so
"$llvm/llvm-readelf" -d envelope.so > dynamic
if grep -q '(NEEDED)' dynamic; then echo 'Unexpected native loader dependency' >&2; exit 1; fi
"$cc" -Wall -Wextra -Werror -static regenerated.S "$rt/studio-aot-byte.S" \
    "$proof/aot-envelope-offline.c" "$proof/aot-envelope-sink-offline.c" "$proof/bionic-test-tls.S" -o envelope-test
(ulimit -s 256; timeout 30 "$qemu" ./envelope-test "$image")
