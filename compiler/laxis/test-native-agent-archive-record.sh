#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn agent-archive-prefix-count / {exit}
  /^\(defn / {copy=0}
  /^\(defn agent-archive-record / {copy=1}
  /^\(def agent-archive-enabled / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > archive-record.lxs

test "$("${runner[@]}" eval '(compile-file "archive-record.lxs")')" = '"archive-record.lxc"'
test "$("${runner[@]}" eval '(do (load "archive-record.lxc") (car (function-info agent-archive-record)))')" = native
cat > mock.lxs <<'LAXIS'
(defn mock-gateway (name body) unit (list name body))
LAXIS
test "$("${runner[@]}" eval '(compile-file "mock.lxs")')" = '"mock.lxc"'
cat > contract.lxs <<'LAXIS'
(let ((off (agent-archive-record mock-gateway "disabled" '("must not reach mock"))))
    (set agent-archive-enabled true)
    (list off (agent-archive-record mock-gateway "goal" '("review" 7))))
LAXIS
original=$("${runner[@]}" eval '(do (load "archive-record.lxs") (load "mock.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "archive-record.lxc") (load "mock.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == *'("archive-append"'* && "$native" != *'disabled'* ]]
printf 'PASS: original Assistant archive gate and payload match using an in-memory mock\n'
