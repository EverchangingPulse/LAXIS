#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn agent-journal-supported\? / {exit}
  /^\(defn / {copy=0}
  /^\(defn (assistant-join|agent-(context-state|goal-state|goal-open|goal-summary|goal-find|goal-update-fields|goal-update|state|meter-state|archive-record|diagnostic-summary|save)) / {copy=1}
  /^\(def agent-(history|input-total|output-total|total|unknown|pending|receipts|inflight|steering-seen|git-tracking|context-model|context-objective|context-items|goal-objective|goal-steering|goal-criteria|goal-evidence|goal-status|account-total|account-input|account-output|account-unknown|phase|task-requests|global-tools|task-reported|task-cache-samples|task-cached|last-context|stall-retries|progress-blocked|provider-blocked|archive-enabled) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > goal.lxs
test "$("${runner[@]}" eval '(compile-file "goal.lxs")')" = '"goal.lxc"'
test "$("${runner[@]}" eval '(do (load "goal.lxc") (car (function-info agent-goal-update)))')" = native
cat > mock.lxs <<'LAXIS'
(def captured nil)
(defn mock-gateway (name body)
    (set captured (append captured (list (list name body))))
    (if (eq? name "json-string-fields")
        (if (eq? (car body) "good") '("add" "write tests" "") nil)
        nil))
LAXIS
test "$("${runner[@]}" eval '(compile-file "mock.lxs")')" = '"mock.lxc"'
cat > contract.lxs <<'LAXIS'
(do (set agent-archive-enabled true)
    (let ((bad (agent-goal-update mock-gateway "bad"))
          (before agent-goal-criteria)
          (invalid-events (map car captured)))
        (set captured nil)
        (let ((good (agent-goal-update mock-gateway "good")))
            (list bad before invalid-events good (map car captured)
                  (at (car captured) 1) agent-goal-criteria))))
LAXIS
original=$("${runner[@]}" eval '(do (load "goal.lxs") (load "mock.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "goal.lxc") (load "mock.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == *'"Tool error: invalid goal arguments" () ("json-string-fields")'* &&
    "$native" == *'write tests [open]'* &&
    "$native" == *'("json-string-fields" "archive-append" "journal-save" "diagnostic-save")'* ]] ||
    { printf 'Interpreter: %s\nNative: %s\n' "$original" "$native" >&2; exit 1; }
printf 'PASS: original Assistant goal gateway matches validation, state, and ordered native in-memory effects\n'
