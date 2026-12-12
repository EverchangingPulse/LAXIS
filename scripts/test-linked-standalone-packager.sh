#!/usr/bin/env bash
# Disposable standalone APK fixture; no install, Studio build, or credentials.
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 ANDROID_SDK APPROVED_ARM64_APP_LIBRARY JAVA_HOME" >&2; exit 2; fi
sdk=$(realpath -- "$1")
native=$(realpath -- "$2")
java=$(realpath -- "$3")
root=$(cd -- "$(dirname -- "$0")/.." && pwd)
tools="$sdk/build-tools/35.0.0"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$root"
JAVA_HOME="$java" PATH="$java/bin:$PATH" bash scripts/build-standalone-app-template.sh --linked "$sdk" "$native" "$work/template.apk"
mkdir "$work/classes"
"$java/bin/javac" --release 8 -d "$work/classes" \
    android/app/src/main/java/org/nativelisp/studio/{ApkPackager,StandaloneApkPackager}.java \
    tests/apk-packager/org/nativelisp/studio/LinkedStandaloneApkPackagerTest.java
"$java/bin/java" -cp "$work/classes" org.nativelisp.studio.LinkedStandaloneApkPackagerTest "$work/template.apk" "$native" "$work"
"$tools/zipalign" -c -P 16 4 "$work/linked-export.apk"
badging=$("$tools/aapt2" dump badging "$work/linked-export.apk")
grep -q "name='org.example.laxislinkedfixture' versionCode='7'" <<<"$badging"
grep -q "launchable-activity: name='org.nativelisp.app.LaxisAppActivity'" <<<"$badging"
if grep -q '^uses-permission:' <<<"$badging"; then echo 'Linked export inherited a permission' >&2; exit 1; fi
echo 'PASS: linked standalone packaging fixture has an aligned ARM64 library, expected launcher, and no permissions'
