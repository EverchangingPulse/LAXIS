#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
# Preserve the original definitions, line positions and relative order.
awk '
/^\(defn alien-value\? / { omit=1 }
/^\(defn alien-distinct / { omit=0 }
/^\(defn alien-order-visit / { omit=1 }
/^\(defn alien-line\? / { omit=0 }
/^\(defn alien-line-key / { exit }
{ print omit ? "" : $0 }
' "$root/lib/alien-git.lxs" >alien-distinct.lxs
test "$("$@" eval '(compile-file "alien-distinct.lxs")')" = '"alien-distinct.lxc"'
cat >contract.lxs <<'LAXIS'
(assert-equal nil (alien-distinct nil))
(assert-equal '(one) (alien-distinct '(one)))
(assert-equal '(three one two) (alien-distinct '(three one three two one three)))
(assert-equal '((a b) (b a) (a c)) (alien-distinct '((a b) (b a) (a b) (a c) (a c))))
(assert-equal '(nil false true) (alien-distinct (list nil false true false nil)))
(assert-equal '((a . b) (a . c)) (alien-distinct '((a . b) (a . b) (a . c))))
(assert-equal true (alien-name? "topic/Issue-485.fix_v2"))
(assert-equal true (alien-name? "-/."))
(assert-equal false (alien-name? ""))
(assert-equal false (alien-name? 'topic))
(assert-equal false (alien-name? "two words"))
(assert-equal false (alien-name? "caffè"))
(def max-name (apply text+ (map (fn (n) "a") (range 200))))
(assert-equal true (alien-name? max-name))
(assert-equal false (alien-name? (text+ max-name "a")))
(assert-equal true (alien-path? "src/core/a.lxs"))
(assert-equal true (alien-path? ".config/check.yml"))
(assert-equal false (alien-path? ".github/workflows/test.yml"))
(assert-equal false (alien-path? "/src/core/a.lxs"))
(assert-equal false (alien-path? "-unsafe"))
(assert-equal false (alien-path? "a/../b"))
(assert-equal false (alien-path? "a//b"))
(assert-equal false (alien-path? ".git/index"))
(assert-equal false (alien-path? "dir/.git/index"))
(assert-equal '(true ("main" "feature/a")) (alien-gitdep '(depends "main" "feature/a")))
(assert-equal '(true nil) (alien-gitdep '(depends)))
(assert-equal '(false duplicate-dependency) (alien-gitdep '(depends "main" "main")))
(assert-equal '(false invalid-branch-name) (alien-gitdep '(depends "main" "bad name")))
(assert-equal '(false invalid-branch-name) (alien-gitdep '(depends main)))
(assert-equal '(false invalid-gitdep) (alien-gitdep '(other "main")))
(assert-equal '(false invalid-gitdep) (alien-gitdep nil))
(assert-equal true (alien-line? ""))
(assert-equal true (alien-line? "one	line café"))
(assert-equal false (alien-line? "two\nlines"))
(assert-equal false (alien-line? "carriage\rreturn"))
(assert-equal false (alien-line? 'line))
(assert-equal true (alien-anchor? '("doc/file.lxs" 1 "before")))
(assert-equal false (alien-anchor? '("doc/file.lxs" 0 "before")))
(assert-equal false (alien-anchor? '("doc/file.lxs" 1.5 "before")))
(assert-equal false (alien-anchor? '("doc/file.lxs" 1)))
(assert-equal false (alien-anchor? '("/unsafe" 1 "before")))
(assert-equal false (alien-anchor? '("doc/file.lxs" 1 "two\nlines")))
(assert-equal true (alien-line-edit? '(E1 "doc/a.lxs" 1 "before" "after" nil)))
(assert-equal true (alien-line-edit? '(E1 "doc/a.lxs" 1 "before" "after" (("doc/b.lxs" 2 "anchor")))))
(assert-equal false (alien-line-edit? '(nil "doc/a.lxs" 1 "before" "after" nil)))
(assert-equal false (alien-line-edit? '(E1 "doc/a.lxs" 1 "before" "two\nlines" nil)))
(assert-equal false (alien-line-edit? '(E1 "doc/a.lxs" 1 "before" "after" (("doc/b.lxs" 0 "anchor")))))
(assert-equal false (alien-line-edit? '(E1 "doc/a.lxs" 1 "before" "after" (("doc/b.lxs" 2 "ok") ("../b.lxs" 1 "bad")))))
(assert-equal false (alien-line-edit? '(E1 "doc/a.lxs" 1 "before" "after" 42)))
(try (alien-distinct '(one . two))
     (catch error c (print (list (condition-type c) (ex-message c)))))
true
LAXIS
interpreter=$("$@" run alien-distinct.lxs contract.lxs)
native=$("$@" eval '(do (load "alien-distinct.lxc") (load "contract.lxs"))')
test "$native" = "$interpreter"$'\ntrue' || { printf 'Interpreter:\n%s\nNative:\n%s\n' "$interpreter" "$native"; exit 1; }
cat >rebind.lxs <<'LAXIS'
(def calls 0)
(set alien-equal? (fn (a b) (set calls (+ calls 1)) true))
(assert-equal '(one) (alien-distinct '(one)))
(assert-equal "compiled expression requires a verified native target: alien-equal?"
    (try (alien-distinct '(one two)) (catch error c (ex-message c))))
(assert-equal 0 calls)
(def original-all alien-all?)
(set alien-all? (fn (predicate items) (set calls (+ calls 1)) true))
(assert-equal false (alien-name? ""))
(assert-equal "compiled expression requires a verified native target: alien-all?"
    (try (alien-name? "a") (catch error c (ex-message c))))
(assert-equal 0 calls)
(def original-name alien-name?)
(set alien-name? (fn (value) (set calls (+ calls 1)) true))
(assert-equal '(false invalid-gitdep) (alien-gitdep nil))
(assert-equal "compiled expression requires a verified native target: alien-name?"
    (try (alien-path? "a") (catch error c (ex-message c))))
(assert-equal 0 calls)
(set alien-name? original-name)
(set alien-all? original-all)
(set alien-line? (fn (value) (set calls (+ calls 1)) true))
(assert-equal false (alien-anchor? '("valid" 0 "line")))
(assert-equal "compiled expression requires a verified native target: alien-line?"
    (try (alien-anchor? '("valid" 1 "line")) (catch error c (ex-message c))))
(assert-equal 0 calls)
LAXIS
test "$("$@" eval '(do (load "alien-distinct.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git distinct/name/path/dependencies/line validators: 48 exact outcomes, improper input error and checked callbacks passed'
