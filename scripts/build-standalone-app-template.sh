#!/usr/bin/env bash
# Build the trusted installation shell once on the SDK build machine. Studio
# exports signed projects from it without running AAPT or D8 on the phone.
set -euo pipefail
profile=legacy
if [[ ${1:-} == --linked ]]; then profile=linked; shift; fi
if [[ $# != 3 ]]; then
    echo "Usage: $0 [--linked] ANDROID_SDK ARM64_LIBLAXIS_APP_SO OUTPUT.apk" >&2; exit 2
fi
root=$(cd "$(dirname "$0")/.." && pwd)
sdk=$(realpath "$1")
native=$(realpath "$2")
out=$(realpath -m "$3")
[[ -f "$native" && ! -e "$out" && "$out" == *.apk ]]
tools="$sdk/build-tools/35.0.0"
jar="$sdk/platforms/android-35/android.jar"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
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
"${JAVA_HOME:+$JAVA_HOME/bin/}javac" --release 8 -cp "$jar" -d "$work/classes" "${sources[@]}"
"${JAVA_HOME:+$JAVA_HOME/bin/}jar" cf "$work/classes.jar" -C "$work/classes" .
"$tools/d8" --min-api 26 --lib "$jar" --output "$work/dex" "$work/classes.jar"
"$tools/aapt2" compile --dir android/standalone/res -o "$work/res.zip"
"$tools/aapt2" link -I "$jar" --manifest android/standalone/AndroidManifest.xml \
    --no-resource-deduping --no-resource-removal -o "$work/resources.apk" "$work/res.zip"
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
