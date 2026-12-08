#!/usr/bin/env bash
# Pass the Studio source and the compiler CLI, optionally prefixed by QEMU.
set -euo pipefail
(( $# > 1 )) || { echo 'Expected Studio source and compiler CLI' >&2; exit 2; }
source=$(realpath "$1")
shift
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
awk '$1 == "(defn" && ($2 == "member?" || $2 == "ld-visual-sections" ||
                       $2 == "ld-container?" || $2 == "ld-children") { print }' "$source" > queries.lxs
test "$(wc -l < queries.lxs)" -eq 4
test "$("$@" eval '(compile-file "queries.lxs")')" = '"queries.lxc"'
test "$("$@" eval '(do (load "queries.lxc") (list (car (function-info ld-visual-sections)) (car (function-info ld-container?)) (car (function-info ld-children))))')" = '(native native native)'
expr="(list
 (ld-visual-sections '(layout (styles (x 1)) (root (col 1)) (chat (row 2)) (styles (x 2))))
 (ld-visual-sections '(layout (styles)))
 (ld-container? '(col 1 (label 1)))
 (ld-container? '(label 1))
 (ld-children '(row 1 (label 2) (button 3)))
 (ld-children '(when enabled (row 1 (label 2))))
 (ld-children '(label 1)))"
native=$("$@" eval "(do (load \"queries.lxc\") $expr)")
stock=$("$@" eval "(do (load \"queries.lxs\") $expr)")
test "$native" = "$stock"
test "$native" = '(((root (col 1)) (chat (row 2))) () true false ((label 2) (button 3)) ((row 1 (label 2))) ())'
echo 'PASS native layout tree queries: styles excluded, containers and children match'
