#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn agent-context-clear / {exit}
  /^\(defn agent-trim / {copy=1}
  copy {print}
' "$root/lib/assistant.lxs" > trim.lxs

test "$("${runner[@]}" eval '(compile-file "trim.lxs")')" = '"trim.lxc"'
test "$("${runner[@]}" eval '(do (load "trim.lxc") (car (function-info agent-trim)))')" = native
cases='(list
  (agent-trim nil 4 100)
  (agent-trim (quote (1 2 3 4 5 6)) 4 100)
  (agent-trim (quote ("ααα" "βββ" "γγγ" "δδδ")) 4 0)
  (agent-trim (quote (1 2)) 4 0)
  (agent-trim (range 4096) 8 1000)
  (try (agent-trim (quote (1 . 2)) 4 100) (catch error c (list (condition-type c) (ex-message c)))))'
original=$("${runner[@]}" eval "(do (load \"trim.lxs\") $cases)")
native=$("${runner[@]}" eval "(do (load \"trim.lxc\") $cases)")
[[ "$native" == "$original" && "$native" == *'(4088 4089 4090 4091 4092 4093 4094 4095)'* ]]
printf 'PASS: original Assistant trim limits, long native tail and malformed-data parity\n'
