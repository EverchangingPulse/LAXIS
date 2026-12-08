#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
# This test compares the generated text; it does not run shell commands.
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
/^\(defn alien-workspace-setup / { exit }
{ print omit ? "" : $0 }
' "$root/lib/alien-git.lxs" >alien-shell-text.lxs
test "$("$@" eval '(compile-file "alien-shell-text.lxs")')" = '"alien-shell-text.lxc"'
cat >contract.lxs <<'LAXIS'
(assert-equal "" (alien-join nil "/"))
(assert-equal "alone" (alien-join '("alone") "/"))
(assert-equal "a/b/c" (alien-join '("a" "b" "c") "/"))
(assert-equal "a|42|c" (alien-join '("a" 42 "c") "|"))
(assert-equal "" (alien-source-text nil))
(assert-equal "first\nsecond\n" (alien-source-text '("first" "second")))
(assert-equal true (alien-text-suffix? "un café" "é"))
(assert-equal true (alien-text-suffix? "text" ""))
(assert-equal false (alien-text-suffix? "text" "extra text"))
(assert-equal false (alien-text-suffix? "file.LXS" ".lxs"))
(assert-equal true (alien-workspace-name? "topic_3"))
(assert-equal false (alien-workspace-name? "group/topic"))
(assert-equal false (alien-workspace-name? ".hidden"))
(assert-equal false (alien-workspace-name? "topic."))
(assert-equal "''" (alien-shell-quote ""))
(assert-equal "'-value'" (alien-shell-quote "-value"))
(assert-equal "'it'\\''s café'" (alien-shell-quote "it's café"))
(assert-equal "'line one\nline two'" (alien-shell-quote "line one\nline two"))
(assert-equal "refs/alien/workspaces/topic" (alien-workspace-prefix "topic"))
true
LAXIS
"$@" run alien-shell-text.lxs contract.lxs
test "$("$@" eval '(do (load "alien-shell-text.lxc") (load "contract.lxs"))')" = true
cat >rebind.lxs <<'LAXIS'
(def calls 0)
(set reduce (fn (callback values) (set calls (+ calls 1)) nil))
(assert-equal "" (alien-join nil "/"))
(assert-equal "compiled operation requires its original reduce binding"
    (try (alien-join '("a" "b") "/") (catch error c (ex-message c))))
(assert-equal 0 calls)
LAXIS
test "$("$@" eval '(do (load "alien-shell-text.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git command text: 19 joins, suffixes, names, quoting and prefix outcomes plus guarded fold passed'
