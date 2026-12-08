#!/usr/bin/env bash
# Pass Studio source and compiler CLI (optionally with an ARM64 emulator).
set -euo pipefail
(( $# > 1 )) || { echo 'Expected Studio source and compiler CLI' >&2; exit 2; }
source=$(realpath "$1")
shift
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
python3 - "$source" <<'PY' > renderer.lxs
from pathlib import Path
import sys
source=Path(sys.argv[1]).read_text()
names=['member?','ld-visual-sections','ld-container?','ld-children','ld-effective-size',
       'ld-title','ld-collect-rows','ld-collect-row-children','ld-rows','ld-document-rows','ld-canvas']
for name in names:
    start=source.index('(defn '+name+' ')
    end=source.index('\n(def',start+1)
    print(source[start:end])
PY
test "$("$@" eval '(compile-file "renderer.lxs")')" = '"renderer.lxc"'
test "$("$@" eval '(do (load "renderer.lxc") (list (car (function-info ld-collect-row-children)) (car (function-info ld-canvas))))')" = '(native native)'
expr="(let ((tree '(col 1 (when shown (row 2 (label 3 \"heading\" \"Title\"))) (button 4 \"panel\" \"Push\" \"run\" \"\")))
          (doc '(layout (styles (x 1)) (root (col 1 (label 3 \"heading\" \"Title\"))) (chat (row 2)))))
 (list (ld-rows tree '(root) 0 false) (ld-document-rows doc)
       (ld-canvas tree '(root) false)
       (ld-document-rows '(layout (styles)))))"
native=$("$@" eval "(do (load \"renderer.lxc\") $expr)")
stock=$("$@" eval "(do (load \"renderer.lxs\") $expr)")
test "$native" = "$stock"
[[ "$native" == *'when shown [2]'* && "$native" == *'button Push [4]'* && "$native" == *'chat / row'* ]]
echo 'PASS native layout rows and canvas: order, paths, conditionals, empty document and nested model'
