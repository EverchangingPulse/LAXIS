#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
# Absolute runner paths allow both executions to use a disposable source directory.
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

# Copy exactly the two original state declarations and the original estimator.
awk '
  /^\(def agent-attachment-(marker|reserve) / {print}
  /^\(defn agent-context-capture / {exit}
  /^\(defn agent-estimate / {copy=1}
  copy {print}
' "$root/lib/assistant.lxs" > estimate.lxs

test "$("${runner[@]}" eval '(compile-file "estimate.lxs")')" = '"estimate.lxc"'
test "$("${runner[@]}" eval '(do (load "estimate.lxc") (car (function-info agent-estimate)))')" = native
cases='(list (agent-estimate "") (agent-estimate "éé")
  (do (set agent-attachment-marker "::inline::") (set agent-attachment-reserve 7)
      (agent-estimate "x::inline::"))
  (agent-estimate "miss") (agent-estimate "::inline:: ::inline::")
  (try (agent-estimate 12) (catch error c (list (condition-type c) (ex-message c)))))'
original=$("${runner[@]}" eval "(do (load \"estimate.lxs\") $cases)")
native=$("${runner[@]}" eval "(do (load \"estimate.lxc\") $cases)")
[[ "$native" == "$original" && "$native" == '(512 516 530 516 540 '* ]]
printf 'PASS: original Assistant estimator bytes, attachment reserve, and type parity\n'
