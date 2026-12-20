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
# The same interpreter body is reachable from both private workers. Earlier
# entries are native lowering targets for the definitions that follow.
for worker in studio_macro_worker studio_runtime_worker; do
    awk '
        { for (i = 1; i <= NF; i++) {
            if ($i == "%li-phase-located-sequence") located = ++n
            if ($i == "%li-phase-run") run = ++n
            if ($i == "%li-define-phase-module-located") module = ++n
            if ($i == "%li-define-phase-module") wrapper = ++n
        }}
        END { exit !(located && run && module && wrapper && located < run && module < wrapper) }
    ' "$root/android-runtime/$worker.lxd"
done
echo 'PASS: both native phase worker catalogues include the located helpers'
cat >> compiler.lxs <<'LXS'
(defn check-debug-definition-capture (path)
    (let ((forms (read (text+ "(" (read-text-file path) ")")))
          (roots '(("%studio-workspace-capability" 12) ("studio-debug-origin" 11)
                   ("studio-debug-session" 11) ("%studio-interpreter-clock-capability" 12)
                   ("project" 11) ("active" 11) ("buffer" 11)))
          (targets '((studio-debug-body-ranges-valid? 3 0 nil)
                     (studio-debug-definition-in-span 4 1 nil)
                     (studio-debug-step-capture 2 3 nil)
                     (studio-debug-failure-location 1 5 nil)
                     (studio-debug-current-direct 0 6 nil)
                     (studio-debug-source-current? 1 7 nil)
                     (studio-debug-source-range-valid? 2 8 nil)
                     (studio-debug-current-source-range 0 9 nil)
                     (studio-debug-source-range-line 2 10 nil)
                     (studio-debug-do-span-node 4 12 nil)
                     (studio-debug-do-span-tree 3 13 nil)
                     (studio-debug-do-tree-site 2 14 nil))))
        (let ((range-check (car (filter (fn (f) (eq? (at f 1) 'studio-debug-body-ranges-valid?)) forms)))
              (in-span (car (filter (fn (f) (eq? (at f 1) 'studio-debug-definition-in-span)) forms)))
              (capture (car (filter (fn (f) (eq? (at f 1) 'studio-debug-definition-capture)) forms)))
              (step-capture (car (filter (fn (f) (eq? (at f 1) 'studio-debug-step-capture)) forms)))
              (step (car (filter (fn (f) (eq? (at f 1) 'studio-debug-step-form)) forms))))
            (list true (text+
                (arm64-boxed-linked-entry-with-state range-check 0 nil roots)
                (arm64-boxed-linked-entry-with-state in-span 1 targets roots)
                (arm64-boxed-linked-entry-with-state capture 2 targets roots)
                (arm64-boxed-linked-entry-with-state step-capture 3 targets roots)
                (arm64-boxed-linked-entry-with-state step 4 targets roots)
                (apply text+ (map (fn (row)
                    (let ((form (car (filter (fn (f) (eq? (at f 1) (car row))) forms))))
                        (arm64-boxed-linked-entry-with-state form (at row 1) targets roots)))
                    '((studio-debug-current-direct 6) (studio-debug-source-current? 7)
                      (studio-debug-source-range-valid? 8) (studio-debug-current-source-range 9)
                      (studio-debug-source-range-line 10) (studio-debug-current-source-line 11)
                      (studio-debug-do-span-node 12) (studio-debug-do-span-tree 13)
                      (studio-debug-do-tree-site 14)))))))))
LXS
"$bootstrap" call-task "$w/compiler.lxs" check-debug-definition-capture \
    "$root/android-runtime/studio_runtime_debug.lxs" > debug-capture.S
grep -Fq 'bl laxis_reader_native_source_forms' debug-capture.S
grep -Fq 'bl laxis_reader_native_structural_spans' debug-capture.S
grep -Fq 'laxis_circular_descriptor_debug_direct_control' debug-capture.S
grep -Fq 'laxis_circular_descriptor_console_eval' debug-capture.S
grep -Fq '.Llinked_boxed_9:' debug-capture.S
grep -Fq '.Llinked_boxed_10:' debug-capture.S
grep -Fq '.Llinked_boxed_11:' debug-capture.S
grep -Fq '.Llinked_boxed_12:' debug-capture.S
grep -Eq 'bl laxis_reader_(native_text_line_count|lines_native_count)' debug-capture.S
echo 'PASS: Debug capture, guarded range and stock fallback lower to native entry points'

cat "$root/android-runtime/studio_boxed_run_source.lxs" \
    "$root/tests/studio-class-run-scoped-unit.lxs" > "$w/class-run-scoped.lxs"
"$bootstrap" run "$w/class-run-scoped.lxs"
