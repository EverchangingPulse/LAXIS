#!/usr/bin/env bash
# The operator stays verified; its first-class callback keeps live lookup.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
root=$(cd "$(dirname "$0")/../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
grep -A1 '^[(]defn agent-answer ' "$root/lib/assistant.lxs" > fold.lxs
test "$("$@" eval '(compile-file "fold.lxs")')" = '"fold.lxc"'
answer=$("$@" eval '(do (load "fold.lxc") (list (car (function-info agent-answer)) (agent-answer (quote ((nil nil "a") (nil nil "") (nil nil "β")))) (agent-answer nil)))')
test "$answer" = '(native "aβ" "")'
if "$@" eval '(do (load "fold.lxc") (def text+ (fn (a b) "unverified")) (agent-answer (quote ((nil nil "a")))))' > unverified.log 2>&1; then
    echo "Expected the native reduce route to reject an unverified callback" >&2
    exit 1
fi
grep -Fq 'compiled reduce requires a verified native callback' unverified.log
echo 'PASS: original Assistant fold runs natively and rejects an unverified callback'
