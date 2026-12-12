#!/usr/bin/env bash
set -euo pipefail
if (( $# != 1 )); then echo "Usage: $0 LAXIS_BOOTSTRAP" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cp "$root/../../interpreter/laxis-interpreter.lxs" "$w/interpreter.lxs"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
        standalone-reader-backend closed-source-units closed-callbacks closed-startup closed-boxed-startup; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    sed -n '/^(defn launch-helper-name?/,/^(defn launch-dispatch/{ /^(defn launch-dispatch/!p; }' "$root/build-native-workspace-seed-assembly.sh"
    cat <<'LXS'
(defn check (mode)
  (let ((forms (read (text+ "(" (read-text-file "interpreter.lxs") "\n)"))))
    (let ((defs (filter (fn (form) (if (arm64-source-head? form 'defn)
                            (arm64-control-name-member? (at form 1) '(%li-object-of? %li-find-cell laxis-interpreter-inspect-frame)) false)) forms)))
      (let ((bindings (if (eq? mode "no-capability") nil '(("%studio-workspace-capability" 12))))
            (allowed (if (eq? mode "no-allowlist") nil '(%li-object-of? %li-find-cell))))
        (list true (at (launch-helpers-with-private defs bindings nil allowed) 1))))))
LXS
} > "$w/compiler.lxs"
cd "$w"
"$bootstrap" call-task compiler.lxs check allowed > linked.S
grep -Fq '.Llinked_boxed_2:' linked.S
grep -Fq 'bl .Llinked_boxed_2' linked.S
grep -Fq 'bl .Llinked_boxed_3' linked.S
for mode in no-capability no-allowlist; do
    if "$bootstrap" call-task compiler.lxs check "$mode" > rejected 2>&1; then
        echo "Unexpected private helper acceptance: $mode" >&2; exit 1
    fi
    grep -Fq 'Invalid or reserved native launch function name' rejected
done
echo 'PASS: production launch planner links an allowlisted real interpreter call chain only with Studio capability'
