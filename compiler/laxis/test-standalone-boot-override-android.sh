#!/usr/bin/env bash
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; fi
llvm=$(realpath "$1") qemu=$(realpath "$2") bootstrap=$(realpath "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
rt="$root/standalone-runtime"
proof="$root/standalone-proof"
source="$root/../../android/app/src/main/assets/studio.lxs"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
bash "$root/build-standalone-boot-assembly.sh" "$bootstrap" "$work/generated.S"
cmp "$work/generated.S" "$rt/studio-boot-generated.S"
expected=$(python3 - "$source" <<'PY'
import sys
from pathlib import Path
source = Path(sys.argv[1]).read_bytes()
stamp = 14695981039346656037
for byte in source:
    stamp = ((stamp ^ byte) * 1099511628211) & ((1 << 64) - 1)
sys.stdout.write(f'(native-bundle-id {len(source)} "{stamp}")\n')
PY
printf .)
expected=${expected%.}
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static "$work/generated.S" \
    "$rt/studio-wire-buffer.S" "$proof/boot-override-offline.c" "$proof/bionic-test-tls.S" -o "$work/boot-test"
(ulimit -s 256; timeout 15 "$qemu" "$work/boot-test" "$source" "$expected")
echo 'PASS: compiled Studio upgrade preserves existing overrides and emits the same revision marker'
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static "$work/generated.S" \
    "$rt/studio-wire-buffer.S" "$rt/studio-boot-io.S" "$rt/workspace-read.S" \
    "$proof/boot-io-offline.c" "$proof/bionic-test-tls.S" \
    -Wl,--wrap=write,--wrap=renameat,--wrap=linkat -o "$work/boot-io-test"
(cd "$work"; ulimit -s 256; timeout 15 "$qemu" ./boot-io-test)
echo 'PASS: rooted upgrade file I/O, atomic saves, write fault recovery and no backup replacement'
