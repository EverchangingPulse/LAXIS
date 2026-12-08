#!/usr/bin/env bash
# Verify native ordinary declarations and rejection of wrong-arity peers.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
D=$(mktemp -d)
trap 'rm -rf "$D"' EXIT
cd "$D"
cat > ordinary.lxs <<'EOF'
(def preferred-threshold 1)
(defn fallback-filter (xs) (filter (fn (x) (< preferred-threshold x)) xs))
(defn fallback-at (xs i) (at xs i))
(defn fallback-lines (s) (text-line-count (text-line-index s)))
EOF
"$@" eval '(compile-file "ordinary.lxs")'
answer=$("$@" eval '(do (load "ordinary.lxc") (list (car (function-info fallback-filter)) (fallback-filter (quote (1 2 3))) (car (function-info fallback-at)) (fallback-at (quote (5 6 7)) 1) (car (function-info fallback-lines)) (fallback-lines "a\nb")))')
echo "$answer"
test "$answer" = '(native (2 3) native 6 native 2)'
cat > wrong.lxs <<'EOF'
(defn wrong-caller (n) (let ((x n)) (set x (+ x 2)) (wrong-peer x)))
(defn wrong-peer (x y) (+ x y))
EOF
if "$@" eval '(compile-file "wrong.lxs")' || test -e wrong.lxc; then exit 1; fi
echo 'PASS: filter, source data, at, and line count native; wrong-arity peers fail closed'
