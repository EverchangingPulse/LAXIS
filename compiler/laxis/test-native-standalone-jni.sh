#!/usr/bin/env bash
# Verify the linked Android library and the launcher classes without building an APK.
set -euo pipefail
if (( $# != 4 )); then echo "Usage: $0 LAXIS_BOOTSTRAP ANDROID_SDK ANDROID_NDK JAVA_HOME" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
sdk=$(realpath -- "$2")
ndk=$(realpath -- "$3")
java=$(realpath -- "$4")
root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
cmake="$sdk/cmake/3.22.1/bin"
llvm="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin"
jar="$sdk/platforms/android-35/android.jar"
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
cat > project-entry.lxs <<'LXS'
(defn dispatch (event argument state)
    (list state (list "label" "Linked standalone")))
LXS
cat > CMakeLists.txt <<CMAKE
cmake_minimum_required(VERSION 3.22)
project(laxis_standalone_jni_check LANGUAGES C ASM)
include("$root/compiler/laxis/android-runtime/components.cmake")
laxis_add_standalone_linked_app_library(app_launcher BOOTSTRAP "$bootstrap" SOURCES "$w/project-entry.lxs")
CMAKE
"$cmake/cmake" -G Ninja -DCMAKE_MAKE_PROGRAM="$cmake/ninja" \
    -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -S "$w" -B "$w/build"
"$cmake/cmake" --build "$w/build" --target app_launcher
"$llvm/llvm-readelf" --dyn-syms --wide "$w/build/liblaxis_app.so" > symbols
"$llvm/llvm-readelf" -d "$w/build/liblaxis_app.so" > dynamic
grep -Eq ' GLOBAL .*Java_org_nativelisp_app_LaxisAppActivity_nativeRenderLinked$' symbols
if grep -Eq 'Java_org_nativelisp_app_LaxisAppActivity_native(Render(Compiled)?|(Create|Render|Close)LinkedSession)$' symbols ||
    grep 'NEEDED' dynamic | grep -Eqv '\[(libc|libm|libdl)[.]so\]'; then
    echo 'Default standalone library exposes a legacy/opt-in renderer or non-platform dependency' >&2
    exit 1
fi

app="$root/android/standalone/src/main/java/org/nativelisp/app"
mapfile -t sources < <(find "$app" -type f -name '*.java' ! -name StandaloneBuildProfile.java -print | sort)
mkdir legacy linked
"$java/bin/javac" --release 8 -cp "$jar" -d legacy "${sources[@]}" "$app/StandaloneBuildProfile.java"
sed 's/LINKED_ONLY = false/LINKED_ONLY = true/' "$app/StandaloneBuildProfile.java" > StandaloneBuildProfile.java
"$java/bin/javac" --release 8 -cp "$jar" -d linked "${sources[@]}" StandaloneBuildProfile.java
"$java/bin/javap" -p -c -classpath legacy org.nativelisp.app.LaxisAppActivity > legacy-bytecode
"$java/bin/javap" -p -c -classpath linked org.nativelisp.app.LaxisAppActivity > linked-bytecode
grep -Eq 'invoke.*StandaloneProgramAssets[.]render' legacy-bytecode
grep -Eq 'invokestatic.*nativeRenderLinked' linked-bytecode
if grep -Eq 'invoke.*StandaloneProgramAssets[.](render|load)|native(Create|Render|Close)LinkedSession' linked-bytecode; then
    echo 'Default linked Activity unexpectedly uses source assets or opt-in session JNI' >&2
    exit 1
fi
echo "PASS: ARM64 Android JNI uses the linked runtime and the linked Activity cannot fall back to source"
