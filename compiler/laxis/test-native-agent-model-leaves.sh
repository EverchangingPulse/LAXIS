#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn agent-preferred / {exit}
  /^\(/ {copy=0}
  /^\(defn agent-(member\?|context-window|tier) / {copy=1}
  copy {print}
' "$root/lib/assistant.lxs" > models.lxs
test "$("${runner[@]}" eval '(compile-file "models.lxs")')" = '"models.lxc"'
test "$("${runner[@]}" eval '(do (load "models.lxc") (list (car (function-info agent-context-window)) (car (function-info agent-tier))))')" = '(native native)'
cases='(map (fn (model) (list (agent-context-window model) (agent-tier model)))
  (quote ("gpt-6.2-astra" "gpt-6.2-sol" "gpt-6.1-terra" "gpt-6-luna" "unknown-sol" "")))'
original=$("${runner[@]}" eval "(do (load \"models.lxs\") $cases)")
native=$("${runner[@]}" eval "(do (load \"models.lxc\") $cases)")
[[ "$native" == "$original" && "$native" == '((1050000 4) (1050000 3) (1050000 2) (1050000 1) (-1 3) (-1 0))' ]] ||
    { printf 'Interpreter: %s\nNative: %s\n' "$original" "$native" >&2; exit 1; }
printf 'PASS: original Assistant model windows and tiers match, including unknown models\n'
