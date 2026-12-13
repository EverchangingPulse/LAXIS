#!/usr/bin/env bash
# Build the trusted installation shell once on the SDK build machine. Studio
# exports signed projects from it without running AAPT or D8 on the phone.
set -euo pipefail
profile=legacy
if [[ ${1:-} == --linked ]]; then profile=linked; shift; fi
if [[ ${1:-} == --prepare-linked ]]; then profile=prepare; shift; fi
root=$(cd "$(dirname "$0")/.." && pwd)
if [[ ${1:-} == --inspect-linked-assets ]]; then
    if (( $# != 3 )); then
        echo "Usage: $0 --inspect-linked-assets INPUTS.json LAXIS_BOOTSTRAP" >&2
        exit 2
    fi
    inputs=$(realpath -e -- "$2")
    bootstrap=$(realpath -e -- "$3")
    [[ -f "$inputs" && -x "$bootstrap" ]]
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    head -c 1048577 -- "$inputs" > "$work/snapshot"
    digest=$(sha256sum -- "$work/snapshot")
    cat "$root/lib/laxon.lxs" "$root/android/app/src/main/assets/docs/standalone-app-plan.lxs" \
        "$root/scripts/linked-standalone-manifest.lxs" > "$work/manifest-policy.lxs"
    "$bootstrap" call-task "$work/manifest-policy.lxs" linked-sdk-asset-requirements "$work/snapshot" "${digest%% *}"
    exit 0
fi
if [[ $profile == prepare && $# == 4 ]]; then
    inputs=$(realpath -e -- "$1")
    bootstrap=$(realpath -e -- "$2")
    sdk=$(realpath -e -- "$3")
    out=$(realpath -e -- "$(dirname -- "$4")")/$(basename -- "$4")
    [[ -f "$inputs" && -x "$bootstrap" && ! -e "$out" && ! -L "$out" ]]
elif [[ $profile != prepare && $# == 3 ]]; then
    sdk=$(realpath "$1")
    native=$(realpath "$2")
    out=$(realpath -m "$3")
    [[ -f "$native" && ! -e "$out" && "$out" == *.apk ]]
else
    echo "Usage: $0 [--linked] ANDROID_SDK ARM64_LIBLAXIS_APP_SO OUTPUT.apk" >&2
    echo "       $0 --prepare-linked INPUTS.json LAXIS_BOOTSTRAP ANDROID_SDK NEW_OUTPUT_DIRECTORY" >&2
    exit 2
fi
tools="$sdk/build-tools/35.0.0"
jar="$sdk/platforms/android-35/android.jar"
work=$(mktemp -d)
pending=
trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -rf -- "$pending"; fi' EXIT
cd "$root"
mkdir -p "$work/classes" "$work/dex"
mapfile -t sources < <(find android/standalone/src/main/java -type f -name '*.java' -print | sort)
if [[ $profile == linked ]]; then
    # The linked profile does not package app.lxs/app.lxc and must not
    # accept the historical standalone JNI library.
    LC_ALL=C "${READELF:-readelf}" --dyn-syms --wide "$native" > "$work/symbols"
    grep -Eq ' GLOBAL .*Java_org_nativelisp_app_LaxisAppActivity_nativeRenderLinked$' "$work/symbols"
    if grep -Eq 'Java_org_nativelisp_app_LaxisAppActivity_nativeRender(Compiled)?$' "$work/symbols"; then
        echo 'Linked standalone app cannot expose historical render entry points' >&2
        exit 1
    fi
    LC_ALL=C "${READELF:-readelf}" -d "$native" > "$work/dynamic"
    if grep 'NEEDED' "$work/dynamic" | grep -Eqv '\[(libc|libm|libdl)[.]so\]'; then
        echo 'Unexpected native-only app library dependency' >&2
        exit 1
    fi
fi
if [[ $profile != legacy ]]; then
    profile_source="$work/StandaloneBuildProfile.java"
    sed 's/LINKED_ONLY = false/LINKED_ONLY = true/' \
        android/standalone/src/main/java/org/nativelisp/app/StandaloneBuildProfile.java > "$profile_source"
    for index in "${!sources[@]}"; do
        if [[ "${sources[$index]}" == */StandaloneBuildProfile.java ]]; then
            sources[$index]="$profile_source"
        fi
    done
fi
[[ ${#sources[@]} -gt 0 ]]
manifest=android/standalone/AndroidManifest.xml
expected_package=org.nativelisp.laxis.template
if [[ $profile == prepare ]]; then
    # Capture once so the manifest and expected identity see the same bytes.
    head -c 1048577 -- "$inputs" > "$work/snapshot"
    cat lib/laxon.lxs android/app/src/main/assets/docs/standalone-app-plan.lxs \
        scripts/linked-standalone-manifest.lxs > "$work/manifest-policy.lxs"
    "$bootstrap" call-task "$work/manifest-policy.lxs" linked-sdk-manifest \
        "$work/snapshot" "$manifest" > "$work/AndroidManifest.xml"
    expected_package=$("$bootstrap" call-task "$work/manifest-policy.lxs" linked-sdk-package-id "$work/snapshot")
    manifest="$work/AndroidManifest.xml"
fi
java_home_bin=${JAVA_HOME:+$JAVA_HOME/bin/}
javac=("${java_home_bin}javac" --release 8)
jar_tool=("${java_home_bin}jar")
if ! command -v "${javac[0]}" >/dev/null; then
    # Some bundled Linux Java runtimes omit launch scripts but expose jdk.compiler.
    javac=("${java_home_bin}java" -m jdk.compiler/com.sun.tools.javac.Main -source 8 -target 8)
fi
if ! command -v "${jar_tool[0]}" >/dev/null; then
    jar_tool=("${java_home_bin}java" -m jdk.jartool/sun.tools.jar.Main)
fi
"${javac[@]}" -cp "$jar" -d "$work/classes" "${sources[@]}"
"${jar_tool[@]}" cf "$work/classes.jar" -C "$work/classes" .
"$tools/d8" --min-api 26 --lib "$jar" --output "$work/dex" "$work/classes.jar"
"$tools/aapt2" compile --dir android/standalone/res -o "$work/res.zip"
"$tools/aapt2" link -I "$jar" --manifest "$manifest" \
    --no-resource-deduping --no-resource-removal -o "$work/resources.apk" "$work/res.zip"
if [[ $profile == prepare ]]; then
    badging=$("$tools/aapt2" dump badging "$work/resources.apk")
    [[ $badging == *"package: name='$expected_package'"* ]]
    grep -q "launchable-activity: name='org.nativelisp.app.LaxisAppActivity'" <<<"$badging"
    if grep -q '^uses-permission:' <<<"$badging"; then
        echo 'Linked standalone SDK stage declared an unexpected permission' >&2
        exit 1
    fi
    pending=$(mktemp -d -- "$(dirname -- "$out")/.laxis-sdk.XXXXXXXX")
    install -m 0644 "$work/resources.apk" "$pending/platform-resources.zip"
    install -m 0644 "$work/dex/classes.dex" "$pending/classes.dex"
    digest=$(sha256sum -- "$work/snapshot")
    printf '(sha256 "%s")\n' "${digest%% *}" > "$pending/inputs-sha256.lxd"
    mv -nT -- "$pending" "$out"
    [[ ! -e "$pending" ]]
    pending=
    printf 'Prepared linked Android resources and launcher DEX: %s (no APK built)\n' "$out"
    exit 0
fi
python3 - "$work" "$native" "$profile" <<'PY'
import pathlib, struct, sys, zipfile
work, so = map(pathlib.Path,sys.argv[1:3])
profile = sys.argv[3]
h=so.read_bytes()[:64]
if h[:6] != b'\x7fELF\x02\x01' or struct.unpack_from('<H',h,18)[0] != 183:
    sys.exit('Expected ARM64 ELF for independent app template')
with zipfile.ZipFile(work/'resources.apk','a') as apk:
    apk.write(work/'dex/classes.dex','classes.dex',compress_type=zipfile.ZIP_STORED)
    apk.write(so,'lib/arm64-v8a/liblaxis_app.so',compress_type=zipfile.ZIP_DEFLATED)
    if profile == 'legacy':
        apk.writestr('assets/app.lxs',b'; unconfigured clean template\n')
    else:
        apk.writestr('assets/laxis-linked',b'LAXIS-LINKED-APP-1\n')
PY
"$tools/zipalign" -f -P 16 4 "$work/resources.apk" "$work/template.apk"
"$tools/zipalign" -c -P 16 4 "$work/template.apk"
badging=$("$tools/aapt2" dump badging "$work/template.apk")
grep -q "name='org.nativelisp.laxis.template'" <<<"$badging"
grep -q "launchable-activity: name='org.nativelisp.app.LaxisAppActivity'" <<<"$badging"
if grep -q '^uses-permission:' <<<"$badging"; then
    echo 'Standalone template must declare no permissions' >&2; exit 1
fi
cp -- "$work/template.apk" "$out"
