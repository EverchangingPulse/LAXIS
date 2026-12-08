#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn / {copy=0}
  /^\(defn agent-(min|max|budget-unlimited\?|response-maximum) / {copy=1}
  /^\(def agent-(budget|spent) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > maximum.lxs

test "$("${runner[@]}" eval '(compile-file "maximum.lxs")')" = '"maximum.lxc"'
test "$("${runner[@]}" eval '(do (load "maximum.lxc") (car (function-info agent-response-maximum)))')" = native
cases='(list
  (agent-response-maximum)
  (do (set agent-budget 40000) (agent-response-maximum))
  (do (set agent-spent 20000) (agent-response-maximum))
  (do (set agent-spent 39900) (agent-response-maximum))
  (do (set agent-spent 41000) (agent-response-maximum))
  (do (set agent-budget 0) (agent-response-maximum)))'
original=$("${runner[@]}" eval "(do (load \"maximum.lxs\") $cases)")
native=$("${runner[@]}" eval "(do (load \"maximum.lxc\") $cases)")
[[ "$native" == "$original" && "$native" == '(8192 8192 5000 1024 1024 8192)' ]]
printf 'PASS: original Assistant response maximum clamps live budget states\n'
