#!/usr/bin/env bash
# Pass the Studio source, sequence.lxs, and compiler CLI (optionally with QEMU).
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
printf '%s\n' '(load "src/lib/sequence.lxs")' > walk.lxs
python3 - "$source" <<'PY' >> walk.lxs
from pathlib import Path
import sys
source=Path(sys.argv[1]).read_text()
names=['member?','ld-container?','ld-children','ld-effective-size','ld-node-at','ld-prefix?',
       'ld-title','ld-find','ld-parent','ld-conditional-child?']
for name in names:
    start=source.index('(defn '+name+' ')
    end=source.index('\n(def',start+1)
    print(source[start:end])
PY
test "$("$@" eval '(compile-file "walk.lxs")')" = '"walk.lxc"'
test "$("$@" eval '(do (load "walk.lxc") (list (car (function-info ld-effective-size)) (car (function-info ld-node-at)) (car (function-info ld-prefix?))))')" = '(native native native)'
expr="(let ((doc '(layout (root (col 1 (when shown (row 2 (label 3))) (button 4)))
                           (chat (row 8)))))
 (list (ld-effective-size '(when shown (when other (row 42))))
       (ld-prefix? '(root 2) '(root 2 3))
       (ld-prefix? '(root 3) '(root 2 3))
       (ld-node-at '(col 1 (row 2 (button 3))) '(2 2))
       (ld-node-at '(col 1) '(5))
       (ld-find doc '(root 2 2 2))
       (ld-parent doc '(root 2 2))
       (ld-conditional-child? doc '(root 2 2))
       (ld-title '(when shown (row 42)) '(root 2))))"
native=$("$@" eval "(do (load \"walk.lxc\") $expr)")
stock=$("$@" eval "(do (load \"walk.lxs\") $expr)")
test "$native" = "$stock"
test "$native" = '(42 true false (button 3) () (label 3) (when shown (row 2 (label 3))) true "when shown [42]")'
echo 'PASS native layout tree walk: prefix, conditional children, paths, and sizes'
