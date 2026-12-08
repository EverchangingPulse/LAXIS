#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn %wiki-lower-code/,$d' "$root/lib/wiki.lxs" >prefix.lxs
test "$("$@" eval '(compile-file "prefix.lxs")')" = '"prefix.lxc"'
cat >contract.lxs <<'LAXIS'
(assert-equal '((foo 1) (bar 2)) (%wiki-payload "(lxd (kind wiki-entries) (name \"wiki-entries\") (payload ((foo 1) (bar 2))))" 'wiki-entries "wiki-entries"))
(assert-equal "Invalid Wiki .lxd envelope" (try (%wiki-payload "(lxd (kind wiki-entries))" 'wiki-entries "wiki-entries") (catch error c (ex-message c))))
(assert-equal "Invalid Wiki .lxd envelope" (try (%wiki-payload "(wrong (kind wiki-entries) (name \"wiki-entries\") (payload ()))" 'wiki-entries "wiki-entries") (catch error c (ex-message c))))
(assert-equal "Invalid Wiki .lxd kind" (try (%wiki-payload "(lxd (kind other) (name \"wiki-entries\") (payload ()))" 'wiki-entries "wiki-entries") (catch error c (ex-message c))))
(assert-equal "Invalid Wiki .lxd name" (try (%wiki-payload "(lxd (kind wiki-entries) (name 7) (payload ()))" 'wiki-entries "wiki-entries") (catch error c (ex-message c))))
(assert-equal "Invalid Wiki .lxd payload" (try (%wiki-payload "(lxd (kind wiki-entries) (name \"wiki-entries\") (data ()))" 'wiki-entries "wiki-entries") (catch error c (ex-message c))))
(assert-equal "Invalid Wiki records" (try (%wiki-payload "(lxd (kind wiki-entries) (name \"wiki-entries\") (payload 42))" 'wiki-entries "wiki-entries") (catch error c (ex-message c))))
(assert-equal "expected Wiki data text" (try (%wiki-payload 42 'wiki-entries "wiki-entries") (catch error c (ex-message c))))
LAXIS
# The harness is ordinary console code; the functions under test come only
# from the artifact, linked against the exact bundled source prefix.
"$@" eval '(do (load "prefix.lxc") (load "contract.lxs"))'
echo 'Wiki payload contract: 8 cases passed'
