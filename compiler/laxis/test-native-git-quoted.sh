#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-mode? /,$d' "$source_root/lib/git.lxs" > predicate.lxs
test "$("$@" eval '(compile-file "predicate.lxs")')" = '"predicate.lxc"'
cat > contract.lxs <<'LAXIS'
(list (git-quoted-symbol? ''push)
      (git-quoted-symbol? ''|æ|)
      (git-quoted-symbol? (list 'quote (gensym)))
      (git-quoted-symbol? '(quote "push"))
      (git-quoted-symbol? '(quote 1))
      (git-quoted-symbol? '(quote))
      (git-quoted-symbol? '(quote push pull))
      (git-quoted-symbol? '(other push))
      (git-quoted-symbol? '(quote . push))
      (git-quoted-symbol? "push")
      (git-quoted-symbol? nil))
LAXIS
actual=$("$@" eval '(do (load "predicate.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "predicate.lxs") (load "contract.lxs"))')
test "$actual" = "$expected"
test "$actual" = '(true true true false false false false false false false false)'
test "$("$@" eval '(do (load "predicate.lxc") (car (function-info git-quoted-symbol?)))')" = native
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(def at (fn (x i) (set calls (+ calls 1)) 'push))
(list (git-quoted-symbol? '(other push))
      (try (git-quoted-symbol? ''push) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "predicate.lxc") (load "rejection.lxs"))')
case "$rejected" in
    '(false "'*'canonical'*' 0)'|'(false "'*'original'*' 0)') ;;
    *) printf 'Unexpected rebound quote predicate result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git quote predicate matches eleven interpreter cases and protects its index binding'
