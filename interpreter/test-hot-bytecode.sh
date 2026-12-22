#!/usr/bin/env bash
# Evaluate the guest interpreter itself, with no Studio or native compiler.
set -euo pipefail
if (( $# != 1 )); then echo "Usage: $0 LAXIS_BOOTSTRAP" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
root=$(cd -- "$(dirname -- "$0")" && pwd)
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cat "$root/laxis-interpreter.lxs" "$root/tests-hot-bytecode.lxs" > "$w/suite.lxs"
"$bootstrap" call-task "$w/suite.lxs" hot-checks ""
cat "$root/laxis-interpreter.lxs" "$root/../tests/interpreter-debug-operands.lxs" > "$w/debug-operands.lxs"
"$bootstrap" call-task "$w/debug-operands.lxs" check-debug-operand-pause ""
"$bootstrap" call-task "$w/debug-operands.lxs" check-debug-sibling-operands ""
"$bootstrap" call-task "$w/debug-operands.lxs" check-debug-selected-if-arm ""
"$bootstrap" call-task "$w/debug-operands.lxs" check-debug-exact-pending-procedure ""
cat "$root/laxis-interpreter.lxs" "$root/../tests/interpreter-debug-breakpoint-step-over.lxs" > "$w/debug-body-breakpoints.lxs"
"$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-breakpoint-step-over ""
"$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-nested-do-checkpoint ""
"$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-breakpoint-in-later-argument ""
"$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-first-body-breakpoint ""
"$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-ordinary-top-level-call ""
for position in first later; do
    "$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-verified-top-marked-operand "$position"
done
for kind in unrelated own compound; do
    "$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-verified-literal-leaf-with-marks "$kind"
done
"$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-selected-breakpoint nested
"$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-selected-breakpoint top
"$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-selected-cond-breakpoint nested
"$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-selected-cond-breakpoint top
for mode in top nested removed stop body; do
    "$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-let-breakpoint "$mode"
done
for mode in top nested stop; do
    "$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-if-predicate-breakpoint "$mode"
done
for mode in top nested stop malformed; do
    "$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-cond-predicate-breakpoint "$mode"
done
for mode in top nested operand removed stop; do
    "$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-do-later-breakpoint "$mode"
done
for mode in continue stop remove; do
    "$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-marked-top-operands "$mode"
done
for mode in def set stop remove setter; do
    "$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-marked-assignment "$mode"
done
"$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-assignment-contract ""
for mode in continue stop remove placeholder malformed; do
    "$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-map-callback "$mode"
done
"$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-map-zipped-callback ""
for mode in filter reduce reduce-no-initial stop filter-remove reduce-remove; do
    "$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-fold-callback "$mode"
done
"$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-reduce-empty-callback ""
for mode in protected handler raised-after-pause; do
    "$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-protected-resume "$mode"
done
for mode in marked unmark stop; do
    "$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-protected-nested "$mode"
done
"$bootstrap" call-task "$w/debug-body-breakpoints.lxs" check-debug-protected-finally-pause
for case in check-debug-protected-outside check-debug-protected-stop-failure; do
    "$bootstrap" call-task "$w/debug-body-breakpoints.lxs" "$case"
done
cat "$root/laxis-interpreter.lxs" "$root/../tests/interpreter-rooted-operands.lxs" > "$w/rooted.lxs"
"$bootstrap" call-task "$w/rooted.lxs" check-rooted-operands ""
cat "$root/laxis-interpreter.lxs" "$root/../tests/interpreter-rooted-lexical.lxs" > "$w/lexical.lxs"
"$bootstrap" call-task "$w/lexical.lxs" check-rooted-lexical ""
cat "$root/laxis-interpreter.lxs" "$root/../tests/interpreter-rooted-cleanup.lxs" > "$w/cleanup.lxs"
"$bootstrap" call-task "$w/cleanup.lxs" check-rooted-cleanup ""
cat "$root/laxis-interpreter.lxs" "$root/../tests/interpreter-rooted-map.lxs" > "$w/map.lxs"
"$bootstrap" call-task "$w/map.lxs" check-rooted-callback-map ""
cat "$root/laxis-interpreter.lxs" \
    "$root/../compiler/laxis/android-runtime/studio_runtime_output.lxs" \
    "$root/../compiler/laxis/android-runtime/studio_runtime_worker.lxs" \
    "$root/../tests/studio-debug-direct-worker.lxs" > "$w/debug-worker.lxs"
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-direct-worker ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-binding-source ""
"$bootstrap" call-task "$w/debug-worker.lxs" emit-studio-debug-native-source
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-native-freshness ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-native-handoff ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-native-handoff-nested ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-native-leaf-request ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-native-leaf-canonical-add ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-top-canonical-add ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-queued-canonical-add ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-native-leaf-handoff ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-native-warm-first-return ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-native-reply-receipt ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-native-reply-owner ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-native-transport-invoke ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-native-cache-across-calls ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-native-cache-rebind ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-compile-retry ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-trusted-step-route ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-trusted-continue-route ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-trusted-top-route ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-trusted-async-top ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-trusted-async-stop ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-compile-invalid-reply ""
"$bootstrap" call-task "$w/debug-worker.lxs" verify-studio-debug-six-slot-invoke-error-no-replay ""
cat "$w/debug-worker.lxs" \
    "$root/../compiler/laxis/android-runtime/studio_runtime_debug.lxs" \
    "$root/../tests/studio-debug-compile-only-route.lxs" > "$w/debug-compile-only-route.lxs"
"$bootstrap" call-task "$w/debug-compile-only-route.lxs" check-studio-debug-compile-only-route ""
cat "$w/debug-compile-only-route.lxs" \
    "$root/../compiler/laxis/android-runtime/studio_debug_compile_handoff.lxs" \
    "$root/../tests/studio-debug-compile-data-route.lxs" > "$w/debug-compile-data-route.lxs"
"$bootstrap" call-task "$w/debug-compile-data-route.lxs" check-studio-debug-compile-data-route ""
cat "$root/../compiler/laxis/android-runtime/studio_debug_proof_coordinator.lxs" \
    "$root/../tests/studio-debug-proof-coordinator.lxs" > "$w/debug-proof-coordinator.lxs"
"$bootstrap" call-task "$w/debug-proof-coordinator.lxs" verify-studio-debug-proof-coordinator
"$bootstrap" call-task "$w/debug-proof-coordinator.lxs" verify-studio-debug-proof-transfer
"$bootstrap" call-task "$w/debug-proof-coordinator.lxs" verify-studio-debug-proof-consumption
cat "$w/debug-worker.lxs" "$w/debug-proof-coordinator.lxs" \
    "$root/../compiler/laxis/android-runtime/studio_debug_verified_owner_route.lxs" \
    "$root/../tests/studio-debug-verified-owner-route.lxs" > "$w/debug-verified-owner-route.lxs"
"$bootstrap" call-task "$w/debug-verified-owner-route.lxs" verify-studio-debug-verified-owner-route
cat "$root/../compiler/laxis/android-runtime/studio_debug_compile_only_owner_route.lxs" \
    "$root/../tests/studio-debug-compile-owner-retry.lxs" > "$w/debug-compile-owner-retry.lxs"
"$bootstrap" call-task "$w/debug-compile-owner-retry.lxs" check-studio-debug-compile-owner-retry ""
cat "$root/../compiler/laxis/android-runtime/studio_runtime_debug.lxs" \
    "$root/../tests/studio-debug-direct-lifecycle.lxs" > "$w/debug-lifecycle.lxs"
"$bootstrap" call-task "$w/debug-lifecycle.lxs" verify-studio-debug-direct-lifecycle ""
"$bootstrap" call-task "$w/debug-lifecycle.lxs" verify-studio-debug-top-call-lifecycle ""
"$bootstrap" call-task "$w/debug-lifecycle.lxs" verify-studio-debug-live-step-inputs ""
"$bootstrap" call-task "$w/debug-lifecycle.lxs" verify-studio-debug-reset-retires-previous ""
"$bootstrap" call-task "$w/debug-lifecycle.lxs" verify-studio-debug-root-retirement ""
"$bootstrap" call-task "$w/debug-lifecycle.lxs" verify-studio-debug-step-refuses-stale-origin ""
"$bootstrap" call-task "$w/debug-lifecycle.lxs" verify-studio-debug-late-step-after-stop ""
"$bootstrap" call-task "$w/debug-lifecycle.lxs" verify-studio-debug-continue-forward-snapshot ""
"$bootstrap" call-task "$w/debug-lifecycle.lxs" verify-studio-debug-top-without-breakpoints ""
cat "$root/../compiler/laxis/android-runtime/studio_debug_breakpoint_store.lxs" \
    "$root/../compiler/laxis/android-runtime/studio_runtime_debug.lxs" \
    "$root/../tests/studio-debug-source-breakpoints.lxs" > "$w/debug-source-breakpoints.lxs"
"$bootstrap" call-task "$w/debug-source-breakpoints.lxs" verify-studio-debug-source-breakpoints ""
"$bootstrap" call-task "$w/debug-source-breakpoints.lxs" verify-studio-debug-source-breakpoint-request ""
"$bootstrap" call-task "$w/debug-source-breakpoints.lxs" verify-studio-debug-breakpoint-store ""
"$bootstrap" call-task "$w/debug-source-breakpoints.lxs" verify-studio-debug-gutter-scope ""
"$bootstrap" call-task "$w/debug-source-breakpoints.lxs" verify-studio-direct-body-breakpoint-placement ""
"$bootstrap" call-task "$w/debug-source-breakpoints.lxs" verify-studio-direct-step-breakpoint-policy ""


runtime="$root/../compiler/laxis"
{
    cat "$runtime/integrated/managed/arm64-require.lxs" "$w/debug-lifecycle.lxs"
    awk '/^[(]defn arm64-source-head[?] /,/^$/' \
        "$runtime/integrated/managed/arm64-closed-source-units.lxs"
    awk '/^[(]defn launch-rewrite-exact /,/^$/; /^[(]defn launch-debug-direct-routing /,/^$/' \
        "$runtime/build-native-workspace-seed-assembly.sh"
} > "$w/debug-dispatch.lxs"
"$bootstrap" call-task "$w/debug-dispatch.lxs" verify-studio-debug-step-dispatch ""
"$bootstrap" call-task "$w/debug-lifecycle.lxs" verify-studio-debug-definition-capture ""
"$bootstrap" call-task "$w/debug-lifecycle.lxs" verify-studio-debug-do-span-tree ""
