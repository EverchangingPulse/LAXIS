#!/usr/bin/env bash
set -euo pipefail

CLI=$(realpath "${1:?Usage: test-stdlib-seeds.sh NATIVE_LISP_CLI}")
cd "$(dirname "$0")/.."
VALIDATOR="$PWD/scripts/test-stdlib-seeds.lisp"

"$CLI" call-task "$VALIDATOR" seed-check-regressions
"$CLI" call-task "$VALIDATOR" seed-check-ide

shopt -s nullglob
libraries=(lib/*.lisp)
if (( ${#libraries[@]} == 0 )); then
    printf 'No standalone Lisp libraries found\n' >&2
    exit 1
fi
for library in "${libraries[@]}"; do
    "$CLI" call-task "$VALIDATOR" seed-check-library "${library##*/}"
done
printf 'All bundled Lisp sources and documentation match standalone source\n'
