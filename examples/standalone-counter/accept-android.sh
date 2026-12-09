#!/usr/bin/env bash
# Counter acceptance only. Never enables adb over TCP or uninstalls an app.
set -euo pipefail

usage() {
    cat >&2 <<USAGE
Usage:
  $0 --verify-only counter-v1-signed.apk counter-v2-signed.apk
  $0 --disposable SERIAL counter-v1-signed.apk counter-v2-signed.apk

Use an unlocked disposable emulator or USB-connected test device.
The script refuses to overwrite an existing Counter install initially.
USAGE
    exit 2
}

die() { printf 'FAIL: %s\n' "$*" >&2; exit 1; }
skip() { printf 'NOT RUN: %s\n' "$*" >&2; exit 2; }

mode=${1:-}
case "$mode" in
    --verify-only)
        (( $# == 3 )) || usage
        serial= v1=$2 v2=$3 ;;
    --disposable)
        (( $# == 4 )) || usage
        serial=$2 v1=$3 v2=$4
        [[ $serial =~ ^[[:alnum:]_.-]+$ ]] || usage ;;
    *) usage ;;
esac
[[ -f $v1 && -r $v1 && -f $v2 && -r $v2 ]] || usage
# Absolute paths cannot be mistaken for CLI options.
v1=$(realpath -- "$v1")
v2=$(realpath -- "$v2")
sdk=${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}
[[ -n $sdk ]] || skip "Set ANDROID_SDK_ROOT to a local Android SDK."
tools=$sdk/build-tools/${ANDROID_BUILD_TOOLS_VERSION:-35.0.0}
aapt2=$tools/aapt2
signer=$tools/apksigner
[[ -x $aapt2 && -x $signer ]] || skip "Android build-tools aapt2 and apksigner are required."
command -v python3 >/dev/null || skip "Python 3 is required."
activity=org.nativelisp.app.LaxisAppActivity
first_badging=$("$aapt2" dump badging "$v1") || die "Cannot read the v1 Counter APK metadata."
if grep -q "^package: name='org.example.laxiscounter' " <<< "$first_badging"; then
    package=org.example.laxiscounter
    upgrade_version=1.0.1
elif grep -q "^package: name='org.example.laxiscountersmoke' " <<< "$first_badging"; then
    # The repository's host-generated smoke pair has a separate identity.
    package=org.example.laxiscountersmoke
    upgrade_version=2.0.0
else
    die "Refusing an APK outside the two dedicated Counter fixture package IDs."
fi

verify() {
    local apk=$1 want_code=$2 want_version=$3 badging manifest
    badging=$("$aapt2" dump badging "$apk") || die "Cannot read APK metadata from $apk."
    python3 -c '
import re, sys, zipfile
package, activity, code, version, apk = sys.argv[1:]
badging = sys.stdin.read()
match = re.search(r"^package: name=\x27([^\x27]+)\x27 versionCode=\x27([^\x27]+)\x27 versionName=\x27([^\x27]+)\x27", badging, re.M)
if not match or match.groups() != (package, code, version):
    sys.exit("Unexpected Counter app ID, version code or version name")
labels = re.findall(r"^application: label=\x27([^\x27]+)\x27", badging, re.M)
if labels != ["LAXIS Counter"]:
    sys.exit("Unexpected Counter application label")
if re.search(r"^uses-(?:implied-)?permission(?:[-\w]*):", badging, re.M):
    sys.exit("The clean Counter APK must not request permissions")
if re.search(r"^application-debuggable(?:\s|$)", badging, re.M):
    sys.exit("The clean Counter APK must not be debuggable")
activities = re.findall(r"^launchable-activity: name=\x27([^\x27]+)\x27", badging, re.M)
if activities != [activity]:
    sys.exit("Expected the standalone LaxisAppActivity launcher, not Studio")
with zipfile.ZipFile(apk) as resource:
    assets = [f.filename for f in resource.infolist() if f.filename.startswith("assets/") and not f.is_dir()]
    if assets.count("assets/app.lxs") != 1 or any(
        name.startswith(("assets/docs/", "assets/compiled/studio")) or
        name in ("assets/studio.lxs", "assets/project.lxp") for name in assets
    ):
        sys.exit("Missing standalone source or unexpected Studio/project payload")
    try:
        with resource.open("classes.dex") as code:
            is_dex = code.read(4) == b"dex\n"
        with resource.open("lib/arm64-v8a/liblaxis_app.so") as library:
            elf = library.read(20)
            is_arm64 = elf.startswith(b"\x7fELF\x02\x01") and elf[18:20] == b"\xb7\x00"
    except KeyError:
        sys.exit("Missing standalone app bytecode or ARM64 runtime")
    if not is_dex or not is_arm64:
        sys.exit("Invalid standalone app bytecode or ARM64 runtime")
    if resource.testzip() is not None:
        sys.exit("A ZIP entry failed its CRC check")
' "$package" "$activity" "$want_code" "$want_version" "$apk" <<< "$badging" ||
        die "Invalid clean Counter APK metadata: $apk."
    manifest=$("$aapt2" dump xmltree --file AndroidManifest.xml "$apk") ||
        die "Cannot inspect AndroidManifest.xml: $apk."
    if grep -Eq 'org[.]nativelisp[.]studio|StudioActivity|E: uses-permission' <<< "$manifest"; then
        die "Studio's components or inherited permissions leaked into the clean app manifest."
    fi
}

fingerprint() {
    local apk=$1 info digest
    info=$("$signer" verify --print-certs "$apk") || die "APK signature does not verify: $apk."
    digest=$(awk '/^Signer #[0-9]+ certificate SHA-256 digest:/ {print tolower($NF)}' <<< "$info")
    [[ $digest =~ ^[0-9a-f]{64}$ ]] || die "Expected exactly one signing certificate: $apk."
    printf '%s\n' "$digest"
}

verify "$v1" 1 1.0.0
verify "$v2" 2 "$upgrade_version"
certificate=$(fingerprint "$v1")
[[ $(fingerprint "$v2") == "$certificate" ]] || die "Counter v1 and v2 have different signing certificates."
sha1=$(sha256sum -- "$v1" | awk 'NR==1 {print $1}')
sha2=$(sha256sum -- "$v2" | awk 'NR==1 {print $1}')
printf 'Verified standalone package, permission-free manifests, assets, versions 1/2, launcher, and matching signing certificate.\n'
printf 'v1 SHA-256 %s\nv2 SHA-256 %s\n' "$sha1" "$sha2"
if [[ $mode == --verify-only ]]; then
    printf 'Android install, tap and persistence checks were not run (--verify-only).\n'
    exit 0
fi

[[ -x $sdk/platform-tools/adb ]] || skip "Android platform-tools adb is required."
command -v timeout >/dev/null || skip "GNU timeout is required for device checks."
[[ -z ${ADB_SERVER_SOCKET:-} && -z ${ANDROID_ADB_SERVER_ADDRESS:-} ]] ||
    skip "Use the default local adb server, not a remote server socket."
adb=("$sdk/platform-tools/adb" -s "$serial")
[[ $("${adb[@]}" get-state 2>/dev/null) == device ]] || skip "No ready device with serial $serial."
if [[ ! $serial =~ ^emulator-[0-9]+$ ]]; then
    [[ $("${adb[@]}" get-devpath 2>/dev/null) == usb:* ]] ||
        skip "Only a local emulator or USB connection is accepted. Wireless debugging is not used."
fi
[[ $("${adb[@]}" shell am get-current-user | tr -d '\r') == 0 ]] ||
    skip "Use the primary user on the disposable device."
users=$("${adb[@]}" shell pm list users | tr -d '\r')
[[ $(grep -c 'UserInfo{' <<< "$users") == 1 ]] || skip "Use a disposable device without secondary users."
existing=$("${adb[@]}" shell pm path --user 0 "$package" | tr -d '\r') || true
[[ -z $existing ]] || skip "Counter is already installed. No apps or data were removed."
dump_dir=$("${adb[@]}" shell mktemp -d /data/local/tmp/laxis-counter.XXXXXX | tr -d '\r')
[[ $dump_dir =~ ^/data/local/tmp/laxis-counter\.[[:alnum:]]+$ ]] ||
    die "Android could not allocate a private test dump directory."
dump_file=$dump_dir/window.xml
cleanup() {
    # Only the XML and empty directory allocated by this run, never app data.
    if ! "${adb[@]}" shell rm -f "$dump_file" >/dev/null 2>&1 ||
       ! "${adb[@]}" shell rmdir "$dump_dir" >/dev/null 2>&1; then
        printf 'Could not remove the temporary Android test UI dump.\n' >&2
    fi
}
trap cleanup EXIT

installed_sha() {
    local expected=$1 installed actual
    installed=$("${adb[@]}" shell pm path --user 0 "$package" | tr -d '\r')
    [[ $installed =~ ^package:(/data/app/[[:alnum:]_~=+./-]+/base.apk)$ ]] ||
        die "Could not identify the installed standalone base APK."
    actual=$("${adb[@]}" shell sha256sum "${BASH_REMATCH[1]}" | awk 'NR==1 {print $1}')
    [[ $actual == "$expected" ]] || die "Installed Counter differs from the verified signed APK."
}

launch() {
    local started
    started=$(timeout 30 "${adb[@]}" shell am start --user 0 -W -n "$package/$activity") ||
        die "Counter did not launch."
    grep -Eq '^Status: ok[[:space:]]*$' <<< "$started" || die "Android did not report a successful Counter launch."
}

ui() {
    local expected=$1 xml target tries
    for tries in 1 2 3 4 5; do
        if timeout 16 "${adb[@]}" shell uiautomator dump "$dump_file" >/dev/null 2>&1 &&
            xml=$(timeout 10 "${adb[@]}" exec-out cat "$dump_file" 2>/dev/null) &&
            target=$(python3 -c '
import re, sys, xml.etree.ElementTree as ET
package, expected = sys.argv[1:]
raw = sys.stdin.buffer.read()
first, last = raw.find(b"<hierarchy"), raw.rfind(b"</hierarchy>")
if first < 0 or last < first:
    sys.exit(1)
root = ET.fromstring(raw[first:last + len(b"</hierarchy>")])
ours = [node for node in root.iter("node") if node.get("package") == package]
counts = [node.get("text") for node in ours if node.get("text", "").startswith("Count: ")]
buttons = [node for node in ours if node.get("text") == "Increment" and
           node.get("clickable") == node.get("enabled") == "true"]
if counts != ["Count: " + expected] or len(buttons) != 1:
    sys.exit(1)
bounds = re.fullmatch(r"\[(\d+),(\d+)\]\[(\d+),(\d+)\]", buttons[0].get("bounds", ""))
if not bounds:
    sys.exit(1)
x1,y1,x2,y2 = map(int, bounds.groups())
if x1 >= x2 or y1 >= y2:
    sys.exit(1)
print((x1+x2)//2, (y1+y2)//2)
' "$package" "$expected" 2>/dev/null <<< "$xml"); then
            printf '%s\n' "$target"
            return 0
        fi
        sleep 1
    done
    die "Counter did not display Count: $expected with one accessible Increment button. Is the device unlocked?"
}

tap_from() {
    local coordinates x y
    coordinates=$(ui "$1")
    read -r x y <<< "$coordinates"
    "${adb[@]}" shell input tap "$x" "$y" >/dev/null
}

restart() {
    "${adb[@]}" shell am force-stop --user 0 "$package"
    launch
}

timeout 180 "${adb[@]}" install --user 0 "$v1"
installed_sha "$sha1"
launch
tap_from 0
tap_from 1
ui 2 >/dev/null
restart
ui 2 >/dev/null
printf 'Fresh install: Count 0 → 1 → 2; v1 relaunch retained 2.\n'

timeout 180 "${adb[@]}" install -r --user 0 "$v2"
installed_sha "$sha2"
launch
tap_from 2
ui 3 >/dev/null
restart
ui 3 >/dev/null
printf 'PASS: signed in-place v2 upgrade retained Count 2, then incremented to 3 and retained 3 on relaunch.\n'
printf 'The disposable Counter fixture remains installed; no app or app data was removed.\n'
