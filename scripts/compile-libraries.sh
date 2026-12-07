#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
CLI=${1:-build/lisp}
OUT=${2:-compiled}
mkdir -p "$OUT"
for library in lib/*.lxs; do
    "$CLI" compile-library "$library" "$OUT/$(basename "${library%.lxs}").nlir"
done
"$CLI" run-compiled lib/assistant.lxs "$OUT/assistant.nlir" tests/assistant.lxs
"$CLI" run-compiled lib/assistant.lxs "$OUT/assistant.nlir" tests/assistant-budgeted.lxs
"$CLI" run-compiled lib/assistant.lxs "$OUT/assistant.nlir" tests/assistant-efficiency.lxs

"$CLI" run-compiled lib/assistant.lxs "$OUT/assistant.nlir" tests/agent-team.lxs

"$CLI" run-compiled lib/alien-git.lxs "$OUT/alien-git.nlir" tests/alien-git.lxs
