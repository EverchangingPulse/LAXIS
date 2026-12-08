#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(/ {copy=0}
  /^\(defn agent-(member\?|context-window|tier|min|reasoning-effort|compaction-threshold|archive-record|archive-prefix-count|list-drop|archive-request) / {copy=1}
  /^\(def agent-(in-child|optimization-profile|attachment-marker|attachment-reserve|compaction-disabled-models|compaction-token-target|archive-enabled|archive-prior-input|archive-prior-tools|task-requests) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > archive.lxs
test "$("${runner[@]}" eval '(compile-file "archive.lxs")')" = '"archive.lxc"'
test "$("${runner[@]}" eval '(do (load "archive.lxc") (car (function-info agent-archive-request)))')" = native
cat > mock.lxs <<'LAXIS'
(def captured nil)
(defn mock-gateway (name body)
    (set captured (append captured (list (list name body))))
    body)
LAXIS
test "$("${runner[@]}" eval '(compile-file "mock.lxs")')" = '"mock.lxc"'
cat > contract.lxs <<'LAXIS'
(do (agent-archive-request mock-gateway "gpt-6.2-sol" '(not-recorded) "A" false)
    (let ((off (list captured agent-archive-prior-input)))
        (set agent-archive-enabled true)
        (set agent-task-requests 5)
        (agent-archive-request mock-gateway "gpt-6.2-sol" '(old first) "B" false)
        (agent-archive-request mock-gateway "gpt-6.2-sol" '(old first next) "B" true)
        (list off (map car captured)
              (map (fn (row) (read (at row 1))) captured)
              agent-archive-prior-input agent-archive-prior-tools)))
LAXIS
original=$("${runner[@]}" eval '(do (load "archive.lxs") (load "mock.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "archive.lxc") (load "mock.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == *'("archive-append" "archive-append")'* &&
    "$native" == *'(5 "gpt-6.2-sol" false "medium" 0 (old first) "B" 96000)'* &&
    "$native" == *'(5 "gpt-6.2-sol" true "low" 2 (next) () 0)'* ]] ||
    { printf 'Interpreter: %s\nNative: %s\n' "$original" "$native" >&2; exit 1; }
printf 'PASS: original Assistant archive requests match ordered delta payloads and in-memory state\n'
