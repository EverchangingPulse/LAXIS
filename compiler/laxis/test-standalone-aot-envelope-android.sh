#!/usr/bin/env bash
set -euo pipefail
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
