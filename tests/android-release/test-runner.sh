#!/usr/bin/env bash
# Host-only contract tests for the disposable runner. These never start ADB.
set -euo pipefail

src=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
export ANDROID_SDK_ROOT=$scratch/sdk
export FAKE_LOG=$scratch/actions FAKE_IME=$scratch/ime
mkdir -p "$ANDROID_SDK_ROOT/platform-tools" "$ANDROID_SDK_ROOT/build-tools/35.0.0"
echo "fixture candidate" > "$scratch/studio.apk"
echo "fixture harness" > "$scratch/test.apk"
export FAKE_SHA=$(sha256sum "$scratch/studio.apk" | awk '{print $1}')
export FAKE_ORIGINAL='com.example.keyboard/.Default'
export FAKE_TEST='org.nativelisp.studio.releasetest/.ReleaseIme'
cat > "$ANDROID_SDK_ROOT/build-tools/35.0.0/apksigner" <<'STUB'
#!/usr/bin/env bash
set -euo pipefail
chr=a
if [[ ${FAKE_FAILURE:-} == cert && $3 == */test.apk ]]; then chr=b; fi
cert=$(printf '%064d' 0 | tr 0 "$chr")
echo "Signer #1 certificate SHA-256 digest: $cert"
STUB
cat > "$ANDROID_SDK_ROOT/platform-tools/adb" <<'STUB'
#!/usr/bin/env bash
set -euo pipefail
[[ $1 == -s ]] || exit 60
shift 2
echo "$*" >> "$FAKE_LOG"
case "$*" in
    "get-state")
        [[ ${FAKE_FAILURE:-} == no_device ]] && exit 61
        echo device
        ;;
    "get-devpath")
        printf '%s\n' "${FAKE_TRANSPORT:-usb:1-1}"
        ;;
    "shell pm path org.nativelisp.studio")
        echo 'package:/data/app/~~test==/org.nativelisp.studio-test==/base.apk'
        ;;
    "shell sha256sum "*)
        if [[ ${FAKE_FAILURE:-} == hash ]]; then printf '%064d  base.apk\n' 0;
        else printf '%s  base.apk\n' "$FAKE_SHA"; fi
        ;;
    "shell settings get secure default_input_method") cat "$FAKE_IME" ;;
    "install -r "*) echo Success ;;
    "shell ime enable "*|"shell ime disable "*) : ;;
    "shell ime set "*) printf '%s\n' "$4" > "$FAKE_IME" ;;
    "shell am instrument -w -r -e nav_mode gesture -e source_kind lxd "*)
        if [[ ${FAKE_FAILURE:-} == instrument ]]; then echo 'LAXIS_EDITOR_RELEASE_FAIL: actual result'; fi
        echo 'LAXIS_EDITOR_RELEASE_PASS'
        echo 'INSTRUMENTATION_CODE: -1'
        ;;
    *) echo "Unexpected mock adb command: $*" >&2; exit 62 ;;
esac
STUB
chmod +x "$ANDROID_SDK_ROOT/platform-tools/adb" "$ANDROID_SDK_ROOT/build-tools/35.0.0/apksigner"
run() {
    : > "$FAKE_LOG"
    printf '%s\n' "$FAKE_ORIGINAL" > "$FAKE_IME"
    "$src/run.sh" --disposable USB123 gesture "$scratch/studio.apk" "$scratch/test.apk" lxd >"$scratch/result" 2>&1
}
untouched() {
    if grep -Eq '^install |^shell ime (enable|set)' "$FAKE_LOG"; then
        echo "Runner touched device state despite a failed preflight" >&2
        cat "$FAKE_LOG" >&2
        exit 1
    fi
}
run || { cat "$scratch/result" >&2; exit 1; }
grep -q LAXIS_EDITOR_RELEASE_PASS "$scratch/result"
grep -q 'source_kind lxd' "$FAKE_LOG"
grep -q "ime set $FAKE_ORIGINAL" "$FAKE_LOG"
grep -q "ime disable $FAKE_TEST" "$FAKE_LOG"
[[ $(cat "$FAKE_IME") == "$FAKE_ORIGINAL" ]]
for failure in no_device cert hash; do
    if FAKE_FAILURE=$failure run; then echo "Unsafe success: $failure" >&2; exit 1; fi
    untouched
done
if FAKE_TRANSPORT=network run; then echo "Unsafe network success" >&2; exit 1; fi
untouched
if FAKE_FAILURE=instrument run; then echo "False success from instrumentation output" >&2; exit 1; fi
grep -q "ime set $FAKE_ORIGINAL" "$FAKE_LOG"
grep -q "ime disable $FAKE_TEST" "$FAKE_LOG"
[[ $(cat "$FAKE_IME") == "$FAKE_ORIGINAL" ]]
echo "PASS: disposable runner checks exact APK/signature, rejects missing/unsupported devices and false passes, and restores IME."
