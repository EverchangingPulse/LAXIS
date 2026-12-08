#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
[[ $# -ge 1 ]] || { echo "usage: $0 [emulator] native-laxis" >&2; exit 2; }
runner=("$@")
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"

# Retain the original declaration order, including inert attachment defaults
# between the reasoning caller and its checked forward model-tier definition.
awk '
  /^\(/ {copy=0}
  /^\(defn agent-(member\?|context-window|tier|min|reasoning-effort|compaction-threshold) / {copy=1}
  /^\(def agent-(in-child|optimization-profile|attachment-marker|attachment-reserve|compaction-disabled-models|compaction-token-target) / {print; next}
  copy {print}
' "$root/lib/assistant.lxs" > policy.lxs
test "$("${runner[@]}" eval '(compile-file "policy.lxs")')" = '"policy.lxc"'
test "$("${runner[@]}" eval '(do (load "policy.lxc") (list (car (function-info agent-reasoning-effort)) (car (function-info agent-compaction-threshold))))')" = '(native native)'
cat > contract.lxs <<'LAXIS'
(list (agent-reasoning-effort "gpt-6.2-sol" false)
      (agent-reasoning-effort "gpt-6.2-sol" true)
      (agent-reasoning-effort "gpt-6.2-astra" false)
      (agent-reasoning-effort "gpt-6-luna" false)
      (agent-reasoning-effort "unknown" false)
      (agent-compaction-threshold "gpt-6.2-sol" false)
      (agent-compaction-threshold "gpt-6.2-sol" true)
      (do (set agent-optimization-profile "quality") (agent-reasoning-effort "gpt-6.2-sol" false))
      (do (set agent-in-child true) (agent-compaction-threshold "gpt-6.2-sol" false))
      (do (set agent-in-child false) (set agent-compaction-disabled-models '("gpt-6.2-sol"))
          (agent-compaction-threshold "gpt-6.2-sol" false))
      (do (set agent-compaction-token-target 999999) (agent-compaction-threshold "gpt-6.2-astra" false)))
LAXIS
original=$("${runner[@]}" eval '(do (load "policy.lxs") (load "contract.lxs"))')
native=$("${runner[@]}" eval '(do (load "policy.lxc") (load "contract.lxs"))')
[[ "$native" == "$original" && "$native" == '("medium" "low" "high" "low" "" 96000 0 "high" 0 0 787500)' ]] ||
    { printf 'Interpreter: %s\nNative: %s\n' "$original" "$native" >&2; exit 1; }
printf 'PASS: original Assistant reasoning and compaction policy match their live state and model inputs\n'
