#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn ag-reachable? /,$d' "$source_root/lib/assistant.lxs" > targets.lxs
test "$("$@" eval '(compile-file "targets.lxs")')" = '"targets.lxc"'
query="(let ((g '(1 () ((\"a\" \"b\") (\"b\" \"d\") (\"a\" \"c\") (\"a\" \"b\"))))) (list (ag-targets g \"a\") (ag-targets g \"b\") (ag-targets g \"x\") (ag-targets '(1 () ()) \"a\")))"
actual=$("$@" eval "(do (load \"targets.lxc\") $query)")
expected=$("$@" eval "(do (load \"targets.lxs\") $query)")
test "$actual" = '(("b" "c" "b") ("d") () ())'
test "$actual" = "$expected"
echo 'PASS: original Assistant native target projection preserves order, duplicates and empty results'
