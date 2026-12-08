#!/usr/bin/env bash
# Native exact Assistant protected entry. No external gateway or tools.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
R=$(cd "$(dirname "$0")/../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
cat > protected.lxs <<'LAXIS'
(def agent-optimization-profile "unset")
(def agent-local-routing-enabled true)
(def agent-archive-enabled true)
(def agent-local-tools-enabled true)
(def agent-archive-prior-input '(sentinel))
(def agent-archive-prior-tools "unset")
(defn agent-profile-valid? (profile)
    (let ((chosen profile))
        (set chosen profile)
        (eq? chosen "quality")))
(defn inert-toy-gateway (operation payload)
    (let ((output payload))
        (set output payload)
        output))
(defn assistant-develop-persistent (gateway selected catalog context persisted meter question shell storage budget restore-view marker entries config root)
    (do "inert-native-result"))
LAXIS
awk '/^\(defn assistant-develop-optimized / { capture=1 } capture && /^\(defn / && $2 != "assistant-develop-optimized" { exit } capture { print }' "$R/lib/assistant.lxs" >> protected.lxs
"$@" eval '(compile-file "protected.lxs")'
valid=$("$@" eval '(do (load "protected.lxc") (list (car (function-info assistant-develop-optimized)) (assistant-develop-optimized inert-toy-gateway nil nil nil nil nil nil nil nil nil nil nil nil nil nil "quality") agent-optimization-profile agent-local-routing-enabled agent-archive-enabled agent-local-tools-enabled (null? agent-archive-prior-input) agent-archive-prior-tools))')
echo "$valid"
test "$valid" = '(native "inert-native-result" "balanced" false false false true "")'
invalid=$("$@" eval '(do (load "protected.lxc") (let ((message (try (assistant-develop-optimized inert-toy-gateway nil nil nil nil nil nil nil nil nil nil nil nil nil nil "invalid") (catch error c (ex-message c))))) (list message agent-optimization-profile agent-local-routing-enabled agent-archive-enabled agent-local-tools-enabled (null? agent-archive-prior-input) agent-archive-prior-tools)))')
echo "$invalid"
test "$invalid" = '("Invalid optimization profile" "balanced" false false false true "")'
echo 'PASS: original Assistant protected body returns and rethrows with cleanup; inert gateway only'
