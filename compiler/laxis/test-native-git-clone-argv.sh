#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-dispatch /,$d' "$source_root/lib/git.lxs" > clone-argv.lxs
test "$("$@" eval '(compile-file "clone-argv.lxs")')" = '"clone-argv.lxc"'
cat > contract.lxs <<'LAXIS'
(defn result (x)
    (try (git-clone-argv x) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result (list "fixture-source" "fixture-destination"))
      (result (list ''fixture-source ''fixture-destination))
      (result (list "fixture-source" "hé"))
      (result (list "" "--flag")) (result (list "--flag" ""))
      (result (list "fixture-source" 42))
      (result (list 42)) (result (list 42 "--flag" "extra")) (result nil))
LAXIS
actual=$("$@" eval '(do (load "clone-argv.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "clone-argv.lxs") (load "contract.lxs"))')
test "${actual//clone-argv.lxc/clone-argv.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
prefix='("clone" "--no-recurse-submodules" "--template=" "--" '
case "$actual" in
    "($prefix"*'"fixture-source" "fixture-destination") '*"$prefix"*'"hé") ('*'Empty Git operand'*'Use semantic modes, not Git flags'*'Expected (clone '*) ;;
    *) printf 'Unexpected Git clone argv result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "clone-argv.lxc") (list (car (function-info git-clone-argv)) (car (function-info git-operand))))')" = '(native native)'
cat > rebind-operand.lxs <<'LAXIS'
(def calls 0)
(defn git-operand (x) (set calls (+ calls 1)) "forged")
(list (try (git-clone-argv (list "fixture-source")) (catch error c (ex-message c)))
      (try (git-clone-argv (list "fixture-source" "fixture-destination")) (catch error c (ex-message c))) calls)
LAXIS
cat > rebind-map.lxs <<'LAXIS'
(def calls 0)
(defn map (f xs) (set calls (+ calls 1)) '("forged"))
(list (try (git-clone-argv (list "fixture-source")) (catch error c (ex-message c)))
      (try (git-clone-argv (list "fixture-source" "fixture-destination")) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "clone-argv.lxc") (load "rebind-operand.lxs"))')
case "$rejected" in
    '("Expected (clone '*'" "'*'verified native unary callback'*' 0)'|'("Expected (clone '*'" "'*'original git-operand binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git operand result: %s\n' "$rejected" >&2; exit 1 ;;
esac
rejected=$("$@" eval '(do (load "clone-argv.lxc") (load "rebind-map.lxs"))')
case "$rejected" in
    '("Expected (clone '*'" "'*'canonical sequence-map binding'*' 0)') ;;
    *) printf 'Unexpected rebound map result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git clone argv matches nine data-only inputs, complete mapped error traces, and rejects replaced operand and map'
