#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed -n '/^(defn ag-next-token /,/^(defn ag-find-mentions /{ /^(defn ag-find-mentions /!p; }' "$source_root/lib/assistant.lxs" > token.lxs
test "$("$@" eval '(compile-file "token.lxs")')" = '"token.lxc"'
query='(list (ag-next-token "abc def" 0) (ag-next-token "abc def" 4) (ag-next-token "a\tb\nc" 2) (ag-next-token "abc" 3) (ag-next-token "abc" 1) (ag-next-token "" 0))'
actual=$("$@" eval "(do (load \"token.lxc\") $query)")
expected=$("$@" eval "(do (load \"token.lxs\") $query)")
test "$actual" = '(3 7 3 3 3 0)'
test "$actual" = "$expected"
cat > rebind.lxs <<'LAXIS'
(def calls 0)
(set reduce (fn (f xs) (set calls (+ calls 1)) 0))
(list (try (ag-next-token "a b" 0) (catch error c (ex-message c))) calls)
LAXIS
rebound=$("$@" eval '(do (load "token.lxc") (load "rebind.lxs"))')
case "$rebound" in
  *'reduce'*' 0)') ;;
  *) printf 'Unexpected rebound reduce result: %s\n' "$rebound" >&2; exit 1 ;;
esac
echo 'PASS: original Assistant native token boundaries and checked seedless reduce'
