#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
# Compile the unchanged full source and compare generated text without running it.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
cp "$root/lib/alien-git.lxs" alien-git.lxs
test "$("$@" eval '(compile-file "alien-git.lxs")')" = '"alien-git.lxc"'
test "$(head -c 7 alien-git.lxc)" = LAXAOT2
image_bytes=$(wc -c <alien-git.lxc)
awk '/^\(defn / { printf "(assert-equal \047native (car (function-info %s)))\n", $2 } END { print "true" }' \
    alien-git.lxs >native-symbols.lxs
symbols=$(grep -c '^(' native-symbols.lxs)
test "$symbols" -eq 82
test "$("$@" eval '(do (load "alien-git.lxc") (load "native-symbols.lxs"))')" = true
cat >contract.lxs <<'LAXIS'
(def a '("src/a.lxs" "100644" ("before" "still here")))
(def b '("src/b.lxs" "100755" nil))
(def new-a '("src/a.lxs" "100644" ("after" "still here")))
(def new-b '("src/b.lxs" "100755" ("now present")))
(print (alien-file-write-command a new-a))
(print (alien-file-write-command b new-b))
(print (alien-materialize-command "topic" "main" "old" "position" "tip"
           '(("feature/a" "unused" "0123456789abcdef")) (list a b) (list new-a new-b)))
(print (alien-travel-query "topic" true))
(print (alien-travel-query "topic" false))
(print (alien-travel-command "topic" "old" "position" "tip" "log" "next" "before" "after" true))
(print (alien-travel-command "topic" "old" "" "tip" "log" "" "before" "after" false))
(assert-equal '("src/a.lxs" "src/b.lxs" "src/c.lxs")
    (alien-plan-paths '(true ((A "src/a.lxs" 1 "" "" nil) (B "src/b.lxs" 2 "" "" nil))
                          (("src/a.lxs" 1 "a") ("src/c.lxs" 2 "c")))))
(assert-equal nil (alien-plan-paths '(true nil nil)))
(assert-equal '(true (node 3 4)) (alien-three-way '(node 1 2) '(node 3 2) '(node 1 4)))
(assert-equal '(true (("src/a.lxs" "100644" ("after" "still here"))))
    (alien-materialize '((A "src/a.lxs" 1 "before" "after" nil)) '(A) (list a)))
true
LAXIS
interpreter=$("$@" run alien-git.lxs contract.lxs)
native=$("$@" eval '(do (load "alien-git.lxc") (load "contract.lxs"))')
test "$native" = "$interpreter"$'\ntrue'
cat >rebind.lxs <<'LAXIS'
(def calls 0)
(set alien-source-text (fn (lines) (set calls (+ calls 1)) ""))
(assert-equal "compiled expression requires a verified native target: alien-source-text"
    (try (alien-file-write-command '("src/a.lxs" "100644" ("old")) '("src/a.lxs" "100644" ("new")))
         (catch error c (ex-message c))))
(assert-equal 0 calls)
LAXIS
test "$("$@" eval '(do (load "alien-git.lxc") (load "rebind.lxs"))')" = true
# An inert preceding line changes only the original positions, not the AST.
sed -i '1i ; moved source' alien-git.lxs
if "$@" eval '(load "alien-git.lxc")' >refusal.txt 2>&1; then
    echo 'Expected refusal of moved compact source' >&2
    exit 1
fi
grep -Fq 'compact AOT source position differs from trusted unit' refusal.txt
echo "Unchanged Alien Git module: $symbols native declarations, $image_bytes compact bytes, seven exact command strings, four functional outcomes and checked dependency passed"
