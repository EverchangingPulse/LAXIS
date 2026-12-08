#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn agent-goal-find / {exit}
  /^\(defn / {copy=0}
  /^\(defn (ag-take|assistant-executor\?|assistant-edit\?|assistant-result-status|agent-goal-record-evidence) / {copy=1}
  /^\(def agent-goal-evidence / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > evidence.lxs

test "$("${runner[@]}" eval '(compile-file "evidence.lxs")')" = '"evidence.lxc"'
test "$("${runner[@]}" eval '(do (load "evidence.lxc") (car (function-info agent-goal-record-evidence)))')" = native
cat > contract.lxs <<'LAXIS'
(do
    (agent-goal-record-evidence "1" "goal_update" "")
    (agent-goal-record-evidence "2" "propose_agent_command" "")
    (agent-goal-record-evidence "3" "call_agent" "")
    (agent-goal-record-evidence "4" "run_terminal" "line\n[exit 0]")
    (agent-goal-record-evidence "5" "git_task" "FAIL [exit 0]")
    (agent-goal-record-evidence "6" "git_task" "line\n[exit 1]")
    (agent-goal-record-evidence "7" "ide_task" "line\n[exit 0]")
    (agent-goal-record-evidence "8" "write_project_file" "saved")
    (agent-goal-record-evidence "9" "replace_ide_text" "Tool error: interrupted")
    (agent-goal-record-evidence "10" "unrelated" "")
    (let ((small agent-goal-evidence))
        (set agent-goal-evidence (range 130))
        (agent-goal-record-evidence "11" "write_ide_file" "saved")
        (list small (length agent-goal-evidence) (car agent-goal-evidence)
              (try (agent-goal-record-evidence "12" "write_ide_file" true)
                   (catch error c (list (condition-type c) (ex-message c)))))))
LAXIS
original=$("${runner[@]}" eval '(do (load "evidence.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "evidence.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == '((''("8" "write_project_file") ("7" "ide_task") ("4" "run_terminal")) 128 ("11" "write_ide_file") '* ]]
printf 'PASS: original Assistant evidence rules match, with a 128-item cap and no external effects\n'
