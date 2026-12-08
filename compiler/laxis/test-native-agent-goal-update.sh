#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn agent-goal-update / {exit}
  /^\(defn / {copy=0}
  /^\(defn (assistant-join|agent-goal-open|agent-goal-summary|agent-goal-find|agent-goal-update-fields) / {copy=1}
  /^\(def agent-goal-(objective|criteria|status|evidence) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > fields.lxs

test "$("${runner[@]}" eval '(compile-file "fields.lxs")')" = '"fields.lxc"'
test "$("${runner[@]}" eval '(do (load "fields.lxc") (car (function-info agent-goal-update-fields)))')" = native
cat > contract.lxs <<'LAXIS'
(list (agent-goal-update-fields "status" "" "")
      (agent-goal-update-fields "add" "" "")
      (agent-goal-update-fields "verify" "no such goal" "id")
      (agent-goal-update-fields "add" "write tests" "")
      (agent-goal-update-fields "add" "write tests" "")
      (agent-goal-update-fields "verify" "write tests" "absent")
      (do (set agent-goal-evidence '(("ok" "write_project_file")))
          (agent-goal-update-fields "verify" "write tests" "ok"))
      (agent-goal-update-fields "reopen" "write tests" "")
      (agent-goal-update-fields "not-an-action" "write tests" "")
      (do (set agent-goal-criteria (map (fn (x) (list (text+ x) "open" "")) (range 32)))
          (agent-goal-update-fields "add" "cap" ""))
      (length agent-goal-criteria)
      (try (agent-goal-update-fields "add" 7 "")
           (catch error c (list (condition-type c) (ex-message c)))))
LAXIS
original=$("${runner[@]}" eval '(do (load "fields.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "fields.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == *'write tests [evidence-linked] write_project_file ok'* &&
    "$native" == *'write tests [open]'* && "$native" == *'"Tool error: criteria limit reached" 32'* ]]
printf 'PASS: original Assistant goal update, verification, reopening and caps match\n'
