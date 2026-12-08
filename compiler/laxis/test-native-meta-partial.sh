#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-specialize /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-partial)))')" = native
cat > contract.lxs <<'LAXIS'
(defn result (expression constants depth)
    (try (meta-partial expression constants depth) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result 42 nil 16) (result 'x '((x 17)) 16) (result 'unbound nil 16)
      (result true nil 16) (result false nil 16)
      (result '(+ 12 30) nil 16) (result '(* x 6) '((x 7)) 16)
      (result '(if true (+ 15 27) (irrelevant)) nil 16)
      (result '(if false (irrelevant) (+ 39 3)) nil 16)
      (result '(if unknown (+ 1 2) (* 3 4)) nil 16)
      (result '(+ 1 2) nil 0)
      (result '(if true 1) nil 16)
      (result '(unknown 1 2) nil 16)
      (result "unsupported atom" nil 16)
      (result '(+ unbound (* 2 3)) nil 16))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    '(42 17 unbound true false 42 42 42 42 (if unknown 3 12) '*'+ unbound 6))') ;;
    *) printf 'Unexpected partial evaluation result: %s\n' "$actual" >&2; exit 1 ;;
esac
cat > rebind.lxs <<'LAXIS'
(def calls 0)
(defn meta-headed? (form name) (set calls (+ calls 1)) true)
(list (meta-partial 'x '((x 42)) 16)
      (try (meta-partial '(+ 1 2) nil 16) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "meta-prefix.lxc") (load "rebind.lxs"))')
case "$rejected" in
    '(42 "'*'verified native target: meta-headed?'*' 0)'|'(42 "'*'original meta-headed? binding'*' 0)') ;;
    *) printf 'Unexpected rebound partial evaluator dependency: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Meta partial evaluation matches fifteen interpreter outcomes and rejects a replaced dependency before calling it'
