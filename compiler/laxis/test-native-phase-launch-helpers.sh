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
    # This fixture uses the ordinary launch profile, not a feature-specific seed.
    cat <<'LXS'
(defn launch-project-compile-only? () false)
(defn launch-project-named-native-run? () false)
(defn launch-condition-selected-run? () false)
(defn launch-stock-project-module-set? () false)
LXS
    sed -n '/^(defn launch-helper-name?/,/^(defn launch-dispatch/{ /^(defn launch-dispatch/!p; }' "$root/build-native-workspace-seed-assembly.sh"
    cat <<'LXS'
(defn check (mode)
  (let ((forms (read (text+ "(" (read-text-file "interpreter.lxs") "\n)"))))
    (let ((defs (filter (fn (form) (if (arm64-source-head? form 'defn)
                            (if (text-prefix? mode "special-") (eq? (at form 1) '%li-compiler-syntax=?)
                                (arm64-control-name-member? (at form 1) '(%li-object-of? %li-find-cell laxis-interpreter-inspect-frame %li-compiler-syntax=?))) false)) forms)))
      (let ((bindings (if (if (eq? mode "no-capability") true (eq? mode "special-no-capability")) nil '(("%studio-workspace-capability" 12))))
            (allowed (if (if (eq? mode "no-allowlist") true (eq? mode "special-no-allowlist")) nil '(%li-object-of? %li-find-cell %li-compiler-syntax=?))))
        (list true (at (launch-helpers-with-private defs bindings nil allowed) 1))))))
(defn reject-arbitrary (ignored)
  (list true (at (launch-helpers-with-private
    '((defn %li-arbitrary=? () true)) '(("%studio-workspace-capability" 12)) nil '(%li-arbitrary=?)) 1)))
LXS
} > "$w/compiler.lxs"
cd "$w"
"$bootstrap" call-task compiler.lxs check allowed > linked.S
grep -Fq '.Llinked_boxed_2:' linked.S
grep -Fq 'bl .Llinked_boxed_2' linked.S
grep -Fq 'bl .Llinked_boxed_3' linked.S
grep -Fq '.Llinked_boxed_5:' linked.S
for mode in no-capability no-allowlist special-no-capability special-no-allowlist; do
    if "$bootstrap" call-task compiler.lxs check "$mode" > rejected 2>&1; then
        echo "Unexpected private helper acceptance: $mode" >&2; exit 1
    fi
    grep -Fq 'Invalid or reserved native launch function name' rejected
done
if "$bootstrap" call-task compiler.lxs reject-arbitrary '' > rejected 2>&1; then
    echo 'Unexpected acceptance of arbitrary private helper punctuation' >&2; exit 1
fi
grep -Fq 'Invalid or reserved native launch function name' rejected
echo 'PASS: production launch planner links an allowlisted real interpreter call chain only with Studio capability'
