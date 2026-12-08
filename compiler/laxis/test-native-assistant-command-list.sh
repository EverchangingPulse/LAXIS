#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed -n '1,15p;27p' "$source_root/lib/assistant.lxs" > command-list.lxs
test "$("$@" eval '(compile-file "command-list.lxs")')" = '"command-list.lxc"'
query='(list (ag-commands? (list (list "fix" "Do it"))) (ag-commands? (list (list "fix" "Do it") (list "fix" "Again"))) (ag-commands? (list (list "remove" "Do it"))) (ag-commands? nil) (ag-unique? (list "one" "two")) (ag-unique? (list "one" "one")))'
actual=$("$@" eval "(do (load \"command-list.lxc\") $query)")
expected=$("$@" eval "(do (load \"command-list.lxs\") $query)")
test "$actual" = "$expected"
test "$actual" = '(true false false true true false)'
echo 'PASS: original Assistant command list validator and its later native uniqueness helper'
