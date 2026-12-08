#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

awk '
  /^\(defn agent-archive-record / {exit}
  /^\(defn / {copy=0}
  /^\(defn agent-(meter-state|restore-meter) / {copy=1}
  /^\(def agent-account-(total|input|output|unknown) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > meter.lxs
test "$("${runner[@]}" eval '(compile-file "meter.lxs")')" = '"meter.lxc"'
test "$("${runner[@]}" eval '(do (load "meter.lxc") (car (function-info agent-restore-meter)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-meter (value)
    (try (agent-restore-meter value)
         (catch error c (list (condition-type c) (ex-message c) (ex-data c)))))
(list (agent-meter-state)
      (do (agent-restore-meter "(1 4500000000 900 70 5)") (agent-meter-state))
      (do (agent-restore-meter "") (agent-meter-state))
      (bad-meter "(2 81 82 83 84)")
      (bad-meter "(1 81 82)")
      (bad-meter "99")
      (bad-meter "(")
      (agent-meter-state))
LAXIS
original=$("${runner[@]}" eval '(do (load "meter.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "meter.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == '((1 0 0 0 0) (1 4500000000 900 70 5) (1 4500000000 900 70 5)'* &&
   "$native" == *'Unsupported local account meter version'*'(1 4500000000 900 70 5))' ]] ||
    { printf 'Interpreter: %s\nNative: %s\n' "$original" "$native" >&2; exit 1; }
printf 'PASS: original Assistant account-meter restore matches live state, reader and version errors\n'
