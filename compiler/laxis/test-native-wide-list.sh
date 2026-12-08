#!/usr/bin/env bash
# The ordinary list constructor preserves all argument values above eight inputs.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
cat > wide.lxs <<'LAXIS'
(defn build-wide-list (n)
    (list n (+ n 1) (+ n 2) (+ n 3) (+ n 4) (+ n 5) (+ n 6)
        (+ n 7) (+ n 8) (+ n 9) (+ n 10) (+ n 11) (+ n 12) (+ n 13)))
LAXIS
test "$("$@" eval '(compile-file "wide.lxs")')" = '"wide.lxc"'
test "$("$@" eval '(do (load "wide.lxc") (list (car (function-info build-wide-list)) (build-wide-list 1)))')" = '(native (1 2 3 4 5 6 7 8 9 10 11 12 13 14))'
echo 'PASS: guarded 14-element list executes natively'
