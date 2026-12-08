#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
awk '
/^\(defn alien-unique\? / { omit=1 }
/^\(defn alien-name\? / { omit=0 }
/^\(defn alien-gitdep / { omit=1 }
/^\(defn alien-line\? / { omit=0 }
/^\(defn alien-anchor\? / { omit=1 }
/^\(defn alien-file-entry\? / { omit=0 }
/^\(defn alien-apply-lines / { exit }
{ print omit ? "" : $0 }
' "$root/lib/alien-git.lxs" >alien-files.lxs
test "$("$@" eval '(compile-file "alien-files.lxs")')" = '"alien-files.lxc"'
cat >contract.lxs <<'LAXIS'
(def content '("one" "two" "three"))
(def files (list (list "src/a.lxs" "100644" content) '("src/b.lxs" "100755" nil)))
(assert-equal true (alien-file-entry? (car files)))
(assert-equal true (alien-file-entry? (at files 1)))
(assert-equal false (alien-file-entry? '("src/a.lxs" "100600" ("line"))))
(assert-equal false (alien-file-entry? '("/invalid" "100644" ("line"))))
(assert-equal false (alien-file-entry? '("src/a.lxs" "100644" ("two\nlines"))))
(assert-equal false (alien-file-entry? '("src/a.lxs" "100644" (42))))
(assert-equal false (alien-file-entry? '("src/a.lxs" "100644")))
(assert-equal true (alien-line-matches? '("src/a.lxs" 2 "two") files))
(assert-equal false (alien-line-matches? '("src/a.lxs" 2 "Two") files))
(assert-equal false (alien-line-matches? '("src/a.lxs" 4 "four") files))
(assert-equal false (alien-line-matches? '("missing.lxs" 1 "one") files))
(assert-equal '("new" "two" "three") (alien-replace-line content 1 "new"))
(assert-equal '("one" "new" "three") (alien-replace-line content 2 "new"))
(assert-equal '("one" "two" "new") (alien-replace-line content 3 "new"))
(assert-equal '("one" "two" "three") content)
(try (alien-line-matches? '("src/a.lxs" 0 "one") files)
     (catch error c (print (list (condition-type c) (ex-message c)))))
true
LAXIS
interpreter=$("$@" run alien-files.lxs contract.lxs)
native=$("$@" eval '(do (load "alien-files.lxc") (load "contract.lxs"))')
test "$native" = "$interpreter"$'\ntrue'
cat >rebind.lxs <<'LAXIS'
(def calls 0)
(set alien-line? (fn (text) (set calls (+ calls 1)) true))
(assert-equal false (alien-file-entry? '("src/a.lxs" "100600" ("line"))))
(assert-equal "compiled predicate call requires verified native unary leaf"
    (try (alien-file-entry? '("src/a.lxs" "100644" ("line"))) (catch error c (ex-message c))))
(assert-equal 0 calls)
LAXIS
test "$("$@" eval '(do (load "alien-files.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git file entries, line matching and replacement: 15 outcomes, exact invalid index and checked callback passed'
