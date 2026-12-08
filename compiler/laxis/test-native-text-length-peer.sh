#!/usr/bin/env bash
# The ordinary lexical path can check a computed text operand.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
root=$(cd "$(dirname "$0")/../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
{
    printf '%s\n' '(def agent-context-payload-limit 4)'
    grep -A1 '^[(]defn agent-context-handoff-needed? ' "$root/lib/assistant.lxs"
    printf '%s\n' '(defn assistant-array (input) (let ((text input)) (set text (text+ text "")) text))'
} > length.lxs
test "$("$@" eval '(compile-file "length.lxs")')" = '"length.lxc"'
test "$("$@" eval '(do (load "length.lxc") (list (car (function-info agent-context-handoff-needed?)) (agent-context-handoff-needed? "1234") (agent-context-handoff-needed? "12345")))')" = '(native false true)'
echo 'PASS: original Assistant predicate checks computed text natively'
