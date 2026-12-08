#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
cp "$source_root/lib/git.lxs" git.lxs
test "$("$@" eval '(compile-file "git.lxs")')" = '"git.lxc"'
cat > native-check.lxs <<'LAXIS'
(map (fn (f) (car (function-info f)))
     (list git-member? git-quoted-symbol? git-mode? git-literal git-operand git-no-args
           git-status-argv git-diff-argv git-log-options git-commit-argv git-switch-argv
           git-remote-argv git-config-argv git-network-argv git-clone-argv git-dispatch git-argv))
LAXIS
cat > contract.lxs <<'LAXIS'
(defn details (c) (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))
(defn result (x) (try (git-argv x) (catch error c (details c))))
(list (result '(status)) (result (list 'diff ''staged))
      (result (list 'add "fixture-one" ''fixture-two))
      (result '(clone "fixture-source" "fixture-destination"))
      (result '(pull "fixture-remote" "fixture-branch"))
      (result nil) (result "status") (result 'status) (result '(status . args))
      (result '(not-an-operation)) (result (list 'add "" "--flag"))
      (try (git-argv) (catch error c (details c)))
      (try (git-argv '(status) '(diff)) (catch error c (details c))))
LAXIS
cat > rebind.lxs <<'LAXIS'
(def calls 0)
(defn git-dispatch (op args) (set calls (+ calls 1)) '("forged"))
(list (try (git-argv nil) (catch error c (ex-message c)))
      (try (git-argv '(status)) (catch error c (ex-message c))) calls)
LAXIS
expected=$("$@" eval '(do (load "git.lxs") (load "contract.lxs"))')
# The trusted module verifier requires the original source companion. Missing
# provenance must reject the artifact rather than execute anything.
mv git.lxs preserved-original.lxs
test "$("$@" eval '(try (load "git.lxc") (catch error c (ex-message c)))')" = '"missing or oversized file"'
mv preserved-original.lxs git.lxs
# A fresh process verifies the original companion and installs the native entries.
test "$("$@" eval '(do (load "git.lxc") (load "native-check.lxs"))')" = '(native native native native native native native native native native native native native native native native native)'
actual=$("$@" eval '(do (load "git.lxc") (load "contract.lxs"))')
test "${actual//git.lxc/git.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
prefix='(("status" "--short") ("diff" "--cached") ("add" "fixture-one" "fixture-two") ("clone" "--no-recurse-submodules" "--template=" "--" "fixture-source" "fixture-destination") ("pull" "--ff-only" "fixture-remote" "fixture-branch") '
case "$actual" in
    "$prefix"*'Git operation required'*'Expected (operation '*"arguments..."*'Unsupported Git operation; omit the git prefix'*'Empty Git operand'*) ;;
    *) printf 'Unexpected Git argv result: %s\n' "$actual" >&2; exit 1 ;;
esac
rejected=$("$@" eval '(do (load "git.lxc") (load "rebind.lxs"))')
case "$rejected" in
    '("Git operation required" "'*'verified native target: git-dispatch'*' 0)'|'("Git operation required" "'*'original git-dispatch binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git dispatch result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: full unchanged Git library loads all seventeen functions natively; thirteen data-only cases and full error traces match'
