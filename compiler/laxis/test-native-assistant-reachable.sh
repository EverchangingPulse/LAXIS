#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn ag-valid? /,$d' "$source_root/lib/assistant.lxs" > reachable.lxs
test "$("$@" eval '(compile-file "reachable.lxs")')" = '"reachable.lxc"'
query="(let ((g '(1 () ((\"a\" \"b\") (\"b\" \"c\") (\"b\" \"d\") (\"c\" \"a\"))))) (list (ag-reachable? g \"a\" \"d\" nil) (ag-reachable? g \"d\" \"a\" nil) (ag-reachable? g \"a\" \"a\" nil) (ag-reachable? g \"a\" \"z\" nil) (ag-reachable? g \"a\" \"d\" '(\"a\"))))"
actual=$("$@" eval "(do (load \"reachable.lxc\") $query)")
expected=$("$@" eval "(do (load \"reachable.lxs\") $query)")
test "$actual" = '(true false true false false)'
test "$actual" = "$expected"
echo 'PASS: original Assistant native graph reachability preserves cyclic, unreachable and previsited behavior'
