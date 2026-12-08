#!/usr/bin/env bash
# Native candidate CLI; may be prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
# Preserve the declaration order, dependencies, and physical source positions.
sed -n '1,/^(defn ag-command (p /{ /^(defn ag-command (p /!p; }' "$source_root/lib/assistant.lxs" > mentions.lxs
test "$("$@" eval '(compile-file "mentions.lxs")')" = '"mentions.lxc"'
cat > query.lxs <<'LAXIS'
(def g '(1 (("assistant") ("alice") ("bob")) ()))
(list
  (ag-address g "assistant" "")
  (ag-address g "assistant" "No mention")
  (ag-address g "assistant" "email@alice.com")
  (ag-address g "assistant" "@! no valid id")
  (ag-address g "assistant" "@alice say hi")
  (ag-address g "assistant" "a @alice b @alice c")
  (ag-address g "assistant" "a @alice b @bob c")
  (ag-address g "assistant" "@unknown abc")
  (ag-address g "assistant" "é\t@bob\nend"))
LAXIS
cat > errors.lxs <<'LAXIS'
(def probes (apply text+ (map (fn (x) "email@x @! ") (range 90))))
(try (ag-find-mentions (ag-default) probes 0 "" nil "bad")
     (catch error c (list (condition-type c) (ex-message c) (condition-trace c))))
LAXIS
for ext in lxc lxs; do
    "$@" eval "(do (load \"mentions.$ext\") (load \"query.lxs\"))" > "$ext.values"
    "$@" eval "(do (load \"mentions.$ext\") (load \"errors.lxs\"))" > "$ext.errors"
done
cmp lxc.values lxs.values
diff -u lxs.errors lxc.errors
test "$("$@" eval '(do (load "mentions.lxc") (list (car (function-info ag-find-mentions)) (car (function-info ag-address))))')" = '(native native)'
cat > rebound.lxs <<'LAXIS'
(def calls 0)
(set ag-next-token (fn (text start) (set calls (+ calls 1)) start))
(list (try (ag-address (ag-default) "assistant" "@assistant hi") (catch error c (ex-message c))) calls)
LAXIS
rebound=$("$@" eval '(do (load "mentions.lxc") (load "rebound.lxs"))')
case "$rebound" in
  *'ag-next-token'*' 0)') ;;
  *) printf 'Unexpected rejected Assistant resolver replacement: %s\n' "$rebound" >&2; exit 1 ;;
esac
echo 'PASS: original Assistant mention scanner and address resolver, nine cases, retained long-tail error trace, and checked native binding'
