#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

grep -E '^\(def agent-account-(total|input|output|unknown) |^\(defn agent-meter-state ' "$root/lib/assistant.lxs" > meter.lxs
test "$("${runner[@]}" eval '(compile-file "meter.lxs")')" = '"meter.lxc"'
test "$("${runner[@]}" eval '(do (load "meter.lxc") (car (function-info agent-meter-state)))')" = native
cases='(list (agent-meter-state)
  (do (set agent-account-total 4500000000) (set agent-account-input 900)
      (set agent-account-output 70) (set agent-account-unknown 5)
      (agent-meter-state)))'
original=$("${runner[@]}" eval "(do (load \"meter.lxs\") $cases)")
native=$("${runner[@]}" eval "(do (load \"meter.lxc\") $cases)")
[[ "$native" == "$original" && "$native" == '((1 0 0 0 0) (1 4500000000 900 70 5))' ]]
printf 'PASS: original Assistant account-meter snapshots match live field values and order\n'
