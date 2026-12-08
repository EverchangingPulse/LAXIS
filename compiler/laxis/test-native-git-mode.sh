#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-literal /,$d' "$source_root/lib/git.lxs" > mode.lxs
test "$("$@" eval '(compile-file "mode.lxs")')" = '"mode.lxc"'
cat > contract.lxs <<'LAXIS'
(list (git-mode? ''short 'short)
      (git-mode? ''long 'short)
      (git-mode? 'short 'short)
      (git-mode? "short" 'short)
      (git-mode? '(quote "short") "short")
      (git-mode? '(quote . short) 'short)
      (git-mode? ''short "short")
      (git-mode? ''short nil)
      (git-mode? nil 'short)
      (let ((fresh (gensym))) (git-mode? (list 'quote fresh) fresh)))
LAXIS
actual=$("$@" eval '(do (load "mode.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "mode.lxs") (load "contract.lxs"))')
test "$actual" = "$expected"
test "$actual" = '(true false false false false false false false false true)'
test "$("$@" eval '(do (load "mode.lxc") (list (car (function-info git-mode?)) (car (function-info git-quoted-symbol?))))')" = '(native native)'
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(defn git-quoted-symbol? (x) (set calls (+ calls 1)) true)
(list (try (git-mode? ''short 'short) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "mode.lxc") (load "rejection.lxs"))')
case "$rejected" in
    *'verified native target: git-quoted-symbol?'*' 0)'|*'original git-quoted-symbol? binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git mode result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git mode matches ten interpreter cases and protects its native predicate dependency'
