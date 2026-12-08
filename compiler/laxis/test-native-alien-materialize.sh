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
/^\(defn alien-provider / { omit=1 }
/^\(defn alien-file-entry\? / { omit=0 }
/^\(defn alien-parameter-list\? / { exit }
{ print omit ? "" : $0 }
' "$root/lib/alien-git.lxs" >alien-materialize.lxs
test "$("$@" eval '(compile-file "alien-materialize.lxs")')" = '"alien-materialize.lxc"'
cat >contract.lxs <<'LAXIS'
(def a '(A "src/a.lxs" 1 "old" "new" nil))
(def b '(B "src/b.lxs" 1 "init" "done" (("src/a.lxs" 1 "new"))))
(def c '(C "src/a.lxs" 1 "new" "final" nil))
(def d '(D "src/b.lxs" 1 "init" "done" (("missing.lxs" 1 "not present"))))
(def files '(("src/a.lxs" "100644" ("old" "keep"))
             ("src/b.lxs" "100755" ("init"))))
(assert-equal (list true files) (alien-apply-lines nil files))
(assert-equal '(true (("src/a.lxs" "100644" ("final" "keep"))
                      ("src/b.lxs" "100755" ("init"))))
    (alien-apply-lines (list a c) files))
(assert-equal '(false stale-line-anchor C) (alien-apply-lines (list c a) files))
(assert-equal '(true (("src/a.lxs" "100644" ("new" "keep"))
                      ("src/b.lxs" "100755" ("done"))))
    (alien-materialize (list a b) '(B) files))
(assert-equal '(false stale-line-anchor C) (alien-materialize (list c) '(C) files))
(assert-equal '(false invalid-source-files) (alien-materialize (list a) '(A) '(("not enough"))))
(assert-equal '(false invalid-selection) (alien-materialize (list a) '(A A) files))
(assert-equal '(false unsatisfied-line-dependencies (("missing.lxs" 1 "not present")))
    (alien-materialize (list d) '(D) files))
(assert-equal '("src/a.lxs" "100644" ("old" "keep")) (car files))
true
LAXIS
"$@" run alien-materialize.lxs contract.lxs
test "$("$@" eval '(do (load "alien-materialize.lxc") (load "contract.lxs"))')" = true
cat >rebind.lxs <<'LAXIS'
(def calls 0)
(set alien-line-matches? (fn (anchor files) (set calls (+ calls 1)) true))
(assert-equal '(true nil) (alien-apply-lines nil nil))
(assert-equal "compiled expression requires a verified native target: alien-line-matches?"
    (try (alien-apply-lines '((A "a" 1 "" "" nil)) nil) (catch error c (ex-message c))))
(assert-equal 0 calls)
LAXIS
test "$("$@" eval '(do (load "alien-materialize.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git materialization: nine exact results and checked anchor call passed'
