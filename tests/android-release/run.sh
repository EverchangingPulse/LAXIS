#!/usr/bin/env bash
# Runs only on an explicitly identified disposable emulator or USB device.
# Do not run this on a user's real workspace or enable wireless debugging.
set -euo pipefail

usage() {
    echo "Usage: $0 --disposable SERIAL gesture|three-button candidate-signed.apk harness-signed.apk [lxs|lxd]" >&2
    exit 2
}
(( $# == 5 || $# == 6 )) || usage
[[ $1 == --disposable ]] || usage
serial=$2 mode=$3 candidate=$4 harness=$5 kind=${6:-lxs}
[[ $mode == gesture || $mode == three-button ]] || usage
[[ $kind == lxs || $kind == lxd ]] || usage
[[ $serial =~ ^[[:alnum:]_.-]+$ && -r $candidate && -r $harness ]] || usage
sdk=${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}
: "${sdk:?Set ANDROID_SDK_ROOT.}"
if [[ -n ${JAVA_HOME:-} ]]; then export PATH="$JAVA_HOME/bin:$PATH"; fi
adb=("$sdk/platform-tools/adb" -s "$serial")
signer=$sdk/build-tools/35.0.0/apksigner
studio=org.nativelisp.studio
test_package=org.nativelisp.studio.releasetest
test_ime=$test_package/.ReleaseIme
instrument=$test_package/.EditorReleaseInstrumentation

[[ $("${adb[@]}" get-state) == device ]] || { echo "NOT RUN: no ready device $serial" >&2; exit 2; }
if [[ ! $serial =~ ^emulator-[0-9]+$ ]]; then
    [[ $("${adb[@]}" get-devpath) == usb:* ]] ||
        { echo "NOT RUN: only a local emulator or USB device is supported." >&2; exit 2; }
fi

cert() {
    "$signer" verify --print-certs "$1" | awk '/^Signer #[0-9]+ certificate SHA-256 digest:/ {print $NF}'
}
key=$(cert "$candidate")
[[ $key =~ ^[0-9a-f]{64}$ && $key == "$(cert "$harness")" ]] ||
    { echo "NOT RUN: candidate and harness must each be signed by the same certificate." >&2; exit 2; }

installed=$("${adb[@]}" shell pm path "$studio" | tr -d '\r')
[[ $installed =~ ^package:(/data/app/[[:alnum:]_~=+./-]+/base.apk)$ ]] ||
    { echo "NOT RUN: install the exact standalone signed candidate on the disposable device first." >&2; exit 2; }
installed_path=${BASH_REMATCH[1]}
actual=$("${adb[@]}" shell sha256sum "$installed_path" | awk 'NR==1 {print $1}')
expected=$(sha256sum -- "$candidate" | awk 'NR==1 {print $1}')
[[ $actual == "$expected" ]] ||
    { echo "NOT RUN: installed Studio APK differs from the signed candidate." >&2; exit 2; }
printf 'Verified exact installed candidate SHA-256: %s\n' "$actual"

original=$("${adb[@]}" shell settings get secure default_input_method | tr -d '\r')
[[ $original =~ ^[[:alnum:]_.$]+/[[:alnum:]_.$]+$ && $original != "$test_ime" &&
   $original != "$test_package/"* ]] ||
    { echo "NOT RUN: select a normal default keyboard first." >&2; exit 2; }

cleanup() {
    code=$?
    trap - EXIT
    if ! "${adb[@]}" shell ime set "$original" >/dev/null ||
       [[ $("${adb[@]}" shell settings get secure default_input_method | tr -d '\r') != "$original" ]] ||
       ! "${adb[@]}" shell ime disable "$test_ime" >/dev/null; then
        echo "Cleanup could not verify the original keyboard. Re-select it in Android Settings." >&2
        exit 1
    fi
    exit "$code"
}
"${adb[@]}" install -r "$harness"
trap cleanup EXIT
"${adb[@]}" shell ime enable "$test_ime"
"${adb[@]}" shell ime set "$test_ime"
current=$("${adb[@]}" shell settings get secure default_input_method | tr -d '\r')
[[ $current == "$test_ime" || $current == "$test_package/$test_package.ReleaseIme" ]] ||
    { echo "NOT RUN: Android did not select the test keyboard." >&2; exit 2; }
log=$(timeout 180 "${adb[@]}" shell am instrument -w -r -e nav_mode "$mode" -e source_kind "$kind" "$instrument") || {
    printf '%s\n' "$log" >&2
    echo "FAIL: instrumentation command failed or timed out." >&2
    exit 1
}
printf '%s\n' "$log"
grep -q '^LAXIS_EDITOR_RELEASE_PASS[[:space:]]*$' <<< "$log" &&
    grep -q '^INSTRUMENTATION_CODE: -1[[:space:]]*$' <<< "$log" &&
    ! grep -Eq 'INSTRUMENTATION_FAILED|LAXIS_EDITOR_RELEASE_FAIL' <<< "$log"
