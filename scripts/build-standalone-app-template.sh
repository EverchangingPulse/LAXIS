#!/usr/bin/env bash
# Build the trusted installation shell once on the SDK build machine. Studio
# exports signed projects from it without running AAPT or D8 on the phone.
# TRUSTED_CAPTURE is the SDK machine runner for the ARM64 executable generated
# by --studio-sdk-asset-owner. This mode prepares resources/DEX, never an APK.
set -euo pipefail
profile=legacy
retained=()
if [[ ${1:-} == --retained-session ]]; then retained=(--retained-session); shift; fi
if [[ ${1:-} == --linked ]]; then profile=linked; shift; fi
if [[ ${1:-} == --prepare-linked ]]; then profile=prepare; shift; fi
if [[ ${1:-} == --prepare-linked-assets ]]; then profile=prepare-assets; shift; fi
root=$(cd "$(dirname "$0")/.." && pwd)
verify_captured_hashes() {
    local index="$1" payloads="$2" expected="$3" records
    records=$(grep -c . -- "$index" || :)
    if [[ "$records" != "$expected" ]]; then
        echo 'Native asset checksum count does not match the capture plan' >&2
        return 1
    fi
    # call-task terminates even an empty textual result with one LF.
    if [[ "$expected" == 0 ]]; then
        [[ ! -s "$index" || $(head -c 2 -- "$index" | od -An -v -tx1 | tr -d '[:space:]') == 0a ]]
        return
    fi
    (cd -- "$payloads" && sha256sum --quiet --strict -c "$index")
}
if [[ ${1:-} == --unsigned-linked-apk ]]; then
    if (( $# != 8 )); then
        echo "Usage: $0 --unsigned-linked-apk INPUTS.json LAXIS_BOOTSTRAP ANDROID_SDK ANDROID_NDK WORKSPACE TRUSTED_CAPTURE NEW_OUTPUT.apk" >&2
        exit 2
    fi
    inputs=$(realpath -e -- "$2")
    bootstrap=$(realpath -e -- "$3")
    sdk=$(realpath -e -- "$4")
    out=$(realpath -e -- "$(dirname -- "$8")")/$(basename -- "$8")
    [[ -f "$inputs" && -x "$bootstrap" && "$out" == *.apk && ! -e "$out" && ! -L "$out" ]]
    pending=$(mktemp -d -- "$(dirname -- "$out")/.laxis-archive.XXXXXXXX")
    trap 'rm -rf -- "$pending"' EXIT
    head -c 1048577 -- "$inputs" > "$pending/input-snapshot"
    digest=$(sha256sum -- "$pending/input-snapshot")
    # There is no input option for a prebuilt library or bypass receipt.
    bash "$root/scripts/build-standalone-app-template.sh" "${retained[@]}" --prepare-linked-package \
        "$pending/input-snapshot" "$bootstrap" "$sdk" "$5" "$6" "$7" "$pending/prepared"
    cat "$root/lib/laxon.lxs" "$root/android/app/src/main/assets/docs/standalone-app-plan.lxs" \
        "$root/scripts/linked-standalone-manifest.lxs" > "$pending/archive-policy.lxs"
    "$bootstrap" call-task "$pending/archive-policy.lxs" linked-sdk-archive-plan \
        "$pending/input-snapshot" "$pending/prepared/platform/captured-assets.lxd" "${digest%% *}" > "$pending/asset-map"
    "$bootstrap" call-task "$pending/archive-policy.lxs" linked-sdk-captured-checksums \
        "$pending/input-snapshot" "$pending/prepared/platform/captured-assets.lxd" "${digest%% *}" > "$pending/asset-hashes"
    "$bootstrap" call-task "$pending/archive-policy.lxs" linked-sdk-capture-plan "$pending/input-snapshot" > "$pending/capture-plan"
    mapfile -t archive_capture_plan < "$pending/capture-plan"
    (( ${#archive_capture_plan[@]} >= 2 ))
    verify_captured_hashes "$pending/asset-hashes" "$pending/prepared/platform/payloads" "$((${#archive_capture_plan[@]} - 2))"
    resource_zip="$pending/prepared/platform/platform-resources.zip"
    unzip -Z1 "$resource_zip" > "$pending/resource-entries"
    cp -- "$resource_zip" "$pending/unsigned-base.zip"
    mkdir "$pending/files"
    install -D -m 0644 "$pending/prepared/platform/classes.dex" "$pending/files/classes.dex"
    install -D -m 0644 "$pending/prepared/native/liblaxis_app.so" "$pending/files/lib/arm64-v8a/liblaxis_app.so"
    mkdir -p "$pending/files/assets"
    printf 'LAXIS-LINKED-APP-1\n' > "$pending/files/assets/laxis-linked"
    printf '%s\n' classes.dex lib/arm64-v8a/liblaxis_app.so assets/laxis-linked > "$pending/additions"
    while IFS=$'\t' read -r payload entry; do
        [[ -n "$payload" && -n "$entry" ]] || continue
        install -D -m 0644 "$pending/prepared/platform/payloads/$payload" "$pending/files/$entry"
        printf '%s\n' "$entry" >> "$pending/additions"
    done < "$pending/asset-map"
    (cd -- "$pending/files" && zip -q -0 "$pending/unsigned-base.zip" -@ < "$pending/additions")
    tools="$sdk/build-tools/35.0.0"
    "$tools/zipalign" -f -P 16 4 "$pending/unsigned-base.zip" "$pending/unsigned-aligned.zip"
    "$tools/zipalign" -c -P 16 4 "$pending/unsigned-aligned.zip"
    unzip -tq "$pending/unsigned-aligned.zip" >/dev/null
    unzip -Z1 "$pending/unsigned-aligned.zip" > "$pending/final-entries"
    "$bootstrap" call-task "$pending/archive-policy.lxs" linked-sdk-check-unsigned-apk-entries \
        "$pending/input-snapshot" "$pending/resource-entries" "$pending/final-entries"
    while IFS= read -r entry; do
        unzip -p "$pending/unsigned-aligned.zip" "$entry" | cmp -- "$pending/files/$entry" -
    done < "$pending/additions"
    expected_package=$("$bootstrap" call-task "$pending/archive-policy.lxs" linked-sdk-package-id "$pending/input-snapshot")
    badging=$("$tools/aapt2" dump badging "$pending/unsigned-aligned.zip")
    [[ $badging == *"package: name='$expected_package'"* ]]
    grep -q "launchable-activity: name='org.nativelisp.app.LaxisAppActivity'" <<<"$badging"
    if grep -q '^uses-permission:' <<<"$badging"; then
        echo 'Unsigned linked APK declared unexpected permissions' >&2
        exit 1
    fi
    # Link only after validation; an existing destination is never replaced.
    ln -T -- "$pending/unsigned-aligned.zip" "$out"
    printf 'Unsigned linked APK verified: %s\n' "$out"
    exit 0
fi
if [[ ${1:-} == --prepare-linked-package ]]; then
    if (( $# != 8 )); then
        echo "Usage: $0 --prepare-linked-package INPUTS.json LAXIS_BOOTSTRAP ANDROID_SDK ANDROID_NDK WORKSPACE TRUSTED_CAPTURE NEW_OUTPUT_DIRECTORY" >&2
        exit 2
    fi
    inputs=$(realpath -e -- "$2")
    bootstrap=$(realpath -e -- "$3")
    out=$(realpath -e -- "$(dirname -- "$8")")/$(basename -- "$8")
    [[ -f "$inputs" && -x "$bootstrap" && ! -e "$out" && ! -L "$out" ]]
    pending=$(mktemp -d -- "$(dirname -- "$out")/.laxis-package.XXXXXXXX")
    trap 'if [[ -n "$pending" ]]; then rm -rf -- "$pending"; fi' EXIT
    head -c 1048577 -- "$inputs" > "$pending/input-snapshot"
    digest=$(sha256sum -- "$pending/input-snapshot")
    bash "$root/scripts/build-linked-standalone-inputs.sh" --require-laxis-only "${retained[@]}" \
        "$pending/input-snapshot" "$bootstrap" "$4" "$5" "$pending/native"
    # Select the same launcher lane as the library just built from this
    # sealed input. The metadata is a fixed LAXIS symbol, not shell code.
    case "$(cat "$pending/native/runtime-profile.lxd")" in
        retained) retained=(--retained-session) ;;
        stateless) retained=() ;;
        *) echo "Native build did not return a standalone runtime profile" >&2; exit 1 ;;
    esac
    bash "$root/scripts/build-standalone-app-template.sh" "${retained[@]}" --prepare-linked-assets \
        "$pending/input-snapshot" "$bootstrap" "$4" "$6" "$7" "$pending/platform"
    library_digest=$(sha256sum -- "$pending/native/liblaxis_app.so")
    "$bootstrap" call-task "$root/scripts/linked-standalone-native-gate.lxs" sdk-native-check-package-proof \
        "$pending/native/native-proof.lxd" "$pending/platform/inputs-sha256.lxd" "${digest%% *}" "${library_digest%% *}"
    rm -- "$pending/input-snapshot"
    mv -nT -- "$pending" "$out"
    [[ ! -e "$pending" ]]
    pending=
    printf 'Prepared verified native library, Android resources, DEX and assets: %s (no APK built)\n' "$out"
    exit 0
fi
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
if [[ $profile == prepare-assets && $# == 6 ]]; then
    inputs=$(realpath -e -- "$1")
    bootstrap=$(realpath -e -- "$2")
    sdk=$(realpath -e -- "$3")
    workspace=$(realpath -e -- "$4")
    capture=$(realpath -e -- "$5")
    out=$(realpath -e -- "$(dirname -- "$6")")/$(basename -- "$6")
    [[ -f "$inputs" && -x "$bootstrap" && -d "$workspace" && -f "$capture" && -x "$capture" && ! -e "$out" && ! -L "$out" ]]
elif [[ $profile == prepare && $# == 4 ]]; then
    inputs=$(realpath -e -- "$1")
    bootstrap=$(realpath -e -- "$2")
    sdk=$(realpath -e -- "$3")
    out=$(realpath -e -- "$(dirname -- "$4")")/$(basename -- "$4")
    [[ -f "$inputs" && -x "$bootstrap" && ! -e "$out" && ! -L "$out" ]]
elif [[ $profile != prepare && $profile != prepare-assets && $# == 3 ]]; then
    sdk=$(realpath "$1")
    native=$(realpath "$2")
    out=$(realpath -m "$3")
    [[ -f "$native" && ! -e "$out" && "$out" == *.apk ]]
else
    echo "Usage: $0 [--linked] ANDROID_SDK ARM64_LIBLAXIS_APP_SO OUTPUT.apk" >&2
    echo "       $0 --prepare-linked INPUTS.json LAXIS_BOOTSTRAP ANDROID_SDK NEW_OUTPUT_DIRECTORY" >&2
    echo "       $0 --prepare-linked-assets INPUTS.json LAXIS_BOOTSTRAP ANDROID_SDK WORKSPACE TRUSTED_CAPTURE NEW_OUTPUT_DIRECTORY" >&2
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
if [[ $profile == legacy && ${#retained[@]} != 0 ]]; then
    echo 'Retained sessions require a linked standalone app profile' >&2
    exit 2
fi
if [[ $profile == linked ]]; then
    # The linked profile does not package app.lxs/app.lxc and must not
    # accept the historical standalone JNI library.
    LC_ALL=C "${READELF:-readelf}" --dyn-syms --wide "$native" > "$work/symbols"
    grep -Eq ' GLOBAL .*Java_org_nativelisp_app_LaxisAppActivity_nativeRenderLinked$' "$work/symbols"
    if (( ${#retained[@]} )); then
        for entry in Start Request Close; do
            grep -Eq " GLOBAL .*Java_org_nativelisp_app_LaxisAppActivity_native${entry}LinkedSession$" "$work/symbols"
        done
    fi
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
    if (( ${#retained[@]} )); then
        sed -i 's/RETAINED_SESSION = false/RETAINED_SESSION = true/' "$profile_source"
    fi
    for index in "${!sources[@]}"; do
        if [[ "${sources[$index]}" == */StandaloneBuildProfile.java ]]; then
            sources[$index]="$profile_source"
        fi
    done
fi
[[ ${#sources[@]} -gt 0 ]]
manifest=android/standalone/AndroidManifest.xml
expected_package=org.nativelisp.laxis.template
resource_dir=android/standalone/res
if [[ $profile == prepare || $profile == prepare-assets ]]; then
    # Capture once so the manifest and expected identity see the same bytes.
    head -c 1048577 -- "$inputs" > "$work/snapshot"
    cat lib/laxon.lxs android/app/src/main/assets/docs/standalone-app-plan.lxs \
        scripts/linked-standalone-manifest.lxs > "$work/manifest-policy.lxs"
    if [[ $profile == prepare-assets ]]; then
        digest=$(sha256sum -- "$work/snapshot")
        "$bootstrap" call-task "$work/manifest-policy.lxs" linked-sdk-capture-plan "$work/snapshot" > "$work/capture-plan"
        mapfile -t asset_plan < "$work/capture-plan"
        mkdir "$work/payloads"
        if ! (cd -- "$workspace" && "$capture" "$work/snapshot" "$work/payloads" "${digest%% *}" \
            "${asset_plan[0]}" "${asset_plan[@]:2}") > "$work/captured-assets.lxd"; then
            echo "Native asset capture failed; no resources or APK were published." >&2
            exit 1
        fi
        "$bootstrap" call-task "$work/manifest-policy.lxs" linked-sdk-manifest-with-captured-assets \
            "$work/snapshot" "$manifest" "$work/captured-assets.lxd" "${digest%% *}" > "$work/AndroidManifest.xml"
        "$bootstrap" call-task "$work/manifest-policy.lxs" linked-sdk-captured-checksums \
            "$work/snapshot" "$work/captured-assets.lxd" "${digest%% *}" > "$work/capture-checksums"
        verify_captured_hashes "$work/capture-checksums" "$work/payloads" "$((${#asset_plan[@]} - 2))"
        if [[ ${asset_plan[1]} == asset000 ]]; then
            cp -R -- "$resource_dir" "$work/private-res"
            install -m 0644 "$work/payloads/asset000" "$work/private-res/drawable-nodpi/laxis_icon.png"
            cmp -- "$work/payloads/asset000" "$work/private-res/drawable-nodpi/laxis_icon.png"
            resource_dir="$work/private-res"
        fi
    else
        "$bootstrap" call-task "$work/manifest-policy.lxs" linked-sdk-manifest \
            "$work/snapshot" "$manifest" > "$work/AndroidManifest.xml"
    fi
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
"$tools/aapt2" compile --dir "$resource_dir" -o "$work/res.zip"
"$tools/aapt2" link -I "$jar" --manifest "$manifest" \
    --no-resource-deduping --no-resource-removal -o "$work/resources.apk" "$work/res.zip"
if [[ $profile == prepare || $profile == prepare-assets ]]; then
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
    if [[ $profile == prepare-assets ]]; then
        verify_captured_hashes "$work/capture-checksums" "$work/payloads" "$((${#asset_plan[@]} - 2))"
        install -m 0644 "$work/captured-assets.lxd" "$pending/captured-assets.lxd"
        mv -- "$work/payloads" "$pending/payloads"
    fi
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
