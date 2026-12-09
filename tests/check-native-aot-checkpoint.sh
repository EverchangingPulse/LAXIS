#!/usr/bin/env bash
# Usage: bash tests/check-native-aot-checkpoint.sh /path/to/ARM64/lisp [emulator [options...]]
set -euo pipefail
candidate=$(realpath -- "${1:?pass the candidate CLI, followed by any emulator prefix}")
shift
command=("$@" "$candidate")
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
mkdir "$scratch"/{normal,resume,stale,tampered}
for ((i=0;i<8;i++)); do
    printf '(defn sample-%s ((x :i64)) :i64 (+ x %s))\n' "$i" "$i"
done > "$scratch/normal/proof.lxs"
printf '42\n' >> "$scratch/normal/proof.lxs"
for dir in resume stale tampered; do cp "$scratch/normal/proof.lxs" "$scratch/$dir/"; done
printf ';; Changed source bytes\n' >> "$scratch/stale/proof.lxs"
compile='(compile-file "proof.lxs")'
(
    cd "$scratch/normal"
    env -u LAXIS_AOT_CHECKPOINT_FILE "${command[@]}" eval "$compile"
)
export LAXIS_AOT_CHECKPOINT_KEY
LAXIS_AOT_CHECKPOINT_KEY=$(sha256sum "$candidate" | cut -d' ' -f1)
export LAXIS_AOT_CHECKPOINT_BATCH=3
export LAXIS_AOT_CHECKPOINT_FILE="$scratch/compile.checkpoint"
(
    cd "$scratch/resume"
    if LAXIS_AOT_CHECKPOINT_STOP_AFTER_SAVE=1 "${command[@]}" eval "$compile" > stop.log 2>&1; then
        echo 'A stopped compile unexpectedly produced an artifact' >&2
        exit 1
    fi
    grep -F 'AOT checkpoint saved; resume requested' stop.log
    [[ -s "$LAXIS_AOT_CHECKPOINT_FILE" && ! -e proof.lxc ]]
    [[ $(stat -c '%a' "$LAXIS_AOT_CHECKPOINT_FILE") == 600 ]]
    "${command[@]}" eval "$compile"
    result=$("${command[@]}" eval '(do (load "proof.lxc") (sample-7 35))')
    [[ "$result" == 42 ]]
)
cmp "$scratch/normal/proof.lxc" "$scratch/resume/proof.lxc"
(
    cd "$scratch/stale"
    if "${command[@]}" eval "$compile" > stale.log 2>&1; then
        echo 'A checkpoint for a different source was unexpectedly accepted' >&2
        exit 1
    fi
    grep -F 'checkpoint belongs to a different source or compiler' stale.log
    [[ ! -e proof.lxc ]]
)
python3 - "$LAXIS_AOT_CHECKPOINT_FILE" "$scratch/tampered.checkpoint" <<'PY'
from pathlib import Path
import sys
data = Path(sys.argv[1]).read_bytes()
assert b'LAXCX1' in data, "expected packed native code in checkpoint fixture"
Path(sys.argv[2]).write_bytes(data.replace(b'LAXCX1', b'LAXCZ1', 1))
PY
(
    cd "$scratch/tampered"
    if LAXIS_AOT_CHECKPOINT_FILE="$scratch/tampered.checkpoint" "${command[@]}" eval "$compile" > tamper.log 2>&1; then
        echo 'A checkpoint with tampered code was unexpectedly accepted' >&2
        exit 1
    fi
    grep -E 'wrong AOT artifact kind|invalid AOT' tamper.log
    [[ ! -e proof.lxc ]]
)
echo 'PASS: resumed build matches normal output, runs natively and rejects stale or tampered input'
