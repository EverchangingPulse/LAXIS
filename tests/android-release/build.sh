#!/usr/bin/env bash
# Build the independent test harness. Does not connect to Android or sign anything.
set -euo pipefail

src=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
sdk=${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}
: "${sdk:?Set ANDROID_SDK_ROOT to an SDK with platform 35 and Build Tools 35.0.0.}"
if [[ $# != 1 || $1 != *.apk ]]; then
    echo "Usage: $0 path/to/editor-release-test-unsigned.apk" >&2
    exit 2
fi
out=$1
[[ ! -e "$out" && ! -L "$out" ]] || { echo "Refusing to overwrite: $out" >&2; exit 2; }
bt=$sdk/build-tools/35.0.0
platform=$sdk/platforms/android-35/android.jar
if [[ -n ${JAVA_HOME:-} ]]; then export PATH="$JAVA_HOME/bin:$PATH"; fi
for bin in javac jar python3; do
    command -v "$bin" >/dev/null || { echo "Missing required command: $bin" >&2; exit 2; }
done
for bin in aapt2 d8 zipalign; do [[ -x "$bt/$bin" ]] || { echo "Missing Build Tools 35.0.0 $bin" >&2; exit 2; }; done
[[ -r "$platform" ]] || { echo "Missing API 35 android.jar" >&2; exit 2; }
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
mkdir "$scratch/classes" "$scratch/dex"
mapfile -t sources < <(find "$src/src" -name '*.java' -type f | LC_ALL=C sort)
"$bt/aapt2" compile --dir "$src/res" -o "$scratch/res.zip"
"$bt/aapt2" link -I "$platform" --manifest "$src/AndroidManifest.xml" "$scratch/res.zip" -o "$scratch/package.apk"
javac --release 8 -classpath "$platform" -d "$scratch/classes" "${sources[@]}"
jar cf "$scratch/code.jar" -C "$scratch/classes" .
"$bt/d8" --min-api 30 --lib "$platform" --output "$scratch/dex" "$scratch/code.jar"
python3 - "$scratch/package.apk" "$scratch/dex/classes.dex" <<'PY'
from pathlib import Path
from sys import argv
from zipfile import ZipFile, ZIP_DEFLATED

with ZipFile(argv[1], "a", compression=ZIP_DEFLATED) as apk:
    apk.writestr("classes.dex", Path(argv[2]).read_bytes())
PY
"$bt/zipalign" 4 "$scratch/package.apk" "$scratch/aligned.apk"
"$bt/zipalign" -c 4 "$scratch/aligned.apk"
(set -o noclobber; cat "$scratch/aligned.apk" > "$out")
printf 'Built unsigned instrumentation package: %s\n' "$out"
