#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn agent-save / {exit}
  /^\(defn / {copy=0}
  /^\(defn agent-diagnostic-summary / {copy=1}
  /^\(def agent-(phase|inflight|task-requests|global-tools|task-reported|task-cache-samples|task-cached|last-context|context-items|pending|stall-retries|progress-blocked|provider-blocked) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > diagnostic.lxs
test "$("${runner[@]}" eval '(compile-file "diagnostic.lxs")')" = '"diagnostic.lxc"'
test "$("${runner[@]}" eval '(do (load "diagnostic.lxc") (car (function-info agent-diagnostic-summary)))')" = native
cat > contract.lxs <<'LAXIS'
(list (agent-diagnostic-summary "")
    (do (set agent-phase "active")
        (set agent-inflight "tool: PRIVATE-INPUT")
        (set agent-task-requests 5) (set agent-global-tools 4)
        (set agent-task-cache-samples 2) (set agent-task-cached 17)
        (set agent-context-items '("PRIVATE-CONTEXT"))
        (agent-diagnostic-summary "PRIVATE-CHECKPOINT"))
    (do (set agent-inflight "response: PRIVATE-RESPONSE")
        (set agent-pending "PRIVATE-TASK")
        (set agent-progress-blocked "PRIVATE-PROGRESS")
        (set agent-provider-blocked "PRIVATE-PROVIDER")
        (agent-diagnostic-summary "café"))
    (try (agent-diagnostic-summary true)
         (catch error c (list (condition-type c) (ex-message c)))))
LAXIS
original=$("${runner[@]}" eval '(do (load "diagnostic.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "diagnostic.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == *'Operation: tool'* && "$native" == *'Operation: response'* &&
   "$native" == *'Cached input tokens: 17'* && "$native" != *'PRIVATE-'* ]] ||
    { printf 'Interpreter: %s\nNative: %s\n' "$original" "$native" >&2; exit 1; }
printf 'PASS: original Assistant diagnostics match and exclude journal and task contents\n'
