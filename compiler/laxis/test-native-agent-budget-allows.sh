#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

# Keep the original forward call and intervening literal declarations in source order.
awk '
  /^\(defn / {copy=0}
  /^\(defn agent-(budget-unlimited\?|budget-allows\?|estimate) / {copy=1}
  /^\(def agent-(budget|spent|attachment-marker|attachment-reserve) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > allowance.lxs

test "$("${runner[@]}" eval '(compile-file "allowance.lxs")')" = '"allowance.lxc"'
test "$("${runner[@]}" eval '(do (load "allowance.lxc") (car (function-info agent-budget-allows?)))')" = native
cases='(list
  (agent-budget-allows? false 1000)
  (do (set agent-budget 800) (set agent-spent 50) (agent-budget-allows? "" 238))
  (agent-budget-allows? "" 239)
  (do (set agent-attachment-marker "x") (set agent-attachment-reserve 7)
      (agent-budget-allows? "x" 231))
  (agent-budget-allows? "x" 230)
  (try (agent-budget-allows? false 1) (catch error c (list (condition-type c) (ex-message c)))))'
original=$("${runner[@]}" eval "(do (load \"allowance.lxs\") $cases)")
native=$("${runner[@]}" eval "(do (load \"allowance.lxc\") $cases)")
[[ "$native" == "$original" && "$native" == '(true true false false true '* ]]

awk '/^\(defn agent-estimate / {exit} {print}' allowance.lxs > missing-peer.lxs
test "$("${runner[@]}" eval '(compile-file "missing-peer.lxs")')" = '"missing-peer.lxc"'
error=$("${runner[@]}" eval '(try (load "missing-peer.lxc") (catch error c (ex-message c)))')
[[ "$error" == *'agent-estimate'* ]]
printf 'PASS: original Assistant allowance, same-unit forward peer and fail-closed missing peer\n'
