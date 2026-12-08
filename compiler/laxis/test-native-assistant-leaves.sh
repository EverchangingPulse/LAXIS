#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
awk '
/^\(defn ag-next-token / { keep=0 }
/^\(defn (ag-command|ag-with-commands|ag-tail) / { keep=1 }
/^\(defn (ag-with-command|ag-skip-space) / { keep=0 }
NR==1 { keep=1 }
{ print keep ? $0 : "" }
/^\(defn ag-skip-space / { exit }
' "$source_root/lib/assistant.lxs" > leaves.lxs
test "$("$@" eval '(compile-file "leaves.lxs")')" = '"leaves.lxc"'
cat > contract.lxs <<'LAXIS'
(let ((inheriting '("assistant" "Assistant" "inherit" "inherit" 0 0))
      (assigned '("tester" "Tester" "model-b" "read" 1200 1)))
    (let ((stored (ag-with-commands assigned '(("save" "Write data") ("save" "Do not replace first")))))
        (list (ag-effective-shell inheriting true) (ag-effective-shell assigned true)
              (ag-effective-shell nil false) (ag-model inheriting "model-a")
              (ag-model assigned "model-a") (ag-whitespace? "x\ty" 1)
              (ag-whitespace? "x\ty" 2) (ag-command stored "save")
              (ag-command stored "absent") (ag-commands assigned)
              (ag-tail "cafè" 3) (ag-tail "" 0))))
LAXIS
actual=$("$@" eval '(do (load "leaves.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "leaves.lxs") (load "contract.lxs"))')
test "$actual" = '(true false false "model-a" "model-b" true false ("save" "Write data") () () "è" "")'
test "$actual" = "$expected"
echo 'PASS: original Assistant native shell/model selection, whitespace, command lookup/edit and tail'
