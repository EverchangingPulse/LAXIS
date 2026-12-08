#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn %wiki-check-entry/,$d' "$root/lib/wiki.lxs" >wiki-prefix.lxs
test "$("$@" eval '(compile-file "wiki-prefix.lxs")')" = '"wiki-prefix.lxc"'
cat >contract.lxs <<'LAXIS'
(def entries (dictionary 'alpha "A" 'beta "B"))
(assert-equal unit (%wiki-check-keys '(alpha beta) entries 2 "invalid posting"))
(assert-equal unit (%wiki-check-keys nil entries 0 "invalid posting"))
(assert-equal "invalid posting" (try (%wiki-check-keys '(alpha beta) entries 1 "invalid posting") (catch error c (ex-message c))))
(assert-equal "invalid posting" (try (%wiki-check-keys '(absent) entries 1 "invalid posting") (catch error c (ex-message c))))
(assert-equal "invalid posting" (try (%wiki-check-keys '("alpha") entries 1 "invalid posting") (catch error c (ex-message c))))
(assert-equal "duplicate dictionary key" (try (%wiki-check-keys '(alpha alpha) entries 2 "invalid posting") (catch error c (ex-message c))))
LAXIS
test "$("$@" eval '(do (load "wiki-prefix.lxc") (load "contract.lxs"))')" = true
echo 'Wiki key validation: 6 cases passed'
