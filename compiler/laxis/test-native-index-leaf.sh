#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed -n '22,23p' "$source_root/lib/assistant.lxs" > index.lxs
printf '%s\n' '(defn pick-index (ignored xs) (at xs -1))' >> index.lxs
test "$("$@" eval '(compile-file "index.lxs")')" = '"index.lxc"'
query='(list (ag-profiles (quote (baseline profiles edges))) (ag-edges (quote (baseline profiles edges))))'
actual=$("$@" eval "(do (load \"index.lxc\") $query)")
expected=$("$@" eval "(do (load \"index.lxs\") $query)")
test "$actual" = "$expected"
test "$actual" = '(profiles edges)'
for t in lxs lxc; do
    set +e
    "$@" eval "(do (load \"index.$t\") (pick-index 42 (list 1 2)))" >"signed-$t.out" 2>"signed-$t.err"
    printf '%s\n' "$?" >"signed-$t.rc"
    set -e
done
cmp signed-lxs.rc signed-lxc.rc
cmp signed-lxs.out signed-lxc.out
test "$(head -n1 signed-lxs.err)" = "$(head -n1 signed-lxc.err)"
echo 'PASS: original Assistant indexed readers and signed constant index parity'
