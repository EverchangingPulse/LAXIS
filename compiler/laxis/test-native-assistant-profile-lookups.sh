#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
head -n 27 "$source_root/lib/assistant.lxs" > lookups.lxs
test "$("$@" eval '(compile-file "lookups.lxs")')" = '"lookups.lxc"'
query='(let ((graph (ag-default))) (list (ag-ids graph) (car (ag-profile graph "assistant")) (ag-profile graph "missing")))'
actual=$("$@" eval "(do (load \"lookups.lxc\") $query)")
expected=$("$@" eval "(do (load \"lookups.lxs\") $query)")
test "$actual" = "$expected"
test "$actual" = '(("assistant") "assistant" ())'
echo 'PASS: original Assistant native ID projection and profile lookup'
