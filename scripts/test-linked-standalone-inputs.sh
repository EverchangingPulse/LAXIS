#!/usr/bin/env bash
# Exercise the exact Studio snapshot shape through the native SDK producer.
set -euo pipefail
mode=full
if [[ ${1:-} == --declarations || ${1:-} == --source-frames || ${1:-} == --native-proof ]]; then
    mode=${1#--}
    shift
fi
if [[ ( $mode == declarations || $mode == source-frames ) && $# == 1 ]]; then
    bootstrap=$(realpath -- "$1")
elif [[ ( $mode == full || $mode == native-proof ) && $# == 3 ]]; then
    bootstrap=$(realpath -- "$1")
    sdk=$(realpath -- "$2")
    ndk=$(realpath -- "$3")
else
    echo "Usage: $0 --declarations|--source-frames LAXIS_BOOTSTRAP | [--native-proof] LAXIS_BOOTSTRAP ANDROID_SDK ANDROID_NDK" >&2
    exit 2
fi
root=$(cd -- "$(dirname -- "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
if [[ $mode != source-frames && $mode != native-proof ]]; then
    {
        cat "$root/lib/sequence.lxs"
        grep '^(defn member?' "$root/android/app/src/main/assets/studio.lxs"
        grep '^(defn ps-unique ' "$root/ide/project-system.lxs"
        cat "$root/compiler/laxis/android-runtime/studio_project_export.lxs" \
            "$root/compiler/laxis/tests_studio_export_declarations.lxs"
    } > "$work/export-declarations.lxs"
    "$bootstrap" call-task "$work/export-declarations.lxs" check-studio-export-declarations
    producer="$root/compiler/laxis/build-closed-source-assembly.sh"
    for bad in duplicate rest duplicate-helper; do
        case "$bad" in
            duplicate) printf '%s\n' '(defn dispatch (event event state) state)' ;;
            rest) printf '%s\n' '(defn dispatch (event &rest state) state)' ;;
            duplicate-helper) printf '%s\n' '(defn helper (value value) value)' \
                '(defn dispatch (event argument state) state)' ;;
        esac > "$bad.lxs"
        for compiler_mode in --boxed-app-profile --boxed-app; do
            if bash "$producer" "$compiler_mode" "$bootstrap" "$bad.lxd" "$bad.lxs" > rejected.log 2>&1; then
                echo "Invalid $bad signature unexpectedly passed $compiler_mode" >&2
                exit 1
            fi
            grep -Fq 'Invalid or duplicate boxed parameter' rejected.log
            [[ ! -e $bad.lxd ]]
        done
    done
    printf '%s\n' '(defn helper ((value :i64)) value)' \
        '(defn dispatch (event argument state) (helper state))' > valid.lxs
    bash "$producer" --boxed-app-profile "$bootstrap" valid.lxd valid.lxs
    grep -qx 'stateless' valid.lxd
    bash "$producer" --boxed-app "$bootstrap" valid.S valid.lxs
    grep -Fq '.global laxis_native_app_dispatch' valid.S
    echo 'PASS: standalone profile and assembly agree on parameter declarations'
fi
if [[ $mode == declarations ]]; then exit 0; fi
python3 - <<'PY'
import json
from pathlib import Path
files = ["projects/counter/src/count.lxs", "projects/counter/src/project-entry.lxs"]
fixture = ["LAXIS-STANDALONE-INPUTS", 1,
    [True, "org.example.counter", "Contatore 🌱", 1, "1.0", "", [], "projects/counter/", files[-1], files],
    [[files[0], "; exact helper source\n(defn inc (state) (+ state 1))\n"],
     [files[-1], '(defn dispatch (event argument state) (list (inc state) (list "label" "Test")))\n']]]
Path("inputs.json").write_text(json.dumps(fixture), encoding="utf-8")
# Neither project source exists on disk. Include non-ASCII and CRLF bytes.
proof = json.loads(json.dumps(fixture))
proof[3][0][1] = proof[3][0][1].replace("\n", "\r\n") + "; Café 🌱\r\n"
Path("frames.lxd").write_text(json.dumps(proof), encoding="utf-8")
Path("expected.lxd").write_bytes(b"2\0" + b"".join(
    source.encode("utf-8") + b"\0" for _, source in proof[3]) + b"\n")
proof[3].reverse()
Path("swapped.lxd").write_text(json.dumps(proof), encoding="utf-8")
stock_source = fixture[3][0][1]
fixture[3][0][1] = '(defn inc (state) (+ state (funcall advance-time-ms 1)))'
Path("timers.json").write_text(json.dumps(fixture), encoding="utf-8")
fixture[3][0][1] = stock_source
files[0] = "projects/counter/../escape.lxs"
fixture[3][0][0] = files[0]
Path("unsafe.json").write_text(json.dumps(fixture), encoding="utf-8")
PY
cat "$root/lib/laxon.lxs" "$root/android/app/src/main/assets/docs/standalone-app-plan.lxs" \
    "$root/scripts/linked-standalone-manifest.lxs" "$root/scripts/linked-standalone-source-snapshot.lxs" \
    > "$work/snapshot-policy.lxs"
[[ ! -e projects ]]
"$bootstrap" call-task "$work/snapshot-policy.lxs" linked-sdk-source-frames frames.lxd > actual.lxd
cmp expected.lxd actual.lxd
if "$bootstrap" call-task "$work/snapshot-policy.lxs" linked-sdk-source-frames swapped.lxd > rejected-frames.lxd 2>&1; then
    echo 'Mismatched captured source identity produced compiler frames' >&2
    exit 1
fi
grep -Fq 'Invalid or duplicate standalone source entry' rejected-frames.lxd
[[ ! -e projects ]]
echo 'PASS: offline compiler frames preserve saved source bytes and order, reject swapped paths'
if [[ $mode == source-frames ]]; then exit 0; fi
driver="$root/scripts/build-linked-standalone-inputs.sh"
if [[ $mode == full ]]; then
    bash "$driver" inputs.json "$bootstrap" "$sdk" "$ndk" linked
    grep -xq stateless linked/runtime-profile.lxd
fi
bash "$driver" --require-laxis-only timers.json "$bootstrap" "$sdk" "$ndk" retained
grep -xq retained retained/runtime-profile.lxd
# Bind the generated proof to the actual fixture and library without
# preparing Android assets or packaging an APK.
read -r input_digest _ < <(sha256sum -- timers.json)
read -r library_digest _ < <(sha256sum -- retained/liblaxis_app.so)
read -r other_digest _ < <(sha256sum -- inputs.json)
[[ $input_digest != "$other_digest" ]]
printf '(sha256 "%s")\n' "$input_digest" > sdk-proof-input.lxd
printf '(sha256 "%s")\n' "$other_digest" > sdk-proof-other.lxd
check_proof() {
    "$bootstrap" call-task "$root/scripts/linked-standalone-native-gate.lxs" \
        sdk-native-check-package-proof retained/native-proof.lxd "$1" "$input_digest" "$2"
}
check_proof sdk-proof-input.lxd "$library_digest" | grep -Fq 'bound to the same input snapshot'
if check_proof sdk-proof-other.lxd "$library_digest" > wrong-sdk-proof.lxd 2>&1; then
    echo 'Native proof accepted a different SDK input snapshot' >&2
    exit 1
fi
grep -Fq 'different input snapshot' wrong-sdk-proof.lxd
if check_proof sdk-proof-input.lxd "$other_digest" > wrong-library-proof.lxd 2>&1; then
    echo 'Native proof accepted a different library digest' >&2
    exit 1
fi
grep -Fq 'library SHA-256 does not match' wrong-library-proof.lxd
[[ -z $(find retained -type f -name '*.apk' -print -quit) ]]
echo 'PASS: actual retained ARM64 library proof binds its snapshot and rejects mismatched SDK and library'
if [[ $mode == native-proof ]]; then exit 0; fi
if bash "$driver" unsafe.json "$bootstrap" "$sdk" "$ndk" rejected >rejected.log 2>&1; then
    echo 'Unsafe source path unexpectedly reached the SDK build' >&2
    exit 1
fi
grep -Fq 'Invalid or duplicate standalone source entry' rejected.log
[[ ! -e rejected ]]
python3 - <<'PY'
import hashlib
import json
from pathlib import Path
result = json.loads(Path("linked/build.json").read_text())
digest = lambda path: hashlib.sha256(Path(path).read_bytes()).hexdigest()
assert result["inputsSha256"] == digest("inputs.json")
assert result["librarySha256"] == digest("linked/liblaxis_app.so")
assert result["architecture"] == "arm64-v8a"
assert not list(Path("linked").glob("*.apk"))
print("PASS: Studio snapshot builds a source-free Android library with exact inputs and library hashes")
PY
