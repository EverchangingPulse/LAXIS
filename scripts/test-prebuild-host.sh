#!/usr/bin/env bash
set -euo pipefail
project=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
pids=()
cleanup() {
    local pid
    for pid in "${pids[@]}"; do kill "$pid" 2>/dev/null || true; done
    for pid in "${pids[@]}"; do wait "$pid" 2>/dev/null || true; done
    rm -rf "$work"
}
trap cleanup EXIT

run_one() {
    local label=$1 script=$2
    printf 'CHECK %s\n' "$label"
    bash "$project/scripts/$script" >"$work/$label.log" 2>&1
}

jobs=${PREBUILD_JOBS:-2}
if [[ $jobs != 1 && $jobs != 2 ]]; then
    echo 'PREBUILD_JOBS must be 1 or 2' >&2
    exit 1
fi
status=0
if [[ $jobs == 1 ]]; then
    run_one host-tools test-chat-tools-host.sh || status=1
    run_one host-auth test-chat-auth-host.sh || status=1
else
    run_one host-tools test-chat-tools-host.sh & pids+=("$!")
    run_one host-auth test-chat-auth-host.sh & pids+=("$!")
    for pid in "${pids[@]}"; do
        if ! wait "$pid"; then status=1; fi
    done
    pids=()
fi
for label in host-tools host-auth; do
    printf '\n=== %s ===\n' "$label"
    cat "$work/$label.log"
done
if (( status )); then
    echo 'One or more pre-build host checks failed.' >&2
    exit "$status"
fi
printf '\nPASS pre-build host checks\n'
