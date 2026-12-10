#!/usr/bin/env bash
set -euo pipefail
if (( $# != 2 )); then echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64" >&2; exit 2; fi
llvm=$(realpath "$1") qemu=$(realpath "$2")
root=$(cd -- "$(dirname -- "$0")" && pwd)
proof="$root/standalone-proof"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
mkdir -p files/project/deep
printf '(ok)\n\0XY' > files/project/source.lxs
cp files/project/source.lxs files/project/deep/source.lxs
: > files/empty.lxs
ln -s project/source.lxs files/link.lxs
ln -s project files/linkdir
mkfifo files/pipe.lxs
cc="$llvm/aarch64-linux-android26-clang"
"$cc" -shared -nostdlib -Wl,--no-undefined,-z,max-page-size=16384 "$root/standalone-runtime/workspace-read.S" -lc -o workspace.so
"$llvm/llvm-readelf" -h -lW -d --dyn-syms -W workspace.so > layout.txt
grep -q AArch64 layout.txt
grep -qw laxis_workspace_read layout.txt
mapfile -t libs < <(sed -n 's/.*(NEEDED).*\[\([^]]*\)\].*/\1/p' layout.txt)
test "${#libs[@]}" = 1 && test "${libs[0]}" = libc.so
awk '$1=="LOAD" {found=1; if ($NF!="0x4000") bad=1} END {exit (!found || bad)}' layout.txt
"$cc" -Wall -Wextra -Werror -static "$root/standalone-runtime/workspace-read.S" "$proof/workspace-read-offline.c" \
    "$proof/bionic-test-tls.S" -o workspace-test
timeout 15 "$qemu" ./workspace-test ./files
echo 'PASS: app-private workspace capability reads through Bionic, with no Java or C++ dependency'
