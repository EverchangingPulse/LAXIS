#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
head -n 3 "$source_root/lib/assistant.lxs" > kernel.lxs
test "$("$@" eval '(compile-file "kernel.lxs")')" = '"kernel.lxc"'
query='(list (ag-take 2 (list 1 2 3)) (ag-take 0 (list 1 2 3)) (ag-take 4 (list 1 2)) (ag-member? 2 (list 1 2 3)) (ag-member? 5 (list 1 2 3)) (ag-all? number? (list 1 2)) (ag-all? number? (list 1 "two")))'
actual=$("$@" eval "(do (load \"kernel.lxc\") $query)")
expected=$("$@" eval "(do (load \"kernel.lxs\") $query)")
test "$actual" = "$expected"
test "$actual" = '((1 2) () (1 2) true false true false)'
echo 'PASS: original Assistant list kernel, 7 checks'
