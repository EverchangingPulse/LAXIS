#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn ag-effective-shell /,$d' "$source_root/lib/assistant.lxs" > edit.lxs
test "$("$@" eval '(compile-file "edit.lxs")')" = '"edit.lxc"'
cat > contract.lxs <<'LAXIS'
(let ((a '("assistant" "Assistant" "inherit" "inherit" 0 0))
      (b '("tester" "Tester" "inherit" "read" 1200 1))
      (c '("coder" "Coder" "inherit" "read" 10 2)))
    (let ((g (list 1 (list a b) '(("assistant" "tester") ("tester" "assistant")))))
        (list
            (ag-profiles (ag-with-profile g c))
            (ag-profiles (ag-with-profile g '("tester" "Changed" "inherit" "read" 1 1)))
            (ag-edges (ag-with-edge g "tester" "coder"))
            (ag-edges (ag-without-edge g "assistant" "tester"))
            (ag-profiles (ag-without-profile g "tester"))
            (ag-edges (ag-without-profile g "tester"))
            (eq? g (ag-without-profile g "assistant"))
            (ag-edges g))))
LAXIS
actual=$("$@" eval '(do (load "edit.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "edit.lxs") (load "contract.lxs"))')
test "$actual" = "$expected"
echo 'PASS: original Assistant native graph editors preserve insertion order, replacement, removal, and original values'
