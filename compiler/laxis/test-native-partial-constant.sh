#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed -n '/^(defn partial-constant? /,/^(defn partial-safe-expression? /{ /^(defn partial-safe-expression? /d; p; }' "$source_root/lib/optimizer.lxs" > partial-constant.lxs
test "$("$@" eval '(compile-file "partial-constant.lxs")')" = '"partial-constant.lxc"'
cat > contract.lxs <<'LAXIS'
(list (partial-constant? 42) (partial-constant? 1.5)
      (partial-constant? (bigint "9223372036854775808"))
      (partial-constant? "") (partial-constant? "hé")
      (partial-constant? true) (partial-constant? false) (partial-constant? unit)
      (partial-constant? nil) (partial-constant? 'variable)
      (partial-constant? (list 42)) (partial-constant? (array 42))
      (partial-constant? (fn () 42)))
LAXIS
actual=$("$@" eval '(do (load "partial-constant.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "partial-constant.lxs") (load "contract.lxs"))')
test "$actual" = "$expected"
test "$actual" = '(true true true true true true true true false false false false false)'
test "$("$@" eval '(do (load "partial-constant.lxc") (car (function-info partial-constant?)))')" = native
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(defn string? (x) (set calls (+ calls 1)) true)
(list (partial-constant? 42)
      (try (partial-constant? "literal") (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "partial-constant.lxc") (load "rejection.lxs"))')
case "$rejected" in
    '(true "'*'original string? binding'*' 0)'|'(true "'*'canonical string? binding'*' 0)') ;;
    *) printf 'Unexpected rebound string predicate result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original partial constant predicate matches thirteen interpreter inputs and refuses rebound string? only when reached'
