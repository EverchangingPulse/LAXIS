#!/usr/bin/env bash
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; fi
llvm=$(realpath "$1") qemu=$(realpath "$2") bootstrap=$(realpath "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
repo=$(cd -- "$root/../.." && pwd)
proof="$root/standalone-proof"
managed="$root/integrated/managed"
source="$repo/android/app/src/main/assets"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
{
    for unit in require 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-workspace; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    echo '(defn emit-read (source) (list true (arm64-standalone-workspace-assembly (read source))))'
} > compiler.lxs
emit() { "$qemu" "$bootstrap" call-task "$work/compiler.lxs" emit-read "$1"; }
path=$(sed -n 's/^[(]def layout-active-path "\([^"]*\)"[)]$/\1/p' "$source/studio.lxs")
test "$path" = ide/layout-active.lxd
grep -qF "(workspace-read workspace \"$path\" output capacity)" "$proof/startup-layout.lxs"
emit "$(cat "$proof/startup-layout.lxs")" > startup.S
reject() {
    if emit "$1" > bad.S 2> bad.log; then echo 'Unsafe standalone source accepted' >&2; exit 1; fi
    test ! -s bad.S
    grep -qF "$2" bad.log
}
prefix='(defn startup-layout-read ((d :workspace-directory) (b :writable-buffer) (n :i64)) :i64 '
reject "${prefix}(workspace-read d \"../layout.lxd\" b n))" 'Unsafe workspace literal path'
reject "${prefix}(workspace-read d \"/layout.lxd\" b n))" 'Unsafe workspace literal path'
reject "${prefix}(workspace-read d \"ide/layout?(bad)\" b n))" 'Unsafe workspace literal path'
reject "${prefix}(workspace-read d \"ide/layout.lxd\" n b))" 'Workspace arguments must use the declared roles'
reject "${prefix}(workspace-write d \"ide/layout.lxd\" b n))" 'Unsupported workspace capability'
mkdir -p cold saved/ide symbolic/ide
cp "$source/layout.lxd" shipped-layout
cp shipped-layout saved/ide/layout-active.lxd
ln -s ../../shipped-layout symbolic/ide/layout-active.lxd
cc="$llvm/aarch64-linux-android26-clang"
"$cc" -shared -nostdlib -Wl,--no-undefined,-z,max-page-size=16384 startup.S "$root/standalone-runtime/workspace-read.S" -lc -o startup.so
"$llvm/llvm-readelf" -h -lW -d --dyn-syms -W startup.so > layout.txt
grep -q AArch64 layout.txt
grep -qw laxis_startup_layout_read layout.txt
mapfile -t libs < <(sed -n 's/.*(NEEDED).*\[\([^]]*\)\].*/\1/p' layout.txt)
test "${#libs[@]}" = 1 && test "${libs[0]}" = libc.so
"$cc" -Wall -Wextra -Werror -static startup.S "$root/standalone-runtime/workspace-read.S" "$proof/startup-layout-offline.c" \
    "$proof/bionic-test-tls.S" -o startup-test
timeout 15 "$qemu" ./startup-test cold saved symbolic
echo 'PASS: compiled Studio startup read returns exact active-layout bytes via Bionic on ARM64'
