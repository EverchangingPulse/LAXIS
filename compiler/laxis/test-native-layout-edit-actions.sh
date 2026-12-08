#!/usr/bin/env bash
# Pass Studio source, sequence.lxs, and compiler CLI (optionally with QEMU).
set -euo pipefail
(( $# > 2 )) || { echo 'Expected Studio source, sequence.lxs and compiler CLI' >&2; exit 2; }
source=$(realpath "$1")
sequence=$(realpath "$2")
shift 2
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
mkdir -p src/lib
cp "$sequence" src/lib/sequence.lxs
cat > edits.lxs <<'LAXIS'
(load "src/lib/sequence.lxs")
(def layout-keys '(root files search settings build debug tests console other))
(def adaptive-keys '(compact wide expanded))
(def layout-fragment-keys '(toolbar navigation rail editor-workspace tool-launcher tool-launcher-wide))
(def saved-draft nil)
(def layout-message "")
; The actual original store has a separate byte-and-validation fixture.
(defn ld-store (doc)
  (let ((next doc))
    (set saved-draft next)
    true))
LAXIS
python3 - "$source" <<'PY' >> edits.lxs
from pathlib import Path
import sys
source=Path(sys.argv[1]).read_text()
names=['member?','layout-size?','ld-container?','ld-children','ld-path?','ld-prefix?',
       'ld-node-at','ld-find','ld-parent','ld-conditional-child?']
for name in names:
    start=source.index('(defn '+name+' ')
    end=source.index('\n(def',start+1)
    print(source[start:end])
print(';'+' '*65536)
print(source[source.index('(defclass LayoutEdit'):source.index('(defn ld-indent ')])
print(source[source.index('(defn ld-execute '):source.index('(defn ld-edit ')])
PY
test "$("$@" eval '(compile-file "edits.lxs")')" = '"edits.lxc"'
test "$("$@" eval '(do (load "edits.lxc") (list (car (function-info ld-move)) (car (function-info ld-resize))))')" = '(native native)'
expr="(let ((doc '(layout (root (col 1 (label 2) (button 3))))))
 (list (ld-move doc '(root 3) '(root 2) 'before) saved-draft
       (ld-resize doc '(root 2) 12) saved-draft
       (ld-resize doc '(root 2) 0) layout-message saved-draft))"
native=$("$@" eval "(do (load \"edits.lxc\") $expr)")
stock=$("$@" eval "(do (load \"edits.lxs\") $expr)")
test "$native" = "$stock"
[[ "$native" == *'(button 3) (label 2)'* && "$native" == *'(label 12) (button 3)'* && "$native" == *'Resize rejected: invalid path or size'* ]]
echo 'PASS native layout edit actions: move, resize, error and unchanged draft after rejection'
