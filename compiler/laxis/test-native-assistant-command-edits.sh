#!/usr/bin/env bash
# Native candidate CLI; may be prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed -n '1,/^(defn ag-chat-route /{ /^(defn ag-chat-route /!p; }' "$source_root/lib/assistant.lxs" > command-edits.lxs
test "$("$@" eval '(compile-file "command-edits.lxs")')" = '"command-edits.lxc"'
cat > query.lxs <<'LAXIS'
(def g (ag-default))
(def g1 (ag-with-command g "assistant" "verify" "Check it"))
(def g2 (ag-with-command g1 "assistant" "verify" "Check it twice"))
(list (ag-commands (ag-profile g "assistant"))
  (ag-commands (ag-profile g1 "assistant"))
  (ag-commands (ag-profile g2 "assistant"))
  (eq? g (ag-with-command g "elsewhere" "verify" "Check it"))
  (eq? g (ag-with-command g "assistant" "define" "Invalid reserved name"))
  (ag-commands (ag-profile (ag-without-command g2 "assistant" "verify") "assistant"))
  (eq? g2 (ag-without-command g2 "elsewhere" "verify"))
  (ag-trim-start "")
  (ag-trim-start " \t\r\nvalue   ")
  (ag-split-first "")
  (ag-split-first " \tfirst\n  second three"))
LAXIS
for ext in lxc lxs; do
    "$@" eval "(do (load \"command-edits.$ext\") (load \"query.lxs\"))" > "$ext.values"
done
diff -u lxs.values lxc.values
test "$("$@" eval '(do (load "command-edits.lxc") (list (car (function-info ag-with-command)) (car (function-info ag-without-command)) (car (function-info ag-trim-start)) (car (function-info ag-split-first))))')" = '(native native native native)'
cat > rebound.lxs <<'LAXIS'
(def calls 0)
(set ag-profile (fn (g id) (set calls (+ calls 1)) nil))
(list (try (ag-with-command (ag-default) "assistant" "verify" "Check it")
           (catch error c (ex-message c))) calls)
LAXIS
rebound=$("$@" eval '(do (load "command-edits.lxc") (load "rebound.lxs"))')
case "$rebound" in
  *'ag-profile'*' 0)') ;;
  *) printf 'Unexpected rejected Assistant profile replacement: %s\n' "$rebound" >&2; exit 1 ;;
esac
echo 'PASS: four original Assistant definition entries, 11 functional outcomes and checked profile binding'
