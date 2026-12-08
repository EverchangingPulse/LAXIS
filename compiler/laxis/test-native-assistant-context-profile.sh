#!/usr/bin/env bash
# Exact stock definitions, local data only. No gateway or account is used.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
root=$(cd "$(dirname "$0")/../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
for n in agent-recovery-active agent-context-model agent-attachment-marker agent-context-items \
    ag-member? agent-context-reusable? agent-profile-valid?; do
    awk -v name="$n" '
        take && /^[(]def(n|macro|class|generic)? / {exit}
        index($0,"(def " name " ")==1 || index($0,"(defn " name " ")==1 {take=1}
        take {print} END {if(!take) exit 1}' "$root/lib/assistant.lxs" >> context.lxs
done
if [[ -n "${CONTEXT_PROFILE_IMAGE:-}" ]];then
    cp "$CONTEXT_PROFILE_IMAGE" context.lxc
else
    test "$("$@" eval '(compile-file "context.lxs")')" = '"context.lxc"'
fi
cat > checks.lxs <<'LAXIS'
(assert-equal 'native (car (function-info agent-context-reusable?)))
(assert-equal 'native (car (function-info agent-profile-valid?)))
(assert-equal false (agent-context-reusable? "selected"))
(set agent-recovery-active true)
(set agent-context-model "selected")
(set agent-context-items '("an earlier request"))
(assert-equal true (agent-context-reusable? "selected"))
(assert-equal false (agent-context-reusable? "other"))
(set agent-attachment-marker "new attachment")
(assert-equal false (agent-context-reusable? "selected"))
(assert-equal true (agent-profile-valid? "quality"))
(assert-equal false (agent-profile-valid? "other"))
'context-profile-pass
LAXIS
test "$("$@" eval '(do (load "context.lxc") (load "checks.lxs"))')" = context-profile-pass
echo 'PASS: native Assistant context and profile checks match the stock behavior'
