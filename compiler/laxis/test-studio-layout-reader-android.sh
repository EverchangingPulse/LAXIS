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
bash "$root/build-standalone-layout-data-assembly.sh" "$bootstrap" "$work"
for file in studio-layout-{lex,data}-generated.S; do cmp "$work/$file" "$rt/$file"; done
"$llvm/llvm-nm" --defined-only "$core" > "$work/symbols"
grep -q ' T laxis_reader_layout_emit_model$' "$work/symbols"
"$llvm/aarch64-linux-android26-clang++" -std=c++20 -DLAXIS_PORT_AOT -Wall -Wextra -Werror -O2 -static \
    -I "$repo/src" "$proof/studio-layout-reader-host.cpp" "$proof/bionic-test-tls.S" "$core" -o "$work/studio-layout-test"
assets="$repo/android/app/src/main/assets"
for mode in reference candidate; do
    mkdir -p "$work/$mode/src/lib" "$work/$mode/ide"
    cp "$repo"/lib/*.lxs "$work/$mode/src/lib/"
    cp "$assets/layout.lxd" "$work/$mode/ide/layout-bundled.lxd"
    timeout 110 "$qemu" "$work/studio-layout-test" "$mode" "$assets/studio.lxs" "$assets/layout.lxd" "$work/$mode" > "$work/$mode.out"
done
cmp "$work/reference.out" "$work/candidate.out"
echo 'PASS: Studio stock startup, 32 KiB Unicode/bracket preview/apply, malformed rejection, restart and wide legacy layout'
