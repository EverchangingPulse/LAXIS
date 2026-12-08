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
  /^\(defn agent-(usage-field|count-valid\?|record-usage-details) / {copy=1}
  /^\(def agent-task-(reported|cached|cache-input|cache-samples|cache-writes|write-samples|reasoning|reasoning-samples) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > usage.lxs
test "$("${runner[@]}" eval '(compile-file "usage.lxs")')" = '"usage.lxc"'
test "$("${runner[@]}" eval '(do (load "usage.lxc") (list (car (function-info agent-usage-field)) (car (function-info agent-record-usage-details))))')" = '(native native)'
cat > contract.lxs <<'LAXIS'
(defn counters ()
    (list agent-task-reported agent-task-cached agent-task-cache-input agent-task-cache-samples
          agent-task-cache-writes agent-task-write-samples agent-task-reasoning agent-task-reasoning-samples))
(list (agent-usage-field '(ok 42) 1 77)
      (agent-usage-field '(ok 42) 2 77)
      (do (agent-record-usage-details '(ok 50 30 80 0 10 5 4)) (counters))
      (do (agent-record-usage-details '(ok 5 7 -1 0 -1 20 6)) (counters))
      (do (agent-record-usage-details '(ok 2 3 5)) (counters))
      (try (agent-usage-field '(ok) -1 77)
           (catch error c (list (condition-type c) (ex-message c)))))
LAXIS
original=$("${runner[@]}" eval '(do (load "usage.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "usage.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == '(42 77 (80 10 50 1 4 1 5 1) (80 10 50 1 4 1 5 1) (85 10 50 1 4 1 5 1)'* ]] ||
    { printf 'Interpreter: %s\nNative: %s\n' "$original" "$native" >&2; exit 1; }
printf 'PASS: original Assistant usage fallback, accounting and errors match on synthetic data\n'
