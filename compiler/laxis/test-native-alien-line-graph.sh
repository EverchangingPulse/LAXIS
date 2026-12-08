#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
awk '
/^\(defn alien-references / { omit=1 }
/^\(defn alien-distinct / { omit=0 }
/^\(defn alien-provider / { exit }
{ print omit ? "" : $0 }
' "$root/lib/alien-git.lxs" >alien-line-graph.lxs
test "$("$@" eval '(compile-file "alien-line-graph.lxs")')" = '"alien-line-graph.lxc"'
cat >contract.lxs <<'LAXIS'
(def a '(A "src/a.lxs" 2 "old" "new" nil))
(def b '(B "src/b.lxs" 1 "" "next" (("src/a.lxs" 2 "new"))))
(def c '(C "src/a.lxs" 4 "" "other"
          (("src/a.lxs" 2 "new") ("src/b.lxs" 1 "next") ("src/a.lxs" 2 "new"))))
(def d '(D "src/a.lxs" 2 "old" "different" nil))
(def edits (list a b c))
(assert-equal nil (alien-line-edges a edits))
(assert-equal '(A) (alien-line-edges b edits))
(assert-equal '(A B) (alien-line-edges c edits))
(assert-equal '((A nil) (B (A)) (C (A B))) (alien-line-graph edits))
(assert-equal (list true edits '(("src/a.lxs" 2 "new") ("src/b.lxs" 1 "next")))
    (alien-line-plan edits '(C)))
(assert-equal '(true nil nil) (alien-line-plan edits nil))
(assert-equal '(false invalid-line-edits) (alien-line-plan '((malformed)) '(A)))
(assert-equal '(false invalid-selection) (alien-line-plan edits '(A A)))
(assert-equal '(false overlapping-line-edits) (alien-line-plan (list a d) '(A D)))
true
LAXIS
"$@" run alien-line-graph.lxs contract.lxs
test "$("$@" eval '(do (load "alien-line-graph.lxc") (load "contract.lxs"))')" = true
cat >rebind.lxs <<'LAXIS'
(def calls 0)
(set alien-line-after (fn (edit) (set calls (+ calls 1)) nil))
(assert-equal nil (alien-line-edges '(A "a" 1 "" "" nil) nil))
(assert-equal "compiled expression requires a verified native target: alien-line-after"
    (try (alien-line-edges '(A "a" 1 "" "" (("b" 1 "new"))) '((B "b" 1 "" "new" nil)))
         (catch error c (ex-message c))))
(assert-equal 0 calls)
LAXIS
test "$("$@" eval '(do (load "alien-line-graph.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git line graph: nine order, deduplication and conflict cases plus checked nested capture passed'
