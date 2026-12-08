#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
head -n 9 "$source_root/lib/assistant.lxs" > identifiers.lxs
test "$("$@" eval '(compile-file "identifiers.lxs")')" = '"identifiers.lxc"'
query='(list (ag-id? "alpha_01") (ag-id? "invalid name") (ag-id? "") (ag-id? 4) (ag-command-name? "remove") (ag-command-name? "build-1") (ag-coordinate? 12) (ag-coordinate? 1201) (ag-coordinate? -1))'
actual=$("$@" eval "(do (load \"identifiers.lxc\") $query)")
expected=$("$@" eval "(do (load \"identifiers.lxs\") $query)")
test "$actual" = "$expected"
test "$actual" = '(true false false false false true true false false)'
echo 'PASS: original Assistant identifier helpers, 9 checks'
