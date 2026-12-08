#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(/ {copy=0}
  /^\(defn (assistant-emit|agent-(max|budget-unlimited\?|member\?|context-window|usage-details-label|usage-label|usage)) / {copy=1}
  /^\(def agent-(optimization-profile|local-route-count|task-requests|task-reported|global-tools|observation-cache-hits|observation-omitted-length|source-index-hits|compaction-count|context-handoffs|task-cache-samples|task-cached|task-cache-input|task-write-samples|task-cache-writes|task-reasoning-samples|task-reasoning|budget|spent|task-unmetered|total|input-total|output-total|unknown|account-total|account-unknown|last-context|stall-reserve) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > usage.lxs
test "$("${runner[@]}" eval '(compile-file "usage.lxs")')" = '"usage.lxc"'
test "$("${runner[@]}" eval '(do (load "usage.lxc") (car (function-info agent-usage-label)))')" = native
cat > mock.lxs <<'LAXIS'
(defn mock-gateway (name body) unit (list name body))
LAXIS
test "$("${runner[@]}" eval '(compile-file "mock.lxs")')" = '"mock.lxc"'
cat > contract.lxs <<'LAXIS'
(list (agent-usage-details-label)
      (do (set agent-budget 500) (set agent-spent 150)
          (set agent-last-context 50000)
          (agent-usage mock-gateway "gpt-6.2-sol"))
      (do (set agent-budget 0) (set agent-task-unmetered true)
          (set agent-task-cache-samples 2) (set agent-task-cached 30)
          (set agent-task-cache-input 100)
          (agent-usage-label "unknown")))
LAXIS
original=$("${runner[@]}" eval '(do (load "usage.lxs") (load "mock.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "usage.lxc") (load "mock.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == *'Task 150/500 tokens | 350 remaining (70%)'* &&
    "$native" == *'local limit disabled | some usage unknown'* &&
    "$native" == *'Cached input: 30/100 tokens with cache breakdown (2 responses)'* &&
    "$native" == *'ChatGPT subscription remaining: not reported by this connection'* ]] ||
    { printf 'Interpreter: %s\nNative: %s\n' "$original" "$native" >&2; exit 1; }
printf 'PASS: original Assistant usage labels and mock output match finite, unlimited and unknown values\n'
