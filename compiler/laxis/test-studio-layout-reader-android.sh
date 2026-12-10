#!/usr/bin/env bash
set -euo pipefail
if (( $# < 4 || $# > 5 )); then echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP ANDROID_LISP_CORE_ARCHIVE [NATIVE_STARTUP]" >&2; exit 2; fi
llvm=$(realpath "$1") qemu=$(realpath "$2") bootstrap=$(realpath "$3") core=$(realpath "$4")
root=$(cd -- "$(dirname -- "$0")" && pwd)
repo=$(cd -- "$root/../.." && pwd)
rt="$root/standalone-runtime"
proof="$root/standalone-proof"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
bash "$root/build-standalone-layout-data-assembly.sh" "$bootstrap" "$work"
assets="$repo/android/app/src/main/assets"
cat "$root"/integrated/managed/*.lxs > "$work/layout-admission.lxs"
cat >> "$work/layout-admission.lxs" <<'LXS'
(defn layout_cutover_probe (path)
  (let ((form (read (read-text-file path))))
    (if (arm64-original-studio-layout-validation? form)
      (let ((program (arm64-compile-named-program form)))
        (if (list? program) (list true (text+ (at form 1) ": " (length program) " fields"))
                           (error "layout compiler did not emit a program")))
      (error "new layout definition did not match compiler admission"))))
LXS
python3 - "$assets/studio.lxs" "$work" <<'PYTEST'
from pathlib import Path
import sys
source = Path(sys.argv[1]).read_text()
for name, next_form in [("%layout-lxd-read", "(defn layout-validate"), ("layout-validate", "(def layout-current")]:
    start = source.index(f"(defn {name} (source)")
    stop = source.index(next_form, start)
    (Path(sys.argv[2]) / f"{name}.lxs").write_text(source[start:stop])
PYTEST
for name in '%layout-lxd-read' layout-validate; do
    "$bootstrap" call-task "$work/layout-admission.lxs" layout_cutover_probe "$work/$name.lxs"
done
for file in studio-layout-{lex,data}-generated.S; do cmp "$work/$file" "$rt/$file"; done
"$llvm/llvm-nm" --defined-only "$core" > "$work/symbols"
grep -q ' T laxis_reader_layout_emit_model$' "$work/symbols"
"$llvm/aarch64-linux-android26-clang++" -std=c++20 -DLAXIS_PORT_AOT -Wall -Wextra -Werror -O2 -static \
    -I "$repo/src" "$proof/studio-layout-reader-host.cpp" "$proof/bionic-test-tls.S" "$core" -Wl,--wrap=laxis_reader_layout_tree -o "$work/studio-layout-test"
modes=(reference candidate)
if (( $# == 5 )); then bundle=$(realpath "$5"); modes+=(native); fi
for mode in "${modes[@]}"; do
    mkdir -p "$work/$mode/src/lib" "$work/$mode/ide"
    cp "$repo"/lib/*.lxs "$work/$mode/src/lib/"
    cp "$assets/layout.lxd" "$work/$mode/ide/layout-bundled.lxd"
    arguments=("$mode" "$assets/studio.lxs" "$assets/layout.lxd" "$work/$mode")
    if [[ "$mode" == native ]]; then arguments+=("$bundle"); fi
    timeout 180 "$qemu" "$work/studio-layout-test" "${arguments[@]}" > "$work/$mode.out"
done
cmp "$work/reference.out" "$work/candidate.out"
if [[ -v bundle ]]; then
    cmp "$work/reference.out" "$work/native.out"
    echo 'PASS: authenticated native Studio image produces the same layout replies'
fi
echo 'PASS: Studio stock startup, 32 KiB Unicode/bracket preview/apply, malformed rejection, restart and wide legacy layout'
