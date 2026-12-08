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
  /^\(defn (ag-all\?|agent-(git-track-valid\?|context-clear|context-state|context-restore|goal-start|goal-state|goal-restore|state|journal-supported\?|restore)) / {copy=1}
  /^\(def agent-(history|input-total|output-total|total|unknown|pending|receipts|inflight|steering-seen|git-tracking|context-model|context-objective|context-items|goal-objective|goal-steering|goal-criteria|goal-evidence|goal-status) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > restore.lxs
test "$("${runner[@]}" eval '(compile-file "restore.lxs")')" = '"restore.lxc"'
test "$("${runner[@]}" eval '(do (load "restore.lxc") (car (function-info agent-restore)))')" = native
cat > contract.lxs <<'LAXIS'
(list (do (agent-restore "(1 (old) 100 20 120 0 \"finish\" () \"\")")
          (agent-state))
      (do (agent-restore "(5 (live) 200 30 230 1 \"new\" () \"\" () (\"model\" \"objective\" (\"context\")) (\"goal\" () () () \"running\") (\"repo\" \"https://github.com/example/demo\" \"chatgpt/test\"))")
          (agent-state))
      (do (agent-restore "") (agent-state))
      (try (agent-restore "(9 8 7)")
           (catch error c (list (condition-type c) (ex-message c) (ex-data c))))
      (try (agent-restore "(")
           (catch error c (list (condition-type c) (ex-message c) (ex-data c)))))
LAXIS
original=$("${runner[@]}" eval '(do (load "restore.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "restore.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == *'(5 (old) 100 20 120 0 "finish"'* &&
   "$native" == *'("model" "objective" ("context")) ("goal" () () () "running") ("repo" "https://github.com/example/demo" "chatgpt/test")'* &&
   "$native" == *'Unsupported local agent journal version'* ]] ||
    { printf 'Interpreter: %s\nNative: %s\n' "$original" "$native" >&2; exit 1; }
printf 'PASS: original Assistant journal restore matches versioned data, resets and reader errors\n'
