#!/usr/bin/env bash
set -euo pipefail
if (( $# != 1 )); then echo "Usage: $0 LAXIS_BOOTSTRAP" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
        standalone-reader-backend closed-source-units closed-callbacks closed-startup closed-boxed-startup; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    cat <<'LXS'
(defn check (mode)
    (let ((roots (if (eq? mode "allowed") '(("%studio-workspace-capability" 12)) nil)))
        (list true (arm64-boxed-linked-entry-with-state
            '(defn source-reader-entry (source) (studio-source-forms source)) 0 nil roots))))
LXS
} > compiler.lxs
"$bootstrap" call-task "$w/compiler.lxs" check allowed > linked.S
grep -Fq 'bl laxis_reader_native_source_forms' linked.S
if "$bootstrap" call-task "$w/compiler.lxs" check denied > rejected 2>&1; then
    echo 'Source materializer unexpectedly allowed outside Studio profile' >&2
    exit 1
fi
grep -Fq 'Workspace I/O requires the Studio launch profile' rejected
echo 'PASS: native source materializer lowers under the Studio capability only'
cat >> compiler.lxs <<'LXS'
(defn check-module-ranges (path)
    (let ((forms (read (text+ "(" (read-text-file path) ")"))))
        (let ((selected (filter (fn (form) (eq? (at form 1) 'studio-macro-module-ranges)) forms)))
            (list true (arm64-boxed-linked-entry-with-state
                (car selected) 0 nil '(("%studio-workspace-capability" 12)))))))
LXS
"$bootstrap" call-task "$w/compiler.lxs" check-module-ranges \
    "$root/android-runtime/studio_macro_inspect.lxs" > nested.S
test "$(grep -Fc 'bl laxis_reader_native_structural_spans' nested.S)" -eq 2
cat "$root/android-runtime/studio_macro_inspect.lxs" \
    "$root/tests/studio-macro-module-ranges.lxs" > "$w/nested.lxs"
"$bootstrap" call-task "$w/nested.lxs" verify-studio-macro-module-ranges no
