#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
# Compare command text only; do not execute the generated shell strings.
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
/^\(defn alien-join / { omit=0 }
/^\(defn alien-file-write-command / { exit }
{ print omit ? "" : $0 }
' "$root/lib/alien-git.lxs" >alien-command-scripts.lxs
test "$("$@" eval '(compile-file "alien-command-scripts.lxs")')" = '"alien-command-scripts.lxc"'
cat >contract.lxs <<'LAXIS'
(def a '("feature/a" "unused" "0123456789abcdef"))
(def b '("feature/b" "unused" "abcdef0123456789"))
(def refs (list a b))
(print (alien-workspace-setup "topic" "main"))
(print (alien-lease-command "topic" "abc" "pos" "tip"))
(print (alien-branch-lease a))
(print (alien-branch-verify a))
(print (alien-transaction-command refs))
(print (alien-transaction-command nil))
(print (alien-compose-step a))
(print (alien-temp-index))
(print (alien-compose-command "topic" "main" "abc" "pos" "tip" refs))
(print (alien-compose-command "topic" "main" "" "" "" nil))
true
LAXIS
interpreter=$("$@" run alien-command-scripts.lxs contract.lxs)
native=$("$@" eval '(do (load "alien-command-scripts.lxc") (load "contract.lxs"))')
test "$native" = "$interpreter"$'\ntrue'
cat >rebind.lxs <<'LAXIS'
(def calls 0)
(set alien-shell-quote (fn (value) (set calls (+ calls 1)) value))
(assert-equal "compiled expression requires a verified native target: alien-shell-quote"
    (try (alien-workspace-setup "topic" "main") (catch error c (ex-message c))))
(assert-equal 0 calls)
LAXIS
test "$("$@" eval '(do (load "alien-command-scripts.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git command-script generation: ten byte-exact strings and checked quoting dependency passed'
