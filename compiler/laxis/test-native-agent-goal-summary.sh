#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn agent-goal-record-evidence / {exit}
  /^\(defn / {copy=0}
  /^\(defn (assistant-join|agent-goal-open|agent-goal-summary) / {copy=1}
  /^\(def agent-goal-(objective|criteria|status) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > summary.lxs

test "$("${runner[@]}" eval '(compile-file "summary.lxs")')" = '"summary.lxc"'
test "$("${runner[@]}" eval '(do (load "summary.lxc") (list (car (function-info agent-goal-open)) (car (function-info agent-goal-summary))))')" = '(native native)'
cases='(list
  (agent-goal-summary)
  (do (set agent-goal-objective "réviser") (set agent-goal-status "running")
      (set agent-goal-criteria (quote (("draft" "open" "") ("review" "evidence-linked" "ok"))))
      (agent-goal-summary))
  (do (set agent-goal-criteria (quote (("review" "evidence-linked" "ok")))) (agent-goal-summary))
  (do (set agent-goal-criteria (quote (("missing state"))))
      (try (agent-goal-summary) (catch error c (list (condition-type c) (ex-message c))))))'
original=$("${runner[@]}" eval "(do (load \"summary.lxs\") $cases)")
native=$("${runner[@]}" eval "(do (load \"summary.lxc\") $cases)")
[[ "$native" == "$original" && "$native" == *'1/2 evidence-linked'* && "$native" == *'1/1 evidence-linked'* ]]
rebound=$("${runner[@]}" eval '(do (load "summary.lxc")
  (def touched false)
  (set agent-goal-open (fn () (set touched true) nil))
  (list (try (agent-goal-summary) (catch error c (ex-message c))) touched))')
[[ "$rebound" == *'requires a verified native target: agent-goal-open'*' false)' ]]
printf 'PASS: original Assistant goal summary matches live criteria and malformed-state errors\n'
