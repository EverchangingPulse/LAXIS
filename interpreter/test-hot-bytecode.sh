#!/usr/bin/env bash
# Evaluate the guest interpreter itself, with no Studio or native compiler.
set -euo pipefail
if (( $# != 1 )); then echo "Usage: $0 LAXIS_BOOTSTRAP" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
root=$(cd -- "$(dirname -- "$0")" && pwd)
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cat "$root/laxis-interpreter.lxs" "$root/tests-hot-bytecode.lxs" > "$w/suite.lxs"
"$bootstrap" call-task "$w/suite.lxs" hot-checks ""
cat "$root/laxis-interpreter.lxs" "$root/../tests/interpreter-rooted-operands.lxs" > "$w/rooted.lxs"
"$bootstrap" call-task "$w/rooted.lxs" check-rooted-operands ""
cat "$root/laxis-interpreter.lxs" "$root/../tests/interpreter-rooted-lexical.lxs" > "$w/lexical.lxs"
"$bootstrap" call-task "$w/lexical.lxs" check-rooted-lexical ""
cat "$root/laxis-interpreter.lxs" "$root/../tests/interpreter-rooted-cleanup.lxs" > "$w/cleanup.lxs"
"$bootstrap" call-task "$w/cleanup.lxs" check-rooted-cleanup ""
cat "$root/laxis-interpreter.lxs" "$root/../tests/interpreter-rooted-map.lxs" > "$w/map.lxs"
"$bootstrap" call-task "$w/map.lxs" check-rooted-callback-map ""
cat "$root/laxis-interpreter.lxs" \
    "$root/../compiler/laxis/android-runtime/studio_runtime_worker.lxs" \
    "$root/../tests/studio-debug-direct-worker.lxs" > "$w/debug-worker.lxs"
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-direct-worker ""
cat "$root/../compiler/laxis/android-runtime/studio_runtime_debug.lxs" \
    "$root/../tests/studio-debug-direct-lifecycle.lxs" > "$w/debug-lifecycle.lxs"
"$bootstrap" call-task "$w/debug-lifecycle.lxs" verify-studio-debug-direct-lifecycle ""
