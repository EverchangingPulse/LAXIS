#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn agent-trim / {exit}
  /^\(defn agent-brief / {copy=1}
  copy {print}
' "$root/lib/assistant.lxs" > brief.lxs

test "$("${runner[@]}" eval '(compile-file "brief.lxs")')" = '"brief.lxc"'
test "$("${runner[@]}" eval '(do (load "brief.lxc") (car (function-info agent-brief)))')" = native
cases='(list
  (agent-brief nil "" 0)
  (agent-brief nil "short" 5)
  (agent-brief nil "abcdefgh" 4)
  (agent-brief nil "abcdefgh" 5)
  (agent-brief nil "é☂😀終abcdef" 6)
  (try (agent-brief nil 12 4) (catch error c (list (condition-type c) (ex-message c)))))'
original=$("${runner[@]}" eval "(do (load \"brief.lxs\") $cases)")
native=$("${runner[@]}" eval "(do (load \"brief.lxc\") $cases)")
[[ "$native" == "$original" && "$native" == *'ab… [omitted] …gh'* ]]
printf 'PASS: original Assistant text abbreviation, truncation, Unicode and type parity\n'
