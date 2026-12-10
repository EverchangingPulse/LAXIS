#!/usr/bin/env bash
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; fi
llvm=$(realpath "$1") qemu=$(realpath "$2") bootstrap=$(realpath "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
repo=$(cd -- "$root/../.." && pwd)
proof="$root/standalone-proof"
runtime="$root/standalone-runtime"
managed="$root/integrated/managed"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
{
    for unit in require 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    cat <<'LXS'
(defn emit-lex (source) (list true (arm64-standalone-i64-decision-assembly (read source))))
(defn emit-read (source) (list true (arm64-standalone-workspace-assembly (read source))))
LXS
} > compiler.lxs
"$qemu" "$bootstrap" call-task "$work/compiler.lxs" emit-lex "$(cat "$runtime/layout-lex-step.lxs")" > lex.S
"$qemu" "$bootstrap" call-task "$work/compiler.lxs" emit-read "$(cat "$proof/startup-layout.lxs")" > read.S
mkdir -p workspace/ide
layout="$work/workspace/ide/layout-active.lxd"
cp "$repo/android/app/src/main/assets/layout.lxd" "$layout"
"$qemu" "$bootstrap" call-task "$runtime/layout-lex-oracle.lxs" layout-counts "$layout" > expected.h
cc="$llvm/aarch64-linux-android26-clang"
objects=(lex.S read.S "$runtime/layout-lex-driver.S" "$runtime/workspace-read.S")
"$cc" -shared -nostdlib -Wl,--no-undefined,-z,max-page-size=16384 "${objects[@]}" -lc -o lex.so
"$llvm/llvm-readelf" -h -lW -d --dyn-syms -W lex.so > elf.txt
grep -q AArch64 elf.txt
grep -qw laxis_layout_lex elf.txt
mapfile -t libs < <(sed -n 's/.*(NEEDED).*\[\([^]]*\)\].*/\1/p' elf.txt)
test "${#libs[@]}" = 1 && test "${libs[0]}" = libc.so
awk '$1=="LOAD" {found=1; if ($NF!="0x4000") bad=1} END {exit (!found || bad)}' elf.txt
"$cc" -Wall -Wextra -Werror -I "$work" -static "${objects[@]}" "$runtime/layout-lex-offline.c" \
    "$proof/bionic-test-tls.S" -o layout-lex-test
timeout 15 "$qemu" ./layout-lex-test
cat expected.h
echo 'PASS: compiled LAXIS scans the real Studio layout through the native workspace read on ARM64'
