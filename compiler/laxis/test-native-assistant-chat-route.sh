#!/usr/bin/env bash
# Native candidate CLI; may be prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed -n '1,/^(defn assistant-json-string /{ /^(defn assistant-json-string /!p; }' "$source_root/lib/assistant.lxs" > chat-route.lxs
test "$("$@" eval '(compile-file "chat-route.lxs")')" = '"chat-route.lxc"'
cat > query.lxs <<'LAXIS'
(def g (ag-default))
(def g1 (ag-with-command g "assistant" "verify" "Check it"))
(list (ag-chat-route g "assistant" "  ordinary message  ")
      (ag-chat-route g "assistant" " @unknown test")
      (ag-chat-route g "assistant" "@assistant ordinary")
      (ag-chat-route g "assistant" "@assistant #define example some instructions")
      (ag-chat-route g "assistant" "#remove example")
      (ag-chat-route g "assistant" "#commands")
      (ag-chat-route g "assistant" "#missing ordinary")
      (ag-chat-route g1 "assistant" "#verify")
      (ag-chat-route g1 "assistant" "#verify some input")
      (ag-move g "somewhere" 20 40)
      (ag-profile (ag-move g "assistant" 125 300) "assistant")
      (assistant-join nil ",")
      (assistant-join '("one") ",")
      (assistant-join '("one" "two") ",")
      (assistant-array '("true" "42" "null")))
LAXIS
for ext in lxc lxs; do
    "$@" eval "(do (load \"chat-route.$ext\") (load \"query.lxs\"))" > "$ext.values"
done
diff -u lxs.values lxc.values
test "$("$@" eval '(do (load "chat-route.lxc") (list (car (function-info ag-chat-route)) (car (function-info ag-move)) (car (function-info assistant-join)) (car (function-info assistant-array))))')" = '(native native native native)'
cat > rebound.lxs <<'LAXIS'
(def calls 0)
(set ag-address (fn (g selected text) (set calls (+ calls 1)) nil))
(list (try (ag-chat-route (ag-default) "assistant" "hi") (catch error c (ex-message c))) calls)
LAXIS
rebound=$("$@" eval '(do (load "chat-route.lxc") (load "rebound.lxs"))')
case "$rebound" in
  *'ag-address'*' 0)') ;;
  *) printf 'Unexpected rejected Assistant address replacement: %s\n' "$rebound" >&2; exit 1 ;;
esac
echo 'PASS: four original Assistant routing/formatting definitions, 15 matching outcomes and checked address binding'
