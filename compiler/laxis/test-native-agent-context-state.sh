#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn agent-goal-start / {exit}
  /^\(def agent-context-(model|objective|items) / {print; next}
  /^\(defn agent-context-clear / {copy=1}
  copy {print}
' "$root/lib/assistant.lxs" > context.lxs

test "$("${runner[@]}" eval '(compile-file "context.lxs")')" = '"context.lxc"'
test "$("${runner[@]}" eval '(do (load "context.lxc") (list (car (function-info agent-context-state)) (car (function-info agent-context-clear)) (car (function-info agent-context-restore))))')" = '(native native native)'
cases='(list
  (agent-context-state)
  (do (set agent-context-model "local") (set agent-context-objective "étude")
      (set agent-context-items (quote (1 "item"))) (agent-context-state))
  (do (agent-context-clear) (agent-context-state)))'
original=$("${runner[@]}" eval "(do (load \"context.lxs\") $cases)")
native=$("${runner[@]}" eval "(do (load \"context.lxc\") $cases)")
[[ "$native" == "$original" && "$native" == '(("" "" ()) ("local" "étude" (1 "item")) ("" "" ()))' ]]
restores='(list
  (do (agent-context-restore (quote ("local" "étude" ("first" "second")))) (agent-context-state))
  (try (agent-context-restore 42) (catch error c (ex-message c)))
  (try (agent-context-restore (quote ("local" 42 ()))) (catch error c (ex-message c)))
  (try (agent-context-restore (quote ("local" "goal" (1 "second")))) (catch error c (ex-message c)))
  (agent-context-state)
  (do (agent-context-restore (quote ("local" "empty" ()))) (agent-context-state)))'
original=$("${runner[@]}" eval "(do (load \"context.lxs\") $restores)")
native=$("${runner[@]}" eval "(do (load \"context.lxc\") $restores)")
[[ "$native" == "$original" && "$native" == *'("local" "étude" ("first" "second")) ("local" "empty" ())'* ]]
printf 'PASS: original Assistant context state, reset, restore and validation-before-write\n'
