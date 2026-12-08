#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn kit-apk /,$d' "$source_root/lib/build-kit.lxs" > field.lxs
test "$("$@" eval '(compile-file "field.lxs")')" = '"field.lxc"'
cat > contract.lxs <<'LAXIS'
(list (kit-safe-field? "")
      (kit-safe-field? "src/main.lxs")
      (kit-safe-field? "é🚲")
      (kit-safe-field? "a\tb")
      (kit-safe-field? "a\nb")
      (kit-safe-field? "a\rb")
      (kit-safe-field? "\r\n")
      (kit-safe-field? 4)
      (kit-safe-field? nil)
      (kit-safe-field? '("text")))
LAXIS
actual=$("$@" eval '(do (load "field.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "field.lxs") (load "contract.lxs"))')
test "$actual" = '(true true true true false false false false false false)'
test "$actual" = "$expected"
test "$("$@" eval '(do (load "field.lxc") (car (function-info kit-safe-field?)))')" = native
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(def text-contains? (fn (text part) (set calls (+ calls 1)) false))
(list (try (kit-safe-field? "line\n") (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "field.lxc") (load "rejection.lxs"))')
case "$rejected" in
    *'text-contains?'*' 0)') ;;
    *) printf 'Unexpected unsafe Build Kit field result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original native Build Kit field validation; ten exact outcomes and checked text binding'
