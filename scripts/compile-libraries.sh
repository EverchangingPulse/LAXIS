#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
CLI=${1:-build/lisp}
OUT=${2:-compiled}
mkdir -p "$OUT"
for library in lib/*.lisp; do
    "$CLI" compile-library "$library" "$OUT/$(basename "${library%.lisp}").nlir"
done
"$CLI" run-compiled lib/assistant.lisp "$OUT/assistant.nlir" tests/assistant.lisp
"$CLI" run-compiled lib/assistant.lisp "$OUT/assistant.nlir" tests/assistant-budgeted.lisp
"$CLI" run-compiled lib/assistant.lisp "$OUT/assistant.nlir" tests/assistant-efficiency.lisp

"$CLI" run-compiled lib/assistant.lisp "$OUT/assistant.nlir" tests/agent-team.lisp

"$CLI" run-compiled lib/alien-git.lisp "$OUT/alien-git.nlir" tests/alien-git.lisp
