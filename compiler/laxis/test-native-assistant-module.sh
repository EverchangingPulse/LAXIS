#!/usr/bin/env bash
# Test the unchanged bundled Assistant module, only loading and inspecting it.
# No Assistant functions, gateways, or external services are called.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
R=$(cd "$(dirname "$0")/../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
cp "$R"/lib/{assistant,math}.lxs .
mapfile -t declared < <(awk '/^\(defn / {print $2}' assistant.lxs)
test "${#declared[@]}" -gt 0
for name in "${declared[@]}"; do [[ "$name" =~ ^[A-Za-z0-9_+!?-]+$ ]]; done
test "$("$@" eval '(compile-file "assistant.lxs")')" = '"assistant.lxc"'
test "$("$@" eval "(do (load \"assistant.lxc\") (length (filter (fn (name) (not (eq? (car (function-info (eval name))) (quote native)))) (quote (${declared[*]})))))")" = 0
printf 'PASS: all %s named Assistant functions load as native\n' "${#declared[@]}"
