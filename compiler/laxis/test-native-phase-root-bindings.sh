#!/usr/bin/env bash
# Verify private names in the compile-only worker's build-owned root table.
set -euo pipefail
if [[ ${1:-} == --retained-heap-dispatch-unit ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --retained-heap-dispatch-unit BOOTSTRAP NDK_CLANG QEMU" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    {
        for name in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
            cat -- "$root/integrated/managed/arm64-$name.lxs"; printf '\n'
        done
        cat -- "$root/integrated/managed/arm64-studio-retained-heap-dispatch.lxs" \
            "$root/tests/native-heap-retained-dispatch-emitter.lxs"
    } > "$work/compiler.lxs"
    "$2" call-task "$work/compiler.lxs" emit-dispatch-unit \
        "($(cat -- "$root/android-runtime/native_retained_console_heap_dispatch.lxs"))" \
        "($(cat -- "$root/tests/native-heap-retained-dispatch-unit.lxs"))" > "$work/unit.lxd"
    "$3" -x assembler -static -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
        "$work/unit.lxd" "$root/standalone-proof/bionic-test-tls.S" -o "$work/unit.lxc"
    "$4" "$work/unit.lxc"
    echo 'PASS: 10 ARM64 Heap dispatch cases, including exact call ABI and refused sessions'
    exit 0
fi
# Optional ARM64 fixture. The input assembly must be a rooted Console seed;
# link the output in place of that seed with its matching stock companions.
# Nothing emitted here is a supported runtime entry point.
if [[ ${1:-} == --emit-retained-heap-probe || ${1:-} == --emit-retained-heap-explicit-probe ||
      ${1:-} == --run-retained-heap-probe ]]; then
    { (( $# == 3 )) || { (( $# == 4 )) && [[ $1 == --run-retained-heap-probe ]]; }; } || {
        echo "Usage: $0 --emit-retained-heap-{probe,explicit-probe} BOOTSTRAP SEED_ASSEMBLY_OR_DASH" >&2
        echo "       $0 --run-retained-heap-probe BOOTSTRAP STUDIO_PROBE_CLI [QEMU]" >&2
        exit 2
    }
    probe_root=$(cd -- "$(dirname -- "$0")" && pwd)
    probe_bootstrap=$(realpath -- "$2")
    probe_work=$(mktemp -d)
    trap 'rm -rf -- "$probe_work"' EXIT
    if [[ $1 != --run-retained-heap-probe ]]; then
        mode=pair
        if [[ $1 == --emit-retained-heap-explicit-probe ]]; then mode=explicit; fi
        managed="$probe_root/integrated/managed"
        {
            for name in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
                closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
                standalone-reader-backend closed-source-units closed-library-set closed-callbacks closed-startup \
                closed-boxed-startup boxed-gc-lowering boxed-gc-profile boxed-gc-root-plan; do
                cat -- "$managed/arm64-$name.lxs"; printf '\n'
            done
            cat -- "$probe_root/tests/native-heap-retained-console-emitter.lxs"
        } > "$probe_work/compiler.lxs"
        "$probe_bootstrap" call-task "$probe_work/compiler.lxs" emit-linked-heap-collect \
            "($(cat -- "$probe_root/android-runtime/native_heap_collect_rooted.lxs" \
                      "$probe_root/android-runtime/native_heap_collect_request.lxs" \
                      "$probe_root/tests/native-heap-retained-console-probe.lxs"))" "$mode" > "$probe_work/probe.lxd"
        "$probe_bootstrap" call-task "$probe_work/compiler.lxs" emit-retained-heap-probe-adapter '' > "$probe_work/adapter.lxd"
        awk '
            $0 == "laxis_worker_console_eval_rooted:" {
                print; print "    b laxis_test_retained_heap_probe";
                print ".Ltest_retained_heap_original:"; seen++; next;
            }
            { print }
            END { if (seen != 1) exit 7; }' "$3"
        cat -- "$probe_work/probe.lxd" "$probe_work/adapter.lxd"
    else
        runner=()
        if (( $# == 4 )); then runner+=("$(realpath -- "$4")"); fi
        mkdir -- "$probe_work/workspace"
        "${runner[@]}" "$(realpath -- "$3")" studio-request "$probe_work/workspace" \
            panel Console '' eval '(do (def heap-real-sample 41) heap-real-sample)' '' \
            eval '(+ heap-real-sample 1)' '' \
            > "$probe_work/reply.lxd" 2> "$probe_work/stderr.lxd"
        if [[ $(grep -cFx 'retained-heap-pass' "$probe_work/stderr.lxd") != 2 ]] ||
           [[ $(wc -l < "$probe_work/reply.lxd") != 3 ]]; then
            cat -- "$probe_work/stderr.lxd" >&2
            echo "Expected two completed Heap probes and three successful Console replies" >&2
            exit 1
        fi
        repo=$(cd -- "$probe_root/../.." && pwd)
        cat -- "$repo/lib/laxon.lxs" "$repo/scripts/linked-standalone-manifest.lxs" \
            "$probe_root/tests/native-heap-retained-console-reply.lxs" > "$probe_work/verify.lxs"
        for i in 1 2 3; do sed -n "${i}p" "$probe_work/reply.lxd" > "$probe_work/reply-$i.lxd"; done
        "$probe_bootstrap" call-task "$probe_work/verify.lxs" fixture-console-verify "$probe_work"/reply-{1,2,3}.lxd
    fi
    exit 0
fi
if (( $# != 1 )); then echo "Usage: $0 LAXIS_BOOTSTRAP" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
cp "$root/android-runtime/studio_boxed_selection_catalogue.lxd" boxed-selection.lxd
cp "$root/android-runtime/studio_runtime_worker.lxs" studio-runtime-worker.lxs
cp "$root/android-runtime/native_console_window_calls.lxs" native-console-window-calls.lxs
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
        standalone-reader-backend closed-source-units closed-callbacks closed-startup closed-boxed-startup; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    cat "$root/android-runtime/arm64_worker_platform.lxs"
    builder="$root/build-native-workspace-seed-assembly.sh"
    sed -n '/^(defn launch-rewrite-exact/,/^(defn launch-joint-run-route/{ /^(defn launch-joint-run-route/!p; }' "$builder"
    sed -n '/^(defn launch-worker-console-rooted-window/,/^(defn launch-worker-runtime/{ /^(defn launch-worker-runtime/!p; }' "$builder"
    cat <<'LXS'
(defn check-retained-window-wrapper (ignored)
    (let ((forms (read (text+ "(" (read-text-file "native-console-window-calls.lxs") "\n)"))))
        (let ((selected (arm64-boxed-entry-definition (launch-worker-console-rooted-window forms)
                            "console_window_eval_original" nil)))
            (assert-equal
                '(let ((guard (console_window_root_cell child published)))
                    (if (< guard 0) guard
                        (let ((arena (circular_session_arena child)))
                            (worker_console_eval_rooted_session child published
                                (cc_field arena (circular_session_words arena) published 2)
                                source))))
                (at selected 4))
            (list true "PASS: Window passes the validated root wrapper separately from its evaluator list"))))

(defn check-retained-console-gateway (mode)
    (let ((forms (read (text+ "(" (read-text-file "studio-runtime-worker.lxs") "\n)")))
          (capability '("%studio-retained-heap-root-scope-capability" 12)))
        (if (eq? mode "ordinary")
            (list true (arm64-worker-platform-assembly false))
            (list true
                (text+ (arm64-worker-platform-assembly true)
                    (arm64-boxed-linked-entry-with-state
                        (arm64-boxed-entry-definition forms "studio-runtime-eval-rooted-session" nil)
                        71 '((laxis-interpreter-with-root-scopes 3 72 nil)
                             (studio-runtime-eval-session 2 73 nil))
                        (if (eq? mode "enabled")
                            (list '("%studio-workspace-capability" 12) capability)
                            '(("%studio-workspace-capability" 12)))))))))
(defn check-retained-root-emitter-catalogue (ignored)
    (let ((names (read (read-text-file "boxed-selection.lxd"))))
        (arm64-require (arm64-control-name-member? 'arm64-boxed-retained-root-operation names)
            "Studio's embedded compiler is missing retained-root operation selection")
        (arm64-require (arm64-control-name-member? 'arm64-boxed-retained-root-call names)
            "Studio's embedded compiler is missing retained-root call emission")
        (list true "PASS: Studio's embedded compiler catalogues both retained-root helpers")))
(defn check (mode)
    (let ((capability '("%studio-workspace-capability" 12))
          (private '("%li-frame-class" 11)))
        (let ((roots (cond
                  ((eq? mode "absent") (list capability))
                  ((eq? mode "uncommitted") (list capability '("%li-frame-class" 1)))
                  ((eq? mode "no-capability") (list private))
                  (else (list capability private)))))
            (list true (arm64-boxed-linked-entry-with-state
                '(defn phase-private-root () %li-frame-class) 0 nil roots)))))
LXS
    cat "$root/test-native-heap-root-scope-lowering.lxs"
} > compiler.lxs
"$bootstrap" call-task "$w/compiler.lxs" check-retained-root-emitter-catalogue ''
"$bootstrap" call-task "$w/compiler.lxs" check allowed > linked.S
grep -Fq 'bl laxis_native_committed_read' linked.S
for mode in absent uncommitted no-capability; do
    if "$bootstrap" call-task "$w/compiler.lxs" check "$mode" > rejected 2>&1; then
        echo "Unexpected acceptance of a private name: $mode" >&2
        exit 1
    fi
    grep -Fq 'Invalid boxed startup binding name: %li-frame-class' rejected
done
echo 'PASS: native phase root read requires an exact committed binding and Studio capability'

"$bootstrap" call-task "$w/compiler.lxs" heap-root-scope-unit allowed > linked.S
for op in begin add end; do
    grep -Fq "bl laxis_reader_worker_console_heap_roots_boxed_$op" linked.S
done
grep -Fq 'bl laxis_reader_worker_console_heap_roots_admit' linked.S
reject_root_scope() {
    if "$bootstrap" call-task "$w/compiler.lxs" heap-root-scope-unit "$1" > rejected 2>&1; then
        echo "Unexpected acceptance of a private root scope form: $1" >&2; exit 1
    fi
    grep -Fq "$2" rejected
}
reject_root_scope no-capability 'Root scope requires the private retained Console profile'
reject_root_scope wrong-capability 'Root scope requires the private retained Console profile'
reject_root_scope wrong-arity 'Wrong retained root scope arity'
reject_root_scope shadowed 'Retained root scope operation is shadowed'
reject_root_scope bare 'Invalid boxed startup binding name: %studio-retained-root-begin'
echo 'PASS: native retained root calls require the private profile, exact arity and unshadowed operator'

"$bootstrap" call-task "$w/compiler.lxs" heap-root-scope-guarded-unit '' > guarded.S
grep -Fq 'b .Llinked_boxed_3_body0_cleanup' guarded.S
grep -Fq 'bl laxis_reader_worker_console_heap_roots_boxed_end' guarded.S
echo 'PASS: guarded root publication emits an error edge and native scope cleanup'

# Reproduce the old seed failure in this small plan check, not in a full build.
sed -i '/^  arm64-boxed-retained-root-operation$/d' boxed-selection.lxd
if "$bootstrap" call-task "$w/compiler.lxs" check-retained-root-emitter-catalogue '' > rejected 2>&1; then
    echo 'Unexpected acceptance of an incomplete embedded compiler catalogue' >&2; exit 1
fi
grep -Fq "Studio's embedded compiler is missing retained-root operation selection" rejected

"$bootstrap" call-task "$w/compiler.lxs" check-retained-console-gateway ordinary > ordinary.S
"$bootstrap" call-task "$w/compiler.lxs" check-retained-console-gateway enabled > enabled.S
grep -Fq 'bl laxis_aot_studio_console_eval' ordinary.S
! grep -Fq 'laxis_aot_studio_retained_console_eval' ordinary.S
grep -Fq 'bl laxis_aot_studio_retained_console_eval' enabled.S
grep -Fq 'laxis_worker_console_eval_rooted:' enabled.S
grep -Fq 'mov x2, #3' enabled.S
"$bootstrap" call-task "$w/compiler.lxs" check-retained-window-wrapper ''
for op in admit boxed_begin boxed_add boxed_end; do
    grep -Fq "bl laxis_reader_worker_console_heap_roots_$op" enabled.S
done
if "$bootstrap" call-task "$w/compiler.lxs" check-retained-console-gateway denied > rejected 2>&1; then
    echo 'Unexpected native Console gateway acceptance without build capability' >&2; exit 1
fi
grep -Fq 'Root scope requires the private retained Console profile' rejected
echo 'PASS: only the explicit retained Console profile enters the native root gateway'

cat "$root/../../interpreter/laxis-interpreter.lxs" \
    "$root/android-runtime/studio_retained_heap_input.lxs" \
    "$root/tests/native-heap-retained-input-unit.lxs" > retained-input.lxs
"$bootstrap" call-task "$w/retained-input.lxs" check-studio-retained-heap-input ''
