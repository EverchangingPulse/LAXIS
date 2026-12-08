#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn / {copy=0}
  /^\(defn agent-(context-state|goal-state|state) / {copy=1}
  /^\(def agent-(history|input-total|output-total|total|unknown|pending|receipts|inflight|steering-seen|git-tracking|context-model|context-objective|context-items|goal-objective|goal-steering|goal-criteria|goal-evidence|goal-status) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > journal.lxs
test "$("${runner[@]}" eval '(compile-file "journal.lxs")')" = '"journal.lxc"'
test "$("${runner[@]}" eval '(do (load "journal.lxc") (car (function-info agent-state)))')" = native
cat > contract.lxs <<'LAXIS'
(list (agent-state)
    (do (set agent-history '("first" "second"))
        (set agent-input-total 100) (set agent-output-total 20)
        (set agent-total 120) (set agent-pending "hold")
        (set agent-context-model "model-A") (set agent-goal-objective "save")
        (set agent-git-tracking '(safe record))
        (agent-state)))
LAXIS
original=$("${runner[@]}" eval '(do (load "journal.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "journal.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == *'(5 ("first" "second") 100 20 120 '* &&
    "$native" == *'("model-A" "" ()) ("save" () () () "idle") (safe record)'* ]] ||
    { printf 'Interpreter: %s\nNative: %s\n' "$original" "$native" >&2; exit 1; }
printf 'PASS: original version-five Assistant journal matches all 13 fields and nested snapshots\n'
