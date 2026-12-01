#!/usr/bin/env bash
set -Eeuo pipefail

source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
trap 'build_on_exit "$?" "$BASH_COMMAND" "$LINENO"' EXIT
fail() { build_fail "$@"; }
: "${PREFIX:?Run this script in Termux on Android}"
[[ $(uname -m) == aarch64 ]] || fail 'This preview targets arm64-v8a.'
DEVICE_TEST=false
BUNDLE_GIT=${BUNDLE_GIT:-1}
if [[ $BUNDLE_GIT == 1 ]]; then command -v git >/dev/null || fail "Install Git in Termux: pkg install git ca-certificates"; fi
if [[ ${1:-} == --device-test ]]; then DEVICE_TEST=true; shift; fi
PROJECT=${1:-$(cd "$(dirname "$0")/.." && pwd)}
[[ -f "$PROJECT/CMakeLists.txt" && -f "$PROJECT/android/app/src/main/cpp/bridge.cpp" ]] || fail "Project not found: $PROJECT"
PROJECT=$(cd "$PROJECT" && pwd)
DOWNLOADS=${DOWNLOADS:-$HOME/storage/downloads}
[[ -d "$DOWNLOADS" ]] || fail 'Run termux-setup-storage first.'
OUT="$PROJECT/android/termux-build"
CACHE="$HOME/.cache/native-lisp-android-sdk"
mkdir -p "$OUT" "$CACHE"
export BUILD_REPORT_PATH="$OUT/apk-build-report.txt"
exec > >(tee "$BUILD_REPORT_PATH") 2>&1
for tool in clang++ cmake ninja java javac jar keytool aapt2 apksigner curl unzip zip patchelf; do
    command -v "$tool" >/dev/null || fail "Missing tool $tool; install the Termux prerequisites."
done
if command -v llvm-readelf >/dev/null; then READELF=llvm-readelf; elif command -v readelf >/dev/null; then READELF=readelf; else fail 'Missing readelf; install llvm or binutils.'; fi
require_aarch64() {
    local binary=$1 header
    header=$(LC_ALL=C "$READELF" -h "$binary") || fail "Cannot read ELF header: $binary"
    if ! grep -Eiq '^[[:space:]]*Machine:[[:space:]]*(EM_)?AArch64[[:space:]]*$' <<< "$header"; then
        printf '%s\n' "$header" >&2
        fail "Unexpected ELF architecture: $binary"
    fi
}
[[ -f "$PREFIX/include/boost/multiprecision/cpp_int.hpp" ]] || fail 'Install boost-headers.'
JDK=${JAVA_HOME:-$(dirname "$(dirname "$(realpath "$(command -v javac)")")")}
[[ -f "$JDK/include/jni.h" ]] || fail "Cannot find JNI headers in $JDK/include"
JNI_FLAGS="-I$JDK/include"
if [[ -f "$JDK/include/linux/jni_md.h" ]]; then JNI_FLAGS+=" -I$JDK/include/linux"; elif [[ ! -f "$JDK/include/jni_md.h" ]]; then fail 'JNI platform headers missing.'; fi
echo 'Pre-build host/Termux shell and tool-executor tests (not Android app UID or live API):'
bash "$PROJECT/scripts/test-chat-tools-host.sh"
bash "$PROJECT/scripts/test-chat-auth-host.sh"
SRC="$PROJECT/android/app/src/main"
SDK_JAR=${ANDROID_JAR:-$CACHE/android-35/android.jar}
R8=${R8_JAR:-$CACHE/r8.jar}
fetch() {
    local url=$1 dest=$2
    curl --fail --location --retry 2 --connect-timeout 30 -o "$dest.part" "$url"
    mv "$dest.part" "$dest"
}
if [[ ! -f "$SDK_JAR" ]]; then
    echo 'Obtaining official Android API 35 platform archive...'
    platform_zip="$DOWNLOADS/platform-35_r02.zip"
    if [[ ! -f "$platform_zip" ]]; then
        platform_zip="$CACHE/platform-35_r02.zip"
        [[ -f "$platform_zip" ]] || fetch https://dl.google.com/android/repository/platform-35_r02.zip "$platform_zip"
    fi
    member=$(unzip -Z1 "$platform_zip" | grep -E '(^|/)android\.jar$' | head -n 1)
    [[ -n "$member" ]] || fail 'android.jar not found in platform archive.'
    mkdir -p "$(dirname "$SDK_JAR")"
    unzip -p "$platform_zip" "$member" > "$SDK_JAR.part"
    mv "$SDK_JAR.part" "$SDK_JAR"
fi
if [[ ! -f "$R8" ]]; then
    echo 'Obtaining D8 from the official Android command-line tools archive...'
    cli_zip="$DOWNLOADS/commandlinetools-linux-15859902_latest.zip"
    if [[ ! -f "$cli_zip" ]]; then
        cli_zip="$CACHE/commandlinetools-linux-15859902_latest.zip"
        [[ -f "$cli_zip" ]] || fetch https://dl.google.com/android/repository/commandlinetools-linux-15859902_latest.zip "$cli_zip"
    fi
    mkdir -p "$(dirname "$R8")"
    unzip -p "$cli_zip" cmdline-tools/lib/r8.jar > "$R8.part"
    mv "$R8.part" "$R8"
fi
unzip -tq "$SDK_JAR" >/dev/null
java -cp "$R8" com.android.tools.r8.D8 --version
echo "Checking all Java sources against the actual Android SDK before native compilation. "
mkdir -p "$OUT/classes"
find "$OUT/classes" -type f -name '*.class' -delete
mapfile -t sources < <(find "$SRC/java" -name '*.java' -type f)
javac --release 8 -classpath "$SDK_JAR" -d "$OUT/classes" "${sources[@]}"
jar cf "$OUT/classes.jar" -C "$OUT/classes" .
printf 'Building on Android %s / %s\n' "$(getprop ro.build.version.release)" "$(uname -m)"
clang++ --version
cmake -S "$SRC/cpp" -B "$OUT/native" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_SKIP_RPATH=ON -DBOOST_INCLUDE_DIR="$PREFIX/include" \
    "-DCMAKE_CXX_FLAGS=$JNI_FLAGS" \
    -DCMAKE_SHARED_LINKER_FLAGS=-Wl,-z,max-page-size=16384
source "$PROJECT/scripts/native-build-cache.sh"
build_native_targets "$PROJECT" "$OUT/native" "${BUILD_JOBS:-2}"
NATIVE="$OUT/native/liblisp_studio.so"
[[ -f "$NATIVE" ]] || fail 'Native library not generated.'
require_aarch64 "$NATIVE"
STAGING="$OUT/staging"
mkdir -p "$OUT/classes" "$OUT/dex" "$STAGING/lib/arm64-v8a"
cp "$NATIVE" "$STAGING/lib/arm64-v8a/"
CLI="$OUT/native/core/libnativelisp_cli.so"
[[ -f "$CLI" ]] || fail 'Native Lisp executable not generated.'
require_aarch64 "$CLI"
echo 'Testing isolated macro expansion before IDE integration:'
bash "$PROJECT/scripts/test-macro-isolation.sh" "$CLI"
bash "$PROJECT/scripts/test-laxis-project.sh" "$CLI"
echo 'Testing native device capability isolation and live IDE replacement:'
cmake --build "$OUT/native" --target lisp_device_tests lisp_ide_reload_tests --parallel "${BUILD_JOBS:-2}"
"$OUT/native/core/lisp_device_tests"
"$OUT/native/core/lisp_ide_reload_tests" "$SRC/assets/studio.lisp"
echo 'Testing the newly compiled Lisp CLI through persistent shell sessions:' 
bash "$PROJECT/scripts/test-chat-tools-host.sh" "$CLI"
"$CLI" run "$PROJECT/lib/assistant.lisp" "$PROJECT/tests/assistant.lisp"
"$CLI" run "$PROJECT/lib/assistant.lisp" "$PROJECT/tests/assistant-budgeted.lisp"
"$CLI" run "$PROJECT/tests/unicode.lisp"
"$CLI" run "$PROJECT/lib/assistant.lisp" "$PROJECT/tests/agent-team.lisp"
bash "$PROJECT/scripts/test-meta.sh" "$CLI"
bash "$PROJECT/scripts/test-meta-extended.sh" "$CLI"
bash "$PROJECT/scripts/test-meta-advanced.sh" "$CLI"
python3 "$PROJECT/scripts/test-stdlib-seeds.py"
bash "$PROJECT/scripts/test-indexed-data.sh" "$CLI"
bash "$PROJECT/scripts/test-collections.sh" "$CLI"
if command -v git >/dev/null; then bash "$PROJECT/scripts/test-git-host.sh" "$CLI"; fi
cp "$CLI" "$STAGING/lib/arm64-v8a/"
# Only Android public system libraries are left external; package other required Termux libraries.
bundle_dependencies() {
    local library=$1 dep dest packaged
    local deps original_needed cleaned_needed
    deps=$("$READELF" -d "$library")
    if grep -Eq '\((RPATH|RUNPATH)\)' <<< "$deps"; then
        echo "Removing build-environment search path from staged $(basename "$library")"
        grep -E '\((RPATH|RUNPATH)\)' <<< "$deps"
        original_needed=$(sed -n 's/.*(NEEDED).*\[\([^]]*\)\].*/\1/p' <<< "$deps")
        patchelf --page-size 16384 --remove-rpath "$library"
        deps=$("$READELF" -d "$library")
        if grep -Eq '\((RPATH|RUNPATH)\)' <<< "$deps"; then fail "Runtime search path remains in $library"; fi
        cleaned_needed=$(sed -n 's/.*(NEEDED).*\[\([^]]*\)\].*/\1/p' <<< "$deps")
        [[ "$original_needed" == "$cleaned_needed" ]] || fail "ELF dependency list changed unexpectedly: $library"
    fi
    while IFS= read -r dep; do
        [[ -n "$dep" ]] || continue
        case "$dep" in
            libc.so|libm.so|libdl.so|liblog.so|libandroid.so|libz.so) continue ;;
            */*) fail "Non-portable absolute library dependency: $dep" ;;
        esac
        packaged="$dep"
        if [[ $dep != *.so ]]; then
            [[ $dep == *.so.* ]] || fail "Unsupported native dependency filename: $dep"
            packaged="${dep}.so"
            patchelf --page-size 16384 --replace-needed "$dep" "$packaged" "$library"
        fi
        dest="$STAGING/lib/arm64-v8a/$packaged"
        [[ -f "$dest" ]] && continue
        [[ -f "$PREFIX/lib/$dep" ]] || fail "Missing native dependency: $dep"
        cp -L "$PREFIX/lib/$dep" "$dest"
        if [[ $packaged != "$dep" ]]; then patchelf --page-size 16384 --set-soname "$packaged" "$dest"; fi
        bundle_dependencies "$dest"
    done < <(sed -n 's/.*(NEEDED).*\[\([^]]*\)\].*/\1/p' <<< "$deps")
}
# Remove only stale files generated by this packaging script.
find "$STAGING/lib/arm64-v8a" -maxdepth 1 -type f ! -name liblisp_studio.so ! -name libnativelisp_cli.so -delete
bundle_dependencies "$STAGING/lib/arm64-v8a/liblisp_studio.so"
bundle_dependencies "$STAGING/lib/arm64-v8a/libnativelisp_cli.so"
if [[ $BUNDLE_GIT == 1 ]]; then
    GIT_EXE=$(command -v git)
    GIT_HTTPS=$(git --exec-path)/git-remote-https
    [[ -f "$GIT_HTTPS" ]] || fail 'Git HTTPS transport missing. Install full Termux git package.'
    cp -L "$GIT_EXE" "$STAGING/lib/arm64-v8a/libnativelisp_git.so"
    cp -L "$GIT_HTTPS" "$STAGING/lib/arm64-v8a/libnativelisp_git_https.so"
    for gitlib in libnativelisp_git.so libnativelisp_git_https.so; do
        require_aarch64 "$STAGING/lib/arm64-v8a/$gitlib"
        bundle_dependencies "$STAGING/lib/arm64-v8a/$gitlib"
    done
    CA_FILE=${GIT_CA_FILE:-$PREFIX/etc/tls/cert.pem}
    [[ -s "$CA_FILE" ]] || fail 'CA bundle missing. Install ca-certificates or set GIT_CA_FILE.'
    mkdir -p "$STAGING/assets"
    cp -L "$CA_FILE" "$STAGING/assets/git-ca.pem"
    bash "$PROJECT/scripts/test-staged-git.sh" "$STAGING/lib/arm64-v8a" "$STAGING/assets/git-ca.pem"
    echo 'Staged Git and HTTPS helper. App-UID execution still requires Android verification.'
else
    rm -f "$STAGING/assets/git-ca.pem"
    echo 'Git disabled for this build (BUNDLE_GIT=0).'
fi
for library in "$STAGING/lib/arm64-v8a/"*.so; do
    echo "Packaged native library: $(basename "$library")"
    "$READELF" -d "$library" | grep NEEDED || true
    "$READELF" -lW "$library" | grep LOAD || true
done
find "$OUT/dex" "$STAGING" -maxdepth 1 -type f -name 'classes*.dex' -delete
java -cp "$R8" com.android.tools.r8.D8 --lib "$SDK_JAR" --min-api 30 --output "$OUT/dex" "$OUT/classes.jar"
cp "$OUT/dex/"classes*.dex "$STAGING/"
# The original activity and package are unchanged. Extract native libraries at install time.
sed -e 's|<manifest xmlns:android="http://schemas.android.com/apk/res/android">|<manifest xmlns:android="http://schemas.android.com/apk/res/android" package="org.nativelisp.studio" android:versionCode="41" android:versionName="0.23.9-preview">|' \
    -e 's|<application |<application android:debuggable="true" android:extractNativeLibs="true" |' \
    "$SRC/AndroidManifest.xml" > "$OUT/AndroidManifest.xml"
rm -f "$OUT/unsigned.apk" "$OUT/aligned.apk" "$OUT/native-lisp-studio-debug.apk"
echo "AAPT2 version: $(aapt2 version 2>&1)"
LINK_TARGET=35
RESOURCE_STAGE="$OUT/laxis-res"
rm -rf "$RESOURCE_STAGE"
mkdir -p "$RESOURCE_STAGE/drawable-nodpi"
cp -R "$SRC/res/." "$RESOURCE_STAGE/"
cp "$PROJECT/branding/laxis-logo.png" "$RESOURCE_STAGE/drawable-nodpi/laxis_artwork.png"
cp "$PROJECT/branding/laxis-launcher-preview.png" "$RESOURCE_STAGE/drawable-nodpi/laxis_launcher.png"
rm -f "$OUT/laxis-res.zip"
aapt2 compile --no-crunch --dir "$RESOURCE_STAGE" -o "$OUT/laxis-res.zip"
link_resources() {
    aapt2 link -I "$1" --manifest "$OUT/AndroidManifest.xml" --min-sdk-version 30 --target-sdk-version "$2" -o "$OUT/unsigned.apk" "$OUT/laxis-res.zip"
}
if link_resources "$SDK_JAR" 35; then
    echo 'Resource linking succeeded with API 35.'
else
    echo 'API 35 resource linking failed; trying official API 34 resources for this local debug build.'
    LINK_TARGET=34
    LINK_JAR="$CACHE/android-34/android.jar"
    if [[ ! -f "$LINK_JAR" ]]; then
        platform34_zip="$DOWNLOADS/platform-34-ext7_r03.zip"
        if [[ ! -f "$platform34_zip" ]]; then
            platform34_zip="$CACHE/platform-34-ext7_r03.zip"
            [[ -f "$platform34_zip" ]] || fetch https://dl.google.com/android/repository/platform-34-ext7_r03.zip "$platform34_zip"
        fi
        member34=$(unzip -Z1 "$platform34_zip" | grep -E '(^|/)android\.jar$' | head -n 1)
        [[ -n "$member34" ]] || fail 'API 34 android.jar not found in platform archive.'
        mkdir -p "$(dirname "$LINK_JAR")"
        unzip -p "$platform34_zip" "$member34" > "$LINK_JAR.part"
        unzip -tq "$LINK_JAR.part" >/dev/null
        mv "$LINK_JAR.part" "$LINK_JAR"
    fi
    unzip -tq "$LINK_JAR" >/dev/null
    rm -f "$OUT/unsigned.apk"
    link_resources "$LINK_JAR" 34 || fail 'API 34 resource linking also failed. Send this report and aapt2 version.'
fi
printf 'APK manifest target SDK: %s\n' "$LINK_TARGET"
mkdir -p "$STAGING/assets"
cmp "$PROJECT/ide/layout.lisp" "$SRC/assets/layout.lisp" || fail "Packaged layout source is out of sync."
cp "$SRC/assets/studio.lisp" "$SRC/assets/layout.lisp" "$STAGING/assets/"
rm -rf "$STAGING/assets/docs"
cp -r "$SRC/assets/docs" "$STAGING/assets/docs"
rm -rf "$STAGING/assets/compiled"
mkdir -p "$STAGING/assets/compiled"
bash "$PROJECT/scripts/compile-libraries.sh" "$CLI" "$STAGING/assets/compiled"
(cd "$STAGING" && zip -q -9 "$OUT/unsigned.apk" classes*.dex lib/arm64-v8a/*.so assets/studio.lisp assets/layout.lisp assets/docs/* assets/compiled/* && if [[ -f assets/git-ca.pem ]]; then zip -q -9 "$OUT/unsigned.apk" assets/git-ca.pem; fi)
APK_TO_SIGN="$OUT/unsigned.apk"
if command -v zipalign >/dev/null; then
    zipalign -f 4 "$APK_TO_SIGN" "$OUT/aligned.apk"
    APK_TO_SIGN="$OUT/aligned.apk"
else
    echo 'zipalign not available; native libraries are compressed and extracted at install time.'
fi
KEYSTORE=${LISP_KEYSTORE:-$OUT/debug.keystore}
if [[ ! -f "$KEYSTORE" ]]; then
    previous="$HOME/native-lisp-v06/android/termux-build/debug.keystore"
    [[ -f "$previous" ]] || fail 'Original debug signing key missing. Set LISP_KEYSTORE to the existing debug.keystore; do not generate a different key for an installed app.'
    install -m 600 "$previous" "$KEYSTORE"
fi
APK="$OUT/native-lisp-studio-debug.apk"
apksigner sign --ks "$KEYSTORE" --ks-key-alias androiddebugkey --ks-pass pass:android --key-pass pass:android --out "$APK" "$APK_TO_SIGN"
apksigner verify --verbose --print-certs "$APK"
unzip -tq "$APK"
unzip -Z1 "$APK" > "$OUT/apk-files.txt"
grep -Eq '^res/drawable[^/]*/laxis_launcher\.png
unzip -p "$APK" assets/studio.lisp | cmp - "$SRC/assets/studio.lisp" || fail "Packaged IDE source differs from the current source."
unzip -p "$APK" assets/layout.lisp | cmp - "$PROJECT/ide/layout.lisp" || fail "Packaged layout differs from the current layout."
if badging=$(aapt2 dump badging "$APK"); then
    printf '%s\n' "$badging"
    grep -Fq "name='org.nativelisp.studio' versionCode='41' versionName='0.23.9-preview'" <<< "$badging" || fail "APK package or version differs from this release."
    grep -Fq "application-label:'LAXIS'" <<< "$badging" || fail "APK label is not LAXIS."
else
    echo "Warning: AAPT2 badging inspection failed; APK signature and embedded layout/source were verified."
fi
cp "$APK" "$DOWNLOADS/native-lisp-studio-v239-debug.apk"
printf '\nAPK generated and signature verified: %s/native-lisp-studio-v239-debug.apk\n' "$DOWNLOADS"
printf 'SHA-256: '; sha256sum "$APK"
printf 'Report: %s/apk-build-report.txt\n' "$OUT"

if [[ $DEVICE_TEST == true ]]; then
    echo 'APK built. The following gate requires installing it and running the diagnostic inside the IDE.'
    bash "$PROJECT/scripts/test-ide-device.sh"
else
    echo 'Live Android filesystem and ChatGPT API tests: NOT RUN. To run them after installing, use bash scripts/test-ide-device.sh.'
fi
 "$OUT/apk-files.txt" || fail "APK launcher logo is missing."
grep -Eq '^res/drawable[^/]*/laxis_artwork\.png
unzip -p "$APK" assets/studio.lisp | cmp - "$SRC/assets/studio.lisp" || fail "Packaged IDE source differs from the current source."
unzip -p "$APK" assets/layout.lisp | cmp - "$PROJECT/ide/layout.lisp" || fail "Packaged layout differs from the current layout."
if badging=$(aapt2 dump badging "$APK"); then
    printf '%s\n' "$badging"
    grep -Fq "name='org.nativelisp.studio' versionCode='41' versionName='0.23.9-preview'" <<< "$badging" || fail "APK package or version differs from this release."
    grep -Fq "application-label:'LAXIS'" <<< "$badging" || fail "APK label is not LAXIS."
else
    echo "Warning: AAPT2 badging inspection failed; APK signature and embedded layout/source were verified."
fi
cp "$APK" "$DOWNLOADS/native-lisp-studio-v239-debug.apk"
printf '\nAPK generated and signature verified: %s/native-lisp-studio-v239-debug.apk\n' "$DOWNLOADS"
printf 'SHA-256: '; sha256sum "$APK"
printf 'Report: %s/apk-build-report.txt\n' "$OUT"

if [[ $DEVICE_TEST == true ]]; then
    echo 'APK built. The following gate requires installing it and running the diagnostic inside the IDE.'
    bash "$PROJECT/scripts/test-ide-device.sh"
else
    echo 'Live Android filesystem and ChatGPT API tests: NOT RUN. To run them after installing, use bash scripts/test-ide-device.sh.'
fi
 "$OUT/apk-files.txt" || fail "APK original LAXIS artwork is missing."
unzip -p "$APK" assets/studio.lisp | cmp - "$SRC/assets/studio.lisp" || fail "Packaged IDE source differs from the current source."
unzip -p "$APK" assets/layout.lisp | cmp - "$PROJECT/ide/layout.lisp" || fail "Packaged layout differs from the current layout."
if badging=$(aapt2 dump badging "$APK"); then
    printf '%s\n' "$badging"
    grep -Fq "name='org.nativelisp.studio' versionCode='41' versionName='0.23.9-preview'" <<< "$badging" || fail "APK package or version differs from this release."
    grep -Fq "application-label:'LAXIS'" <<< "$badging" || fail "APK label is not LAXIS."
else
    echo "Warning: AAPT2 badging inspection failed; APK signature and embedded layout/source were verified."
fi
cp "$APK" "$DOWNLOADS/native-lisp-studio-v239-debug.apk"
printf '\nAPK generated and signature verified: %s/native-lisp-studio-v239-debug.apk\n' "$DOWNLOADS"
printf 'SHA-256: '; sha256sum "$APK"
printf 'Report: %s/apk-build-report.txt\n' "$OUT"

if [[ $DEVICE_TEST == true ]]; then
    echo 'APK built. The following gate requires installing it and running the diagnostic inside the IDE.'
    bash "$PROJECT/scripts/test-ide-device.sh"
else
    echo 'Live Android filesystem and ChatGPT API tests: NOT RUN. To run them after installing, use bash scripts/test-ide-device.sh.'
fi
