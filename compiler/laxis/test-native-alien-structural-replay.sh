#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
# Preserve exact definitions, source locations and order. The late declaration
# merge group is a real dependency even when most examples merge ordinary data.
awk '
/^\(defn alien-distinct / { omit=1 }
/^\(defn alien-parameter-list\? / { omit=0 }
/^\(defn alien-join / { exit }
{ print omit ? "" : $0 }
' "$root/lib/alien-git.lxs" >alien-replay.lxs
test "$("$@" eval '(compile-file "alien-replay.lxs")')" = '"alien-replay.lxc"'
cat >contract.lxs <<'LAXIS'
(def records '((E1 alpha nil nil (absent) (present 1))
               (E2 alpha (E1) nil (present 1) (present 2))))
(assert-equal '(true ((unrelated (present 7))))
    (alien-structural-replay nil records '((unrelated (present 7)))))
(assert-equal '(true ((unrelated (present 7)) (alpha (present 2))))
    (alien-structural-replay '(E1 E2) records '((unrelated (present 7)))))
(assert-equal '(true ((alpha (present 2))))
    (alien-structural-replay '(E2) records '((alpha (present 2)))))
(def changed '((E3 beta nil nil (present (node 1 2)) (present (node 3 2)))))
(assert-equal '(true ((beta (present (node 3 4)))))
    (alien-structural-replay '(E3) changed '((beta (present (node 1 4))))))
(assert-equal '(false merge-conflict beta E3 (false structural-conflict (1 1) 1 4 3))
    (alien-structural-replay '(E3) changed '((beta (present (node 4 2))))))
(assert-equal '(true (E1 E2) ((alpha (present 2)))) (alien-structural-plan records '(E2) nil))
(assert-equal '(true nil ((unrelated (present 7))))
    (alien-structural-plan records nil '((unrelated (present 7)))))
(assert-equal '(false invalid-baseline) (alien-structural-plan records '(E2) '((malformed))))
(assert-equal '(false invalid-edit-records) (alien-structural-plan '((malformed)) '(E2) nil))
(assert-equal '(false missing-edit E9) (alien-structural-plan records '(E9) nil))
(assert-equal '(true (E3) ((beta (present (node 3 4)))))
    (alien-structural-plan changed '(E3) '((beta (present (node 1 4))))))
(assert-equal '(false merge-conflict beta E3 (false structural-conflict (1 1) 1 4 3))
    (alien-structural-plan changed '(E3) '((beta (present (node 4 2))))))
(assert-equal (list true records) (alien-validate-history (list 'history records)))
(assert-equal '(true nil) (alien-validate-history '(history nil)))
(assert-equal '(false expected-history) (alien-validate-history '(other nil)))
(assert-equal '(false expected-history) (alien-validate-history '(history nil extra)))
(assert-equal '(false invalid-edit-records) (alien-validate-history '(history ((malformed)))))
(assert-equal '(false missing-edit E9)
    (alien-validate-history '(history ((E1 alpha (E9) nil (absent) (present 1))))))
(assert-equal '(false dependency-cycle E1)
    (alien-validate-history '(history ((E1 alpha (E2) nil (absent) (present 1))
                                       (E2 alpha (E1) nil (present 1) (present 2))))))
(assert-equal '(true (E1 E2) ((alpha (present 2))))
    (alien-plan-form (list 'plan records '(E2) nil)))
(assert-equal '(true (E3) ((beta (present (node 3 4)))))
    (alien-plan-form (list 'structural-plan changed '(E3) '((beta (present (node 1 4)))))))
(assert-equal '(false precondition-conflict beta E3 (present (node 1 2)) (present (node 1 4)))
    (alien-plan-form (list 'plan changed '(E3) '((beta (present (node 1 4)))))))
(assert-equal '(false expected-plan) (alien-plan-form '(other nil nil nil)))
(assert-equal '(false expected-plan) (alien-plan-form '(plan nil nil)))
(assert-equal '(false expected-plan) (alien-plan-form 42))
(try (alien-structural-replay '(unknown) records nil)
     (catch error c (print (list (condition-type c) (ex-message c)))))
true
LAXIS
interpreter=$("$@" run alien-replay.lxs contract.lxs)
native=$("$@" eval '(do (load "alien-replay.lxc") (load "contract.lxs"))')
test "$native" = "$interpreter"$'\ntrue' || { printf 'Interpreter:\n%s\nNative:\n%s\n' "$interpreter" "$native"; exit 1; }
cat >rebind.lxs <<'LAXIS'
(def calls 0)
(set alien-find (fn (id records) (set calls (+ calls 1)) nil))
(assert-equal '(true nil) (alien-structural-replay nil nil nil))
(assert-equal "compiled expression requires a verified native target: alien-find"
    (try (alien-structural-replay '(id) nil nil) (catch error c (ex-message c))))
(assert-equal 0 calls)
(set alien-plan (fn (records selected baseline) (set calls (+ calls 1)) nil))
(assert-equal '(false expected-plan) (alien-plan-form '(other nil nil nil)))
(assert-equal '(true nil nil) (alien-plan-form '(structural-plan nil nil nil)))
(assert-equal "compiled expression requires a verified native target: alien-plan"
    (try (alien-plan-form '(plan nil nil nil)) (catch error c (ex-message c))))
(assert-equal 0 calls)
LAXIS
test "$("$@" eval '(do (load "alien-replay.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git structural replay, planning and history: 25 outcomes, missing-record error, and checked lookup passed'
