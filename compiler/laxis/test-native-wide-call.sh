#!/usr/bin/env bash
# Check the existing ordinary call ABI with more than eight named arguments.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
cat > caller.lxs <<'LAXIS'
(defn call-fourteen (n)
    (let ((x n))
        (set x (+ x 1))
        (gather-fourteen x 2 3 4 5 6 7 8 9 10 11 12 13 14)))
LAXIS
cat > callee.lxs <<'LAXIS'
(defn gather-fourteen (a b c d e f g h i j k l m n)
    (list a b c d e f g h i j k l m n))
LAXIS
cat caller.lxs callee.lxs > both.lxs
test "$("$@" eval '(compile-file "both.lxs")')" = '"both.lxc"'
answer=$("$@" eval '(do (load "both.lxc") (list (car (function-info call-fourteen)) (car (function-info gather-fourteen)) (call-fourteen 89)))')
echo "$answer"
test "$answer" = '(native native (90 2 3 4 5 6 7 8 9 10 11 12 13 14))'
if "$@" eval '(do (load "both.lxc") (def gather-fourteen (fn (x) x)) (call-fourteen 89))' > shadow.log 2>&1; then
    echo 'wide call unexpectedly accepted unverified target' >&2
    exit 1
fi
printf '(load "callee.lxs")\n' > imported.lxs
cat caller.lxs >> imported.lxs
if "$@" eval '(compile-file "imported.lxs")' > imported.log 2>&1 || test -e imported.lxc; then
    echo 'wide call unexpectedly accepted imported target' >&2
    exit 1
fi
echo 'PASS: fourteen-argument ordinary native call; unverified and imported targets rejected'
