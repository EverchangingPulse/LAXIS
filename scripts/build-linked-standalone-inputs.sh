#!/usr/bin/env bash
# Build the library for a Studio-generated snapshot on an authorized local SDK
# machine. No project source is evaluated and no APK is assembled or signed.
set -euo pipefail
require_laxis_only=false
retained_session=false
while (( $# )); do
    case $1 in
        --require-laxis-only) require_laxis_only=true; shift ;;
        --retained-session) retained_session=true; shift ;;
        *) break ;;
    esac
done
if (( $# != 5 )); then
    echo "Usage: $0 [--require-laxis-only] [--retained-session] INPUTS.json LAXIS_BOOTSTRAP ANDROID_SDK ANDROID_NDK NEW_OUTPUT_DIRECTORY" >&2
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
head -c 1048577 -- "$inputs" > "$work/snapshot"
snapshot_digest=$(sha256sum -- "$work/snapshot")
cat "$root/lib/laxon.lxs" "$root/android/app/src/main/assets/docs/standalone-app-plan.lxs" \
    "$root/scripts/linked-standalone-manifest.lxs" "$root/scripts/linked-standalone-source-snapshot.lxs" > "$work/snapshot-policy.lxs"
"$bootstrap" call-task "$work/snapshot-policy.lxs" linked-sdk-source-frames "$work/snapshot" > "$work/source-frames"
# Completed LAXIS validation precedes any file writes. Only numbered
# destinations are opened; source bytes cannot supply shell syntax or paths.
{
    IFS= read -r -d '' count
    [[ "$count" =~ ^([1-9]|[1-5][0-9]|6[0-4])$ ]]
    for (( index=0; index<count; index++ )); do
        IFS= read -r -d '' source_bytes
        printf -v filename 'source_%03d.lxs' "$index"
        printf '%s' "$source_bytes" > "$work/sources/$filename"
    done
    [[ $(od -An -v -tx1 | tr -d '[:space:]') == 0a ]]
} < "$work/source-frames"
# Static compiler analysis only: the staged program is never run. Use the
# result for the library and publish it for the matching Android launcher.
bash "$root/compiler/laxis/build-closed-source-assembly.sh" --boxed-app-profile \
    "$bootstrap" "$work/profile.lxd" "$work"/sources/*.lxs
case "$(cat "$work/profile.lxd")" in
    retained) retained_session=true ;;
    stateless) ;;
    *) echo "Compiler did not return a standalone runtime profile" >&2; exit 1 ;;
esac
cat > "$work/CMakeLists.txt" <<'CMAKE'
cmake_minimum_required(VERSION 3.22)
project(laxis_linked_standalone LANGUAGES C ASM)
include("${LAXIS_REPOSITORY}/compiler/laxis/android-runtime/components.cmake")
file(GLOB snapshot_sources "${CMAKE_CURRENT_SOURCE_DIR}/sources/*.lxs")
list(SORT snapshot_sources)
set(session_option)
if(LAXIS_RETAINED_SESSION)
    set(session_option RETAINED_SESSION)
endif()
laxis_add_standalone_linked_app_library(app_launcher ${session_option}
    BOOTSTRAP "${LAXIS_BOOTSTRAP}" SOURCES ${snapshot_sources})
CMAKE
"$cmake/cmake" -G Ninja -DCMAKE_MAKE_PROGRAM="$cmake/ninja" \
    -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 \
    -DLAXIS_REPOSITORY="$root" -DLAXIS_BOOTSTRAP="$bootstrap" -DLAXIS_RETAINED_SESSION="$retained_session" -S "$work" -B "$work/build"
if $require_laxis_only; then
    # Ninja expands the target closure without compiling or executing it.
    "$cmake/ninja" -C "$work/build" -t commands app_launcher > "$work/app-graph"
    "$bootstrap" call-task "$root/scripts/linked-standalone-native-gate.lxs" sdk-native-audit-graph "$work/app-graph"
fi
"$cmake/cmake" --build "$work/build" --target app_launcher
"$llvm/llvm-readelf" --dyn-syms --wide "$work/build/liblaxis_app.so" > "$work/symbols"
grep -Eq ' GLOBAL .*Java_org_nativelisp_app_LaxisAppActivity_nativeRenderLinked$' "$work/symbols"
if $retained_session; then
    for entry in Start Request Close; do
        grep -Eq " GLOBAL .*Java_org_nativelisp_app_LaxisAppActivity_native${entry}LinkedSession$" "$work/symbols"
    done
elif grep -Eq ' GLOBAL .*Java_org_nativelisp_app_LaxisAppActivity_native(Start|Request|Close)LinkedSession$' "$work/symbols"; then
    echo "Stateless export unexpectedly includes retained JNI" >&2; exit 1
fi
if $require_laxis_only; then
    "$llvm/llvm-readelf" --file-header --dynamic --dyn-syms --wide "$work/build/liblaxis_app.so" > "$work/app-elf"
    "$bootstrap" call-task "$root/scripts/linked-standalone-native-gate.lxs" sdk-native-audit-elf "$work/app-elf"
fi
pending=$(mktemp -d -- "$(dirname -- "$out")/.laxis-linked.XXXXXXXX")
install -m 0644 "$work/build/liblaxis_app.so" "$pending/liblaxis_app.so"
if $retained_session; then printf '%s\n' retained > "$pending/runtime-profile.lxd"
else printf '%s\n' stateless > "$pending/runtime-profile.lxd"; fi
if $require_laxis_only; then
    graph_digest=$(sha256sum -- "$work/app-graph")
    input_digest="${snapshot_digest%% *}"
    library_digest=$(sha256sum -- "$pending/liblaxis_app.so")
    printf '(lxd (kind standalone-apk-native-build-proof) (inputs-sha256 "%s") (library-sha256 "%s") (ninja-closure-sha256 "%s"))\n' \
        "$input_digest" "${library_digest%% *}" "${graph_digest%% *}" > "$pending/native-proof.lxd"
fi
library_digest=$(sha256sum -- "$pending/liblaxis_app.so")
"$bootstrap" call-task "$work/snapshot-policy.lxs" linked-sdk-build-receipt \
    "${snapshot_digest%% *}" "${library_digest%% *}" > "$pending/build.json"
mv -nT -- "$pending" "$out"
if [[ -e "$pending" ]]; then echo "Output appeared during build; nothing replaced" >&2; exit 1; fi
pending=
printf 'Linked ARM64 library and verified build hashes: %s\n' "$out"
