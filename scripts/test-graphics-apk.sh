#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ ${1:-} == --adb ]]; then shift; exec bash scripts/test-graphics-adb.sh "$@"; fi
command -v python >/dev/null || { echo 'Install Python: pkg install python'; exit 2; }
exec python scripts/graphics-local.py "$@"
