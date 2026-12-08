#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-syntax-template-drivers /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-syntax-template-variables)))')" = native
cat > contract.lxs <<'LAXIS'
(defn tall (count value)
    (if (< count 1) value (list (tall (- count 1) value))))
(list (meta-syntax-template-variables '?x)
      (meta-syntax-template-variables 'literal)
      (meta-syntax-template-variables nil)
      (meta-syntax-template-variables '((?x ?y) ((?z)) ?x))
      (meta-syntax-template-variables '((?x . ?y) . ?z))
      (meta-syntax-template-variables '(left (?x ... (right ?y)) ?x ?z))
      (meta-syntax-template-variables (tall 24 '((?x) ?y)))
      (length (meta-syntax-template-variables (map (fn (ignored) '?x) (range 64)))))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "$actual" = "$expected"
test "$actual" = '((?x) () () (?x ?y ?z ?x) (?x ?y ?z) (?x ?y ?x ?z) (?x ?y) 64)'
cat > rebind.lxs <<'LAXIS'
(def calls 0)
(defn append (a b) (set calls (+ calls 1)) nil)
(list (meta-syntax-template-variables '?x)
      (try (meta-syntax-template-variables '(?x ?y)) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "meta-prefix.lxc") (load "rebind.lxs"))')
case "$rejected" in
    '((?x) "'*'canonical append binding'*' 0)'|'((?x) "'*'original append binding'*' 0)'|'((?x) "'*'builtin append'*' 0)') ;;
    *) printf 'Unexpected append rebinding outcome: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Meta template variable walk preserves order and repeated variables, and guards append before recursion'
