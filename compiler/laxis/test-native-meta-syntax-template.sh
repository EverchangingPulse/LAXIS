#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-syntax-choose /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-syntax-template)))')" = native
cat > contract.lxs <<'LAXIS'
(defn result (template bindings)
    (try (meta-syntax-template template bindings) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result 'atom nil)
      (result '?x '((?x 42 0)))
      (result '(?x ?x) '((?x value 0)))
      (result '(?x . ?y) '((?x head 0) (?y tail 0)))
      (result '(?x ... end) '((?x (1 2 3) 1)))
      (result '(?x ... end) '((?x () 1)))
      (result '((?x ...) ...) '((?x ((1 2) (3)) 2)))
      (result '?missing nil)
      (result '?x '((?x (1 2) 1)))
      (result '(?x ...) '((?x 42 0))))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(atom 42 (value value) (head . tail) (1 2 3 end) (end) ((1 2) (3)) "*) ;;
    *) printf 'Unexpected template expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
cat > rebind.lxs <<'LAXIS'
(def calls 0)
(defn append (a b) (set calls (+ calls 1)) nil)
(list (meta-syntax-template '?x '((?x 42 0)))
      (try (meta-syntax-template '(?x ... end) '((?x (1 2) 1))) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "meta-prefix.lxc") (load "rebind.lxs"))')
case "$rejected" in
    '(42 "'*'canonical append binding'*' 0)'|'(42 "'*'original append binding'*' 0)') ;;
    *) printf 'Unexpected append rebinding outcome: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Meta template expansion preserves recursion, ellipsis, errors, and checked append'
