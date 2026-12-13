#!/usr/bin/env bash
# Build the library for a Studio-generated snapshot on an authorized local SDK
# machine. No project source is evaluated and no APK is assembled or signed.
set -euo pipefail
require_laxis_only=false
if [[ ${1:-} == --require-laxis-only ]]; then require_laxis_only=true; shift; fi
if (( $# != 5 )); then
    echo "Usage: $0 [--require-laxis-only] INPUTS.json LAXIS_BOOTSTRAP ANDROID_SDK ANDROID_NDK NEW_OUTPUT_DIRECTORY" >&2
    exit 2
fi
inputs=$(realpath -e -- "$1")
bootstrap=$(realpath -e -- "$2")
sdk=$(realpath -e -- "$3")
ndk=$(realpath -e -- "$4")
out="$(realpath -e -- "$(dirname -- "$5")")/$(basename -- "$5")"
[[ -f "$inputs" && -f "$bootstrap" && ! -e "$out" && ! -L "$out" && -d "$(dirname -- "$out")" ]]
root=$(cd -- "$(dirname -- "$0")/.." && pwd)
cmake="$sdk/cmake/3.22.1/bin"
llvm="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin"
work=$(mktemp -d)
pending=
trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -rf -- "$pending"; fi' EXIT
mkdir "$work/sources"
python3 - "$inputs" "$work" <<'PY'
import hashlib
import json
import pathlib
import re
import sys

source, work = map(pathlib.Path, sys.argv[1:])
def require(yes, reason):
    if not yes:
        sys.exit(reason)

with source.open("rb") as stream:
    raw = stream.read(2097153)
require(0 < len(raw) <= 2097152, "Native build snapshot exceeds 2 MiB or is empty")
try:
    snapshot = json.loads(raw.decode("utf-8"))
except (ValueError, UnicodeDecodeError, RecursionError):
    sys.exit("Invalid native build snapshot JSON")
require(isinstance(snapshot, list) and len(snapshot) == 4 and snapshot[0] == "LAXIS-STANDALONE-INPUTS"
        and type(snapshot[1]) is int and snapshot[1] == 1, "Invalid native build snapshot header")
plan, units = snapshot[2:]
require(isinstance(plan, list) and len(plan) == 10 and plan[0] is True and isinstance(plan[9], list),
        "Invalid standalone build plan")
paths = plan[9]
require(isinstance(units, list) and 1 <= len(units) <= 64 and len(units) == len(paths)
        and isinstance(plan[7], str) and re.fullmatch(r"projects/[A-Za-z0-9][A-Za-z0-9_-]{0,39}/", plan[7])
        and isinstance(plan[8], str) and plan[8] == paths[-1] and plan[8].startswith(plan[7] + "src/"),
        "Invalid standalone entry or source directory")
count = 0
seen = set()
for i, (path, row) in enumerate(zip(paths, units)):
    require(isinstance(path, str) and 0 < len(path) <= 200 and path not in seen
            and re.fullmatch(r"(?:[A-Za-z0-9][A-Za-z0-9_.-]{0,63}/)+[A-Za-z0-9][A-Za-z0-9_.-]{0,59}[.]lxs", path)
            and path.startswith(("projects/", "modules/"))
            and isinstance(row, list) and len(row) == 2 and row[0] == path and isinstance(row[1], str),
            "Invalid or duplicate standalone source entry")
    seen.add(path)
    try:
        text = row[1].encode("utf-8")
    except UnicodeEncodeError:
        sys.exit("Invalid Unicode in standalone source")
    count += len(text) + 1
    require(b"\x00" not in text and 0 < len(text) and count <= 262144, "Invalid or oversized standalone source bundle")
    (work / "sources" / f"source_{i:03}.lxs").write_bytes(text)
(work / "snapshot.sha256").write_text(hashlib.sha256(raw).hexdigest(), encoding="ascii")
PY
cat > "$work/CMakeLists.txt" <<'CMAKE'
cmake_minimum_required(VERSION 3.22)
project(laxis_linked_standalone LANGUAGES C ASM)
include("${LAXIS_REPOSITORY}/compiler/laxis/android-runtime/components.cmake")
file(GLOB snapshot_sources "${CMAKE_CURRENT_SOURCE_DIR}/sources/*.lxs")
list(SORT snapshot_sources)
laxis_add_standalone_linked_app_library(app_launcher BOOTSTRAP "${LAXIS_BOOTSTRAP}" SOURCES ${snapshot_sources})
CMAKE
"$cmake/cmake" -G Ninja -DCMAKE_MAKE_PROGRAM="$cmake/ninja" \
    -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 \
    -DLAXIS_REPOSITORY="$root" -DLAXIS_BOOTSTRAP="$bootstrap" -S "$work" -B "$work/build"
if $require_laxis_only; then
    # Ninja expands the target closure without compiling or executing it.
    "$cmake/ninja" -C "$work/build" -t commands app_launcher > "$work/app-graph"
    "$bootstrap" call-task "$root/scripts/linked-standalone-native-gate.lxs" sdk-native-audit-graph "$work/app-graph"
fi
"$cmake/cmake" --build "$work/build" --target app_launcher
"$llvm/llvm-readelf" --dyn-syms --wide "$work/build/liblaxis_app.so" > "$work/symbols"
grep -Eq ' GLOBAL .*Java_org_nativelisp_app_LaxisAppActivity_nativeRenderLinked$' "$work/symbols"
if $require_laxis_only; then
    "$llvm/llvm-readelf" --file-header --dynamic --dyn-syms --wide "$work/build/liblaxis_app.so" > "$work/app-elf"
    "$bootstrap" call-task "$root/scripts/linked-standalone-native-gate.lxs" sdk-native-audit-elf "$work/app-elf"
fi
pending=$(mktemp -d -- "$(dirname -- "$out")/.laxis-linked.XXXXXXXX")
install -m 0644 "$work/build/liblaxis_app.so" "$pending/liblaxis_app.so"
if $require_laxis_only; then
    graph_digest=$(sha256sum -- "$work/app-graph")
    input_digest=$(cat "$work/snapshot.sha256")
    library_digest=$(sha256sum -- "$pending/liblaxis_app.so")
    printf '(lxd (kind standalone-apk-native-build-proof) (inputs-sha256 "%s") (library-sha256 "%s") (ninja-closure-sha256 "%s"))\n' \
        "$input_digest" "${library_digest%% *}" "${graph_digest%% *}" > "$pending/native-proof.lxd"
fi
python3 - "$work" "$pending" <<'PY'
import hashlib
import json
import pathlib
import sys
work, out = map(pathlib.Path, sys.argv[1:])
library = hashlib.sha256((out / "liblaxis_app.so").read_bytes()).hexdigest()
(out / "build.json").write_text(json.dumps({
    "format": "LAXIS-LINKED-APP-1",
    "architecture": "arm64-v8a",
    "inputsSha256": (work / "snapshot.sha256").read_text(encoding="ascii"),
    "librarySha256": library,
}, indent=2) + "\n", encoding="utf-8")
PY
mv -nT -- "$pending" "$out"
if [[ -e "$pending" ]]; then echo "Output appeared during build; nothing replaced" >&2; exit 1; fi
pending=
printf 'Linked ARM64 library and verified build hashes: %s\n' "$out"
