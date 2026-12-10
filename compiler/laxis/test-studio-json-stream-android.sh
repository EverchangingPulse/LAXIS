#!/usr/bin/env bash
set -euo pipefail
if (( $# != 4 )); then echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP ANDROID_LISP_CORE_ARCHIVE" >&2; exit 2; fi
llvm=$(realpath "$1") qemu=$(realpath "$2") bootstrap=$(realpath "$3") core=$(realpath "$4")
root=$(cd -- "$(dirname -- "$0")" && pwd)
repo=$(cd -- "$root/../.." && pwd)
rt="$root/standalone-runtime"
proof="$root/standalone-proof"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
bash "$root/build-standalone-json-stream-assembly.sh" "$bootstrap" "$work/generated.S"
cmp "$work/generated.S" "$rt/studio-json-stream-generated.S"
"$llvm/llvm-nm" --defined-only "$core" > "$work/symbols"
grep -q ' T laxis_reader_stream_json_encode$' "$work/symbols"
"$llvm/aarch64-linux-android26-clang++" -std=c++20 -DLAXIS_PORT_AOT -Wall -Wextra -Werror -O2 -static \
    -I "$repo/src" "$proof/studio-json-stream-host.cpp" "$proof/bionic-test-tls.S" "$core" -o "$work/studio-json-test"
mkdir -p "$work/workspace/src/lib" "$work/workspace/ide"
cp "$repo"/lib/*.lxs "$work/workspace/src/lib/"
cp "$repo/android/app/src/main/assets/layout.lxd" "$work/workspace/ide/layout-stock.lxd"
timeout 90 "$qemu" "$work/studio-json-test" "$repo/android/app/src/main/assets/studio.lxs" "$work/workspace"
