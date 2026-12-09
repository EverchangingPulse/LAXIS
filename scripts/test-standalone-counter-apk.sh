#!/usr/bin/env bash
# Produce and verify two independent, test-signed packages. These use a
# separate smoke application ID and do not install on any device.
set -euo pipefail
if [[ $# != 3 ]]; then echo "Usage: $0 ANDROID_SDK TEMPLATE.apk NEW_OUTPUT_DIRECTORY" >&2; exit 2; fi
sdk=$(realpath "$1")
template=$(realpath "$2")
out=$(realpath -m "$3")
[[ -f "$template" && ! -e "$out" ]]
mkdir -p "$out"
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
tools="$sdk/build-tools/35.0.0"
keytool -genkeypair -alias counter -keyalg RSA -keysize 2048 -validity 3650 -dname 'CN=LAXIS disposable Counter fixture' \
    -storetype PKCS12 -keystore "$work/key.p12" -storepass disposable -keypass disposable >/dev/null 2>&1
javac --release 8 -d "$work" android/app/src/main/java/org/nativelisp/studio/{ApkPackager,StandaloneApkPackager}.java \
    tests/apk-packager/org/nativelisp/studio/StandaloneCounterPackages.java
java -cp "$work" org.nativelisp.studio.StandaloneCounterPackages "$template" \
    examples/standalone-counter/src/counter.lxs "$work/key.p12" "$out"
fingerprint=""
for version in 1 2; do
    apk="$out/LAXIS-Counter-v$version.apk"
    "$tools/zipalign" -c -P 16 4 "$apk"
    badging=$("$tools/aapt2" dump badging "$apk")
    [[ "$badging" == *"name='org.example.laxiscountersmoke' versionCode='$version'"* ]]
    [[ "$badging" == *"launchable-activity: name='org.nativelisp.app.LaxisAppActivity'"* ]]
    if grep -q '^uses-permission:' <<<"$badging"; then echo 'APK inherited a permission' >&2; exit 1; fi
    cert=$("$tools/apksigner" verify --print-certs "$apk" | awk -F ': ' '/Signer #1 certificate SHA-256 digest/{print $2}')
    [[ "$cert" =~ ^[0-9a-f]{64}$ ]]
    [[ -z "$fingerprint" || "$fingerprint" == "$cert" ]]
    fingerprint=$cert
    sha256sum "$apk"
done
printf 'PASS: standalone launcher, distinct package, same v1/v2 signer, higher version, zero permissions\n'
