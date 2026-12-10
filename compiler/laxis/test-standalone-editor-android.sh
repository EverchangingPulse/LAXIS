#!/usr/bin/env bash
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; fi
llvm=$(realpath "$1") qemu=$(realpath "$2") bootstrap=$(realpath "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
rt="$root/standalone-runtime"
proof="$root/standalone-proof"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
bash "$root/build-standalone-editor-assembly.sh" "$bootstrap" "$work/regenerated.S"
cmp "$work/regenerated.S" "$rt/editor-delimiter-generated.S"
bash "$root/build-standalone-inline-assembly.sh" "$bootstrap" "$work/regenerated-inline.S"
cmp "$work/regenerated-inline.S" "$rt/editor-inline-generated.S"
cc="$llvm/aarch64-linux-android26-clang"
src=("$rt/editor-delimiter-generated.S" "$rt/editor-buffers.S" "$rt/editor-jni.S" "$rt/studio-wire-buffer.S"
     "$rt/editor-inline-generated.S" "$rt/editor-inline-request.S" "$rt/editor-inline-events.S"
     "$rt/editor-inline-nodes.S" "$rt/value-arena.S" "$rt/layout-lexeme.S")
"$cc" -shared -nostdlib -Wl,--no-undefined,-z,max-page-size=16384 "${src[@]}" -lc -o liblaxis_editor.so
"$llvm/llvm-readelf" -h -lW -d --dyn-syms -W liblaxis_editor.so > elf.txt
grep -q AArch64 elf.txt
grep -qw Java_org_nativelisp_studio_EditorAnalysis_nativeEditorAnalyze elf.txt
grep -qw Java_org_nativelisp_studio_EditorAnalysis_nativeInlineSuggestion elf.txt
mapfile -t libs < <(sed -n 's/.*(NEEDED).*\[\([^]]*\)\].*/\1/p' elf.txt)
test "${#libs[@]}" = 1 && test "${libs[0]}" = libc.so
awk '$1=="LOAD" {found=1; if ($NF!="0x4000") bad=1} END {exit (!found || bad)}' elf.txt
"$cc" -D_GNU_SOURCE -Wall -Wextra -Werror -static "${src[@]}" "$proof/editor-delimiter-offline.c" "$proof/bionic-test-tls.S" -o editor-test
(ulimit -s 256; timeout 15 "$qemu" ./editor-test)
echo 'PASS: editor JNI call uses only compiled LAXIS and Bionic, including UTF-16 and bounded source/response'
