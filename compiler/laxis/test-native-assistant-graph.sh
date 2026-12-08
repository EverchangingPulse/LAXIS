#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn ag-with-profile /,$d' "$source_root/lib/assistant.lxs" > graph.lxs
test "$("$@" eval '(compile-file "graph.lxs")')" = '"graph.lxc"'
query='(let ((a (list "assistant" "Assistant" "inherit" "inherit" 0 0)) (b (list "tester" "Tester" "inherit" "read" 1200 1))) (let ((p (list a b))) (list (ag-valid? (ag-default)) (ag-valid? (list 1 p (list (list "assistant" "tester")))) (ag-valid? (list 1 p (list (list "assistant" "tester") (list "tester" "assistant")))) (ag-valid? (list 1 p (list (list "assistant" "tester") (list "assistant" "tester")))) (ag-valid? (list 1 (list b) nil)) (ag-valid? (list 2 p nil)))))'
actual=$("$@" eval "(do (load \"graph.lxc\") $query)")
expected=$("$@" eval "(do (load \"graph.lxs\") $query)")
test "$actual" = '(true true false false false false)'
test "$actual" = "$expected"
echo 'PASS: original Assistant native graph validation rejects cycles, duplicate edges, missing roots and wrong version'
