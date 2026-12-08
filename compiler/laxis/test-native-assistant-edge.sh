#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn ag-targets /,$d' "$source_root/lib/assistant.lxs" > edge.lxs
test "$("$@" eval '(compile-file "edge.lxs")')" = '"edge.lxc"'
query="(let ((g '(1 ((\"assistant\") (\"tester\")) ()))) (list (ag-edge? g '(\"assistant\" \"tester\")) (ag-edge? g '(\"assistant\" \"assistant\")) (ag-edge? g '(\"assistant\" \"missing\")) (ag-edge? g '(\"tester\")) (ag-edge? g \"invalid\")))"
actual=$("$@" eval "(do (load \"edge.lxc\") $query)")
expected=$("$@" eval "(do (load \"edge.lxs\") $query)")
test "$actual" = '(true false false false false)'
test "$actual" = "$expected"
echo 'PASS: original Assistant native edge acceptance, unknown and duplicate endpoints, malformed input'
