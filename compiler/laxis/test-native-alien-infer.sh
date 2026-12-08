#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
awk '
/^\(defn alien-id\? / { omit=1 }
/^\(defn alien-distinct / { omit=0 }
/^\(defn alien-name\? / { omit=1 }
/^\(defn alien-line-after / { omit=0 }
/^\(defn alien-line-edges / { omit=1 }
/^\(defn alien-provider / { omit=0 }
/^\(defn alien-file-entry\? / { exit }
{ print omit ? "" : $0 }
' "$root/lib/alien-git.lxs" >alien-infer.lxs
test "$("$@" eval '(compile-file "alien-infer.lxs")')" = '"alien-infer.lxc"'
cat >contract.lxs <<'LAXIS'
(def a '(A "src/a.lxs" 4 "old" "provider" nil))
(def b '(B "src/b.lxs" 8 "old" "consumer" (("manual" 1 "anchor"))))
(def c '(C "src/c.lxs" 9 "" "shadow" nil))
(def d '(D "src/d.lxs" 7 "" "quoted" nil))
(def e '(E "src/e.lxs" 7 "" "unknown" nil))
(def edits (list a b c d e))
(def forms '((A (defn seed (x) x))
             (B (defn consume () (seed 2)))
             (C (defn consuming (seed) (seed 2)))
             (D (def quoted (quote (seed 2))))))
(def inferred-b '(B "src/b.lxs" 8 "old" "consumer"
                  (("manual" 1 "anchor") ("src/a.lxs" 4 "provider"))))
(assert-equal a (alien-infer-edit a edits forms))
(assert-equal inferred-b (alien-infer-edit b edits forms))
(assert-equal inferred-b (alien-infer-edit inferred-b edits forms))
(assert-equal c (alien-infer-edit c edits forms))
(assert-equal d (alien-infer-edit d edits forms))
(assert-equal e (alien-infer-edit e edits forms))
(assert-equal (list a inferred-b c d e) (alien-infer-lines edits forms))
(assert-equal nil (alien-infer-lines nil forms))
(assert-equal '(("manual" 1 "anchor")) (at b 5))
true
LAXIS
"$@" run alien-infer.lxs contract.lxs
test "$("$@" eval '(do (load "alien-infer.lxc") (load "contract.lxs"))')" = true
cat >rebind.lxs <<'LAXIS'
(def calls 0)
(set alien-provider (fn (form) (set calls (+ calls 1)) nil))
(assert-equal '(B "b" 1 "" "" nil) (alien-infer-edit '(B "b" 1 "" "" nil) nil nil))
(assert-equal "compiled expression requires a verified native target: alien-provider"
    (try (alien-infer-edit '(B "b" 1 "" "" nil)
             '((A "a" 1 "" "" nil) (B "b" 1 "" "" nil))
             '((A (def seed 1)) (B (def y seed))))
         (catch error c (ex-message c))))
(assert-equal 0 calls)
LAXIS
test "$("$@" eval '(do (load "alien-infer.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git inference: nine dependency, order, and immutable input cases plus checked callback passed'
