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
  /^\(defn agent-(context-state|goal-state|state|meter-state|diagnostic-summary|save) / {copy=1}
  /^\(def agent-(history|input-total|output-total|total|unknown|pending|receipts|inflight|steering-seen|git-tracking|context-model|context-objective|context-items|goal-objective|goal-steering|goal-criteria|goal-evidence|goal-status|account-total|account-input|account-output|account-unknown|phase|task-requests|global-tools|task-reported|task-cache-samples|task-cached|last-context|stall-retries|progress-blocked|provider-blocked|archive-enabled) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > save.lxs
test "$("${runner[@]}" eval '(compile-file "save.lxs")')" = '"save.lxc"'
test "$("${runner[@]}" eval '(do (load "save.lxc") (car (function-info agent-save)))')" = native
cat > mock.lxs <<'LAXIS'
(def captured nil)
(defn mock-gateway (name body)
    (set captured (append captured (list (list name body))))
    body)
LAXIS
test "$("${runner[@]}" eval '(compile-file "mock.lxs")')" = '"mock.lxc"'
cat > contract.lxs <<'LAXIS'
(do (set agent-history '("PRIVATE-JOURNAL"))
    (set agent-account-total 42)
    (agent-save mock-gateway)
    (let ((first captured))
        (set agent-archive-enabled true)
        (set captured nil)
        (agent-save mock-gateway)
        (list (map car first) (map car captured)
              (text-contains? (car (at (car captured) 1)) "PRIVATE-JOURNAL")
              (at (at (car captured) 1) 1)
              (text-contains? (at (at captured 1) 1) "PRIVATE-JOURNAL"))))
LAXIS
original=$("${runner[@]}" eval '(do (load "save.lxs") (load "mock.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "save.lxc") (load "mock.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == '(("journal-save") ("journal-save" "diagnostic-save") true "(1 42 0 0 0)" false)' ]] ||
    { printf 'Interpreter: %s\nNative: %s\n' "$original" "$native" >&2; exit 1; }
printf 'PASS: original Assistant save calls match order, journal and privacy-filtered diagnostics using a native in-memory mock\n'
