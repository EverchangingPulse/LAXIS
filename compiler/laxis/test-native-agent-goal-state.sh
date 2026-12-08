#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn agent-goal-restore / {exit}
  /^\(def agent-goal-(objective|steering|criteria|evidence|status) / {print; next}
  /^\(defn agent-goal-start / {copy=1}
  copy {print}
' "$root/lib/assistant.lxs" > goal.lxs

test "$("${runner[@]}" eval '(compile-file "goal.lxs")')" = '"goal.lxc"'
test "$("${runner[@]}" eval '(do (load "goal.lxc") (car (function-info agent-goal-state)))')" = native
cases='(list
  (agent-goal-state)
  (do (agent-goal-start "réviser") (agent-goal-state))
  (do (set agent-goal-criteria (quote ("first"))) (set agent-goal-evidence (quote ("done"))) (agent-goal-state))
  (do (agent-goal-start "") (agent-goal-state)))'
original=$("${runner[@]}" eval "(do (load \"goal.lxs\") $cases)")
native=$("${runner[@]}" eval "(do (load \"goal.lxc\") $cases)")
[[ "$native" == "$original" && "$native" == '(("" () () () "idle") ("réviser" () () () "running") ("réviser" () ("first") ("done") "running") ("" () () () "idle"))' ]]
printf 'PASS: original Assistant goal snapshot reads current native state and reset\n'
