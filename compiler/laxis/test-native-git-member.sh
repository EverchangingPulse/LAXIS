#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-quoted-symbol? /,$d' "$source_root/lib/git.lxs" > member.lxs
test "$("$@" eval '(compile-file "member.lxs")')" = '"member.lxc"'
cat > contract.lxs <<'LAXIS'
(list (git-member? 'push nil)
      (git-member? 'push '(push))
      (git-member? 'pull '(fetch pull push))
      (git-member? 'push '(fetch pull push push))
      (git-member? 'clone '(fetch pull push))
      (git-member? "push" '(fetch pull push))
      (git-member? "hé" '("test" "hé"))
      (git-member? 4095 (range 4096))
      (git-member? -1 (range 4096))
      (try (git-member? 'push '(fetch . tail)) (catch error c (list (condition-type c) (ex-message c)))))
LAXIS
actual=$("$@" eval '(do (load "member.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "member.lxs") (load "contract.lxs"))')
test "$actual" = "$expected"
case "$actual" in
    '(false true true true false false true true false ('*) ;;
    *) printf 'Unexpected Git membership result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "member.lxc") (car (function-info git-member?)))')" = native
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(def cdr (fn (xs) (set calls (+ calls 1)) nil))
(list (try (git-member? 'push '(fetch push)) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "member.lxc") (load "rejection.lxs"))')
case "$rejected" in
    *'canonical'*' 0)'|*'original'*' 0)') ;;
    *) printf 'Unexpected rebound membership result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git membership natively matches ten interpreter results and rejects a replaced cdr binding'
