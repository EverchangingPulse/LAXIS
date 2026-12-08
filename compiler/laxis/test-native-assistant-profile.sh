#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed -n '1,20p;27p' "$source_root/lib/assistant.lxs" > profile.lxs
test "$("$@" eval '(compile-file "profile.lxs")')" = '"profile.lxc"'
query='(list (ag-profile? (quote ("demo" "Prompt" "inherit" "read" 0 1200))) (ag-profile? (quote ("demo" "Prompt" "inherit" "inherit" 0 1200 (("fix" "Do it"))))) (ag-profile? (quote ("demo" "Prompt" "inherit" "write" 0 1200))) (ag-profile? (quote ("demo" "Prompt" "inherit" "read" -1 1200))) (ag-profile? (quote ("demo" "Prompt" "" "read" 0 1200))) (ag-profile? (quote ("demo" "Prompt" "inherit" "read" 0 1200 (("fix" "Do it") ("fix" "Again"))))))'
actual=$("$@" eval "(do (load \"profile.lxc\") $query)")
expected=$("$@" eval "(do (load \"profile.lxs\") $query)")
test "$actual" = "$expected"
test "$actual" = '(true true false false false false)'
echo 'PASS: original Assistant native profile validation, 6 checks'
