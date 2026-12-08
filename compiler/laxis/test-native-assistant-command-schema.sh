#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
head -n 13 "$source_root/lib/assistant.lxs" > command-schema.lxs
test "$("$@" eval '(compile-file "command-schema.lxs")')" = '"command-schema.lxc"'
query='(list (ag-command? (list "fix" "Do it")) (ag-command? (list "remove" "Do it")) (ag-command? (list "fix" "")) (ag-command? (list "fix")) (ag-command? 4) (ag-commands (quote (assistant guide model scope 0 0 (("fix" "Do it"))))) (ag-commands (quote (assistant guide model scope 0 0))))'
actual=$("$@" eval "(do (load \"command-schema.lxc\") $query)")
expected=$("$@" eval "(do (load \"command-schema.lxs\") $query)")
test "$actual" = "$expected"
test "$actual" = '(true false false false false (("fix" "Do it")) ())'
echo 'PASS: original Assistant command schema, 7 checks'
