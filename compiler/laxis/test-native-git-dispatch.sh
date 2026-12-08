#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-argv /,$d' "$source_root/lib/git.lxs" > dispatch.lxs
test "$("$@" eval '(compile-file "dispatch.lxs")')" = '"dispatch.lxc"'
cat > contract.lxs <<'LAXIS'
(defn result (op x)
    (try (git-dispatch op x) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result 'clone (list "fixture-source" "fixture-destination"))
      (result 'repositories nil) (result 'auth-status nil) (result 'version nil)
      (result 'init nil) (result 'status (list ''long)) (result 'diff (list ''staged))
      (result 'log (list ''limit 5)) (result 'branch nil)
      (result 'add (list "fixture-one" ''fixture-two))
      (result 'commit (list ''message "placeholder"))
      (result 'switch (list ''create "fixture-branch"))
      (result 'remote (list ''add ''upstream "fixture-repo"))
      (result 'config (list ''author-name "Fixture Author"))
      (result 'fetch nil) (result 'pull (list ''fixture-remote)) (result 'push nil)
      (result 'unknown nil) (result 'add nil) (result 'branch (list "unexpected"))
      (result 'add (list "" "--flag")) (result 'add (list "--flag" ""))
      (result 'switch (list ''create "--flag")))
LAXIS
actual=$("$@" eval '(do (load "dispatch.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "dispatch.lxs") (load "contract.lxs"))')
test "${actual//dispatch.lxc/dispatch.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
prefix='(("clone" "--no-recurse-submodules" "--template=" "--" "fixture-source" "fixture-destination") ("repositories") ("auth-status") ("version") ("init" "--template=" "-b" "main") ("status" "--long") ("diff" "--cached") ("log" "-n" "5" "--oneline") ("branch") ("add" "fixture-one" "fixture-two") ("commit" "-m" "placeholder") ("switch" "-c" "fixture-branch") ("remote" "add" "upstream" "fixture-repo") ("config" "user.name" "Fixture Author") ("fetch" "origin") ("pull" "--ff-only" "fixture-remote") ("push" "origin") '
case "$actual" in
    "$prefix"*'Unsupported Git operation; omit the git prefix'*'At least one file is required'*'Unexpected Git arguments'*'Empty Git operand'*'Use semantic modes, not Git flags'*) ;;
    *) printf 'Unexpected Git dispatch result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "dispatch.lxc") (car (function-info git-dispatch)))')" = native
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(defn git-status-argv (x) (set calls (+ calls 1)) '("forged"))
(defn git-operand (x) (set calls (+ calls 1)) "forged")
(list (git-dispatch 'version nil)
      (try (git-dispatch 'status nil) (catch error c (ex-message c)))
      (try (git-dispatch 'add (list "fixture-file")) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "dispatch.lxc") (load "rejection.lxs"))')
case "$rejected" in
    '(("version") "'*'verified native target: git-status-argv'*'verified native unary callback'*' 0)') ;;
    *) printf 'Unexpected rebound Git dispatch result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git dispatch matches seventeen data-only routes and six traced rejections, and refuses replaced dependencies'
