#!/usr/bin/env bash
# Exercise the exact Studio snapshot shape through the native SDK producer.
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 LAXIS_BOOTSTRAP ANDROID_SDK ANDROID_NDK" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
sdk=$(realpath -- "$2")
ndk=$(realpath -- "$3")
root=$(cd -- "$(dirname -- "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
{
    cat "$root/lib/sequence.lxs"
    grep '^(defn member?' "$root/android/app/src/main/assets/studio.lxs"
    grep '^(defn ps-unique ' "$root/ide/project-system.lxs"
    cat "$root/compiler/laxis/android-runtime/studio_project_export.lxs" \
        "$root/compiler/laxis/tests_studio_export_declarations.lxs"
} > "$work/export-declarations.lxs"
"$bootstrap" call-task "$work/export-declarations.lxs" check-studio-export-declarations
python3 - <<'PY'
import json
from pathlib import Path
files = ["projects/counter/src/count.lxs", "projects/counter/src/project-entry.lxs"]
fixture = ["LAXIS-STANDALONE-INPUTS", 1,
    [True, "org.example.counter", "Contatore 🌱", 1, "1.0", "", [], "projects/counter/", files[-1], files],
    [[files[0], "; exact helper source\n(defn inc (state) (+ state 1))\n"],
     [files[-1], '(defn dispatch (event argument state) (list (inc state) (list "label" "Test")))\n']]]
Path("inputs.json").write_text(json.dumps(fixture), encoding="utf-8")
stock_source = fixture[3][0][1]
fixture[3][0][1] = '(defn inc (state) (+ state (funcall advance-time-ms 1)))'
Path("timers.json").write_text(json.dumps(fixture), encoding="utf-8")
fixture[3][0][1] = stock_source
files[0] = "projects/counter/../escape.lxs"
fixture[3][0][0] = files[0]
Path("unsafe.json").write_text(json.dumps(fixture), encoding="utf-8")
PY
driver="$root/scripts/build-linked-standalone-inputs.sh"
bash "$driver" inputs.json "$bootstrap" "$sdk" "$ndk" linked
grep -xq stateless linked/runtime-profile.lxd
bash "$driver" --require-laxis-only timers.json "$bootstrap" "$sdk" "$ndk" retained
grep -xq retained retained/runtime-profile.lxd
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
