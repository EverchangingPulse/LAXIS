#!/usr/bin/env bash
set -euo pipefail
if (( $# != 1 )); then echo "Usage: $0 LAXIS_BOOTSTRAP" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cp "$root/../../interpreter/laxis-interpreter.lxs" "$w/interpreter.lxs"
cp "$managed/arm64-closed-class-module.lxs" "$w/class-module.lxs"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
        standalone-reader-backend closed-source-units closed-callbacks closed-startup closed-boxed-startup; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    # This fixture uses the ordinary launch profile, not a feature-specific seed.
    cat <<'LXS'
(defn launch-project-compile-only? () false)
(defn launch-project-linked-build? () false)
(defn launch-project-named-native-run? () false)
(defn launch-condition-selected-run? () false)
(defn launch-stock-project-module-set? () false)
LXS
    sed -n '/^(defn launch-helper-name?/,/^(defn launch-dispatch/{ /^(defn launch-dispatch/!p; }' "$root/build-native-workspace-seed-assembly.sh"
    # Check the class sub-group against the actual source before emitting a seed.
    sed -n '/^(defn launch-boxed-selection-group /,/^(defn launch-condition-selected-helpers /{ /^(defn launch-condition-selected-helpers /!p; }' "$root/build-native-workspace-seed-assembly.sh"
    cat <<'LXS'
(defn launch-boxed-selection-names () nil)
(defn launch-joint-call-task? () false)
(defn verify-class-helper-registration (ignored)
    (let ((forms (read (text+ "(" (read-text-file "class-module.lxs") "\n)")))
          (registered (filter (fn (name) (text-prefix? (text+ name) "arm64-class-module-"))
              (launch-boxed-selection-group))))
        (let ((expected (map (fn (form) (at form 1))
                  (filter (fn (form)
                      (if (arm64-source-head? form 'defn)
                          (not (arm64-control-name-member? (at form 1)
                              '(arm64-class-module-assembly arm64-class-module-binary?)))
                          false))
                      forms))))
            (assert-equal (length expected) (length registered))
            (for/list ((name expected))
                (arm64-require (arm64-control-name-member? name registered)
                    (text+ "Missing class helper in native launch group: " name)))))
    (list true "PASS: native launch group agrees with closed class compiler sources"))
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
(defn check-operand-lowering (ignored)
    (let ((forms (filter (fn (form) (arm64-source-head? form 'defn))
                    (read (text+ "(" (read-text-file "interpreter.lxs") "\n)"))))
          (bindings '(("%studio-workspace-capability" 12)))
          (targets (append '((%li-rooted-values 5 64 nil) (%li-rooted-call 4 65 nil)
                      (laxis-interpreter-eval 2 66 nil)
                      (%li-deliver-call 4 71 nil) (%li-phase-space 1 69 nil)) (list (list '%li-map-entry 1 67 (fn () 770))))))
        (list true
            (text+ (arm64-boxed-linked-entry-with-state
                       (arm64-boxed-entry-definition forms "%li-rooted-values" nil) 64 targets bindings)
                   (arm64-boxed-linked-entry-with-state
                       (arm64-boxed-entry-definition forms "%li-rooted-call" nil) 65 targets bindings)
                   (arm64-boxed-linked-entry-with-state
                       (arm64-boxed-entry-definition forms "laxis-interpreter-with-root-scopes" nil) 70 targets bindings)))))
LXS
} > "$w/compiler.lxs"
cd "$w"
"$bootstrap" call-task compiler.lxs verify-class-helper-registration ""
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

"$bootstrap" call-task compiler.lxs check-operand-lowering '' > rooted.S
grep -Fq 'bl .Llinked_boxed_64' rooted.S
grep -Fq 'bl .Llinked_boxed_71' rooted.S
grep -Fq 'b .Llinked_boxed_65_body0_cleanup' rooted.S
echo 'PASS: actual interpreter root-scope helpers lower to ARM64 with cleanup'
