#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

sed -n '/^(defn agent-archive-prefix-count /,/^(defn agent-archive-request /p' "$root/lib/assistant.lxs" | sed '$d' > prefix.lxs
test "$("${runner[@]}" eval '(compile-file "prefix.lxs")')" = '"prefix.lxc"'
test "$("${runner[@]}" eval '(do (load "prefix.lxc") (list (car (function-info agent-archive-prefix-count)) (car (function-info agent-list-drop))))')" = '(native native)'
cat > contract.lxs <<'LAXIS'
(list (agent-archive-prefix-count '(a b c) '(a q r) 0)
      (agent-archive-prefix-count '(a b) '(a b c) 7)
      (agent-archive-prefix-count nil '(a b c) 7)
      (agent-list-drop '(a b c d) 2)
      (agent-list-drop '(a b c d) 0)
      (agent-list-drop '(a b c d) 7)
      (let ((values (range 4096)))
          (list (agent-archive-prefix-count values values 0)
                (length (agent-list-drop values 4095))))
      (try (agent-list-drop 9 2) (catch error c (list (condition-type c) (ex-message c)))))
LAXIS
original=$("${runner[@]}" eval '(do (load "prefix.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "prefix.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == '(1 9 7 (c d) (a b c d) () (4096 1)'* ]] ||
    { printf 'Interpreter: %s\nNative: %s\n' "$original" "$native" >&2; exit 1; }
printf 'PASS: original Assistant prefix and drop match values, errors, and 4096 tail calls\n'
