#!/usr/bin/env bash
set -euo pipefail
mode=stock
if [[ ${1:-} == --owned-virtual ]]; then mode=virtual; shift
elif [[ ${1:-} == --live-owned-services ]]; then mode=live; shift
elif [[ ${1:-} == --owned-event-roots ]]; then mode=event-roots; shift
elif [[ ${1:-} == --owned-timer-safepoint ]]; then mode=timer-safepoint; shift; fi
if (( $# != 3 )); then echo "Usage: $0 [--owned-virtual | --live-owned-services | --owned-event-roots | --owned-timer-safepoint] LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
llvm=$(realpath -- "$2")
qemu=$(realpath -- "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
if [[ $mode == timer-safepoint ]]; then
    bash "$root/build-native-timer-queue-assembly.sh" --owned-virtual-safepoint "$bootstrap" timers.S
    bash "$root/build-native-timer-queue-assembly.sh" --owned-virtual-safepoint-fixture "$bootstrap" entry.S
    bash "$root/build-closed-source-assembly.sh" --boxed-app-session "$bootstrap" callbacks.S \
        "$root/tests/native-owned-virtual-timer-callbacks.lxs"
    "$llvm/aarch64-linux-android26-clang" -static -Wl,--no-undefined \
        timers.S entry.S callbacks.S \
        "$root"/android-runtime/{native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S} \
        "$root/standalone-runtime/value-arena.S" "$root/standalone-proof/bionic-test-tls.S" \
        -lm -o timer-safepoint
    timeout 20 "$qemu" ./timer-safepoint
    echo "PASS: ARM64 one-shot row is absent during the callback and ticking clears after dispatch"
    exit 0
fi
if [[ $mode == event-roots ]]; then
    cat "$root"/integrated/managed/arm64-*.lxs         "$root/tests/native-owned-event-emit.lxs" > compiler.lxs

    # Reuse the stock event fixture adapters without changing its original entry.
    sed -e 's/(< entry 10)/(< entry 11)/' \
        -e 's/(defn owned_event_apply (/(defn event_test_apply_original (/' \
        -e 's/(defn test ()/(defn event_test_existing ()/' \
        "$root/tests/native-owned-event-owner.lxs" > event-base.lxs

    sources="($(cat         "$root/android-runtime/event_registry.lxs"         "$root/android-runtime/native_timer_event_layout.lxs"         "$root/android-runtime/native_owned_event.lxs"         "$root/tests/native-owned-event-roots.lxs"         event-base.lxs \
        "$root/tests/native-owned-event-roots-fixture.lxs"))"

    "$bootstrap" call-task compiler.lxs emit "$sources" > event-roots.S
    printf '%s
' '.text' '.global main' '.set main,laxis_reader_test' >> event-roots.S
    test -s event-roots.S

    "$llvm/aarch64-linux-android26-clang"         -Wall -Wextra -Werror -static -Wl,--no-undefined         event-roots.S         "$root/standalone-runtime/value-arena.S"         "$root/android-runtime/native-callable-slots.S"         "$root/standalone-proof/bionic-test-tls.S"         -o event-roots-test

    timeout 20 "$qemu" ./event-roots-test
    echo "PASS: ARM64 event-root callback rejection and event enumeration"
    exit 0
fi
if [[ $mode == live ]]; then
    fixture="$root/tests/boxed-live-studio-services.lxs"
    cat "$root"/integrated/managed/arm64-*.lxs "$fixture" > compiler.lxs
    for profile in stock compatibility disposable shadow; do
        "$bootstrap" call-task compiler.lxs live-service-fixture "$profile" > "$profile.S"
    done
    test "$(grep -c 'bl laxis_reader_live_service_call' stock.S)" -eq 9
    test "$(grep -c 'bl laxis_reader_live_service_value' stock.S)" -eq 9
    for profile in compatibility disposable shadow; do
        ! grep -Fq 'bl laxis_reader_live_service_' "$profile.S"
    done
    status=0
    "$bootstrap" call-task compiler.lxs live-service-fixture wrong-arity > /dev/null 2> wrong-arity.log || status=$?
    test "$status" -ne 0
    grep -Fq 'arity' wrong-arity.log
    "$bootstrap" call-task compiler.lxs live-service-persistence-assembly > persistence.S
    "$bootstrap" call-task compiler.lxs emit-live-test "($(cat "$fixture"))" > entry.S
    "$bootstrap" call-task compiler.lxs emit-live-test-support "($(cat "$root"/native_circular_cons.lxs         "$root"/android-runtime/{native_circular_cons_calls,native_stack_trace,native_function_metadata}.lxs))" > support.S
    "$bootstrap" call-task compiler.lxs emit-owned-event-runtime "($(cat         "$root"/android-runtime/{event_registry,native_timer_event_layout,native_owned_event,native_owned_event_activation}.lxs))" > events.S
    bash "$root/build-native-timer-queue-assembly.sh" --live-owned-services-abi "$bootstrap" timers.S
    "$llvm/aarch64-linux-android26-clang" -static -Wl,--no-undefined         persistence.S entry.S support.S events.S timers.S         "$root"/android-runtime/{native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S}         "$root/standalone-runtime/value-arena.S" "$root/standalone-proof/bionic-test-tls.S"         -lm -o live-services
    timeout 20 "$qemu" ./live-services
    echo "PASS: ARM64 stock Studio calls share a live LAXIS timer/event owner across requests without the legacy attachment"
    exit
fi
if [[ $mode == virtual ]]; then
    bash "$root/build-native-timer-queue-assembly.sh" --owned-virtual "$bootstrap" timers.S
    bash "$root/build-native-timer-queue-assembly.sh" --owned-virtual-fixture "$bootstrap" entry.S
    bash "$root/build-closed-source-assembly.sh" --boxed-app-session "$bootstrap" callbacks.S \
        "$root/tests/native-owned-virtual-timer-callbacks.lxs"
    # The common boxed value/closure ABI is reused. No C timer, test probe,
    # clock, event registry, or Studio/standalone lifecycle is linked.
    "$llvm/aarch64-linux-android26-clang" -static -Wl,--no-undefined \
        timers.S entry.S callbacks.S \
        "$root"/android-runtime/{native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S} \
        "$root/standalone-runtime/value-arena.S" "$root/standalone-proof/bionic-test-tls.S" \
        -lm -o owned-virtual-timer
    timeout 15 "$qemu" ./owned-virtual-timer
    for clock_mode in mock real; do
        bash "$root/build-native-timer-queue-assembly.sh" "--owned-wall-clock-$clock_mode" "$bootstrap" "$clock_mode.S"
        "$llvm/aarch64-linux-android26-clang" -static -Wl,--no-undefined \
            "$clock_mode.S" "$root/standalone-proof/bionic-test-tls.S" -o "$clock_mode"
        timeout 15 "$qemu" "./$clock_mode"
    done
    echo "PASS: ARM64 owned clocks, virtual/wall scheduling, cancellation, reentry and isolation without C timer runtime"
    exit
fi
cat > timers.lxs <<'LXS'
(defn due-identity (due) due)
(defn due-fail (due) (car due))
(defn invalid-arity (due extra) extra)
(defn compiled-timers (handler)
    (let ((first (after-ms 3 handler)) (periodic (every-ms 2 handler)))
        (list first periodic (advance-time-ms 4) (clock-ms) (cancel-timer periodic)
            (run-for-ms 0))))
(defn compiled-events (topic handler second-handler value)
    (let ((first (on-event topic handler)) (second (on-event topic second-handler)))
        (list (emit-event topic value) (off-event first) (emit-event topic value)
            (off-event second) (emit-event topic value))))
(defn next-value (value) (+ value 1))
(defn timer-sequence (handler fail)
    (do (after-ms 2 handler)
        (if fail (car 42) nil)
        (advance-time-ms 2)
        (clock-ms)))
(defn indirect-test (handler other value)
    (list (handler (do (set handler other) value))
          (funcall handler value)
          (funcall (if true handler other) value)))
(defn indirect-fail (target handler)
    (funcall target (after-ms 2 handler)))
(defn indirect-zero (target) (funcall target))
(defn const-result () 93)
(defn make-handler (offset)
    (let ((bias (+ offset 2)))
        (fn (value) (+ value bias))))
(defn install-later (topic offset)
    (let ((handler (make-handler offset)))
        (list (after-ms 2 handler) (on-event topic handler))))
(defn install-shared (topic initial)
    (let ((total initial))
        (let ((timer (fn (due) (set total (+ total due))))
              (listener (fn (payload) (set total (+ total payload)))))
            (set total (+ total 1))
            (list (after-ms 2 timer) (on-event topic listener)))))
(defn nest-handler (seed)
    (fn () (fn (amount) (set seed (+ seed amount)))))
(defn capture-loop (n acc)
    (if (eq? n 0) acc (capture-loop (+ n -1) (cons (fn () n) acc))))
(defn session-callables ()
    (list after-ms every-ms cancel-timer clock-ms advance-time-ms run-for-ms
          on-event off-event emit-event))
(defn call-scheduler-aliases (topic handler payload)
    (let ((once after-ms) (repeat every-ms) (cancel cancel-timer) (clock clock-ms)
          (advance advance-time-ms) (wall run-for-ms) (on on-event) (off off-event)
          (emit emit-event))
        (let ((one (funcall once 2 handler)) (two (apply repeat (list 1 handler)))
              (subscription (funcall on topic handler)))
            (list (funcall clock) (funcall advance 2) (funcall clock)
                  (funcall cancel one) (funcall cancel two) (funcall wall 0)
                  (funcall emit topic payload) (funcall off subscription)
                  (funcall emit topic payload)))))
(defn clock-shadow (clock-ms) (funcall clock-ms))
LXS
"$root/build-closed-source-assembly.sh" --boxed-entries timers.lxs:due-identity,timers.lxs:due-fail,timers.lxs:invalid-arity,timers.lxs:compiled-timers,timers.lxs:compiled-events,timers.lxs:next-value,timers.lxs:timer-sequence,timers.lxs:indirect-test,timers.lxs:indirect-fail,timers.lxs:indirect-zero,timers.lxs:const-result,timers.lxs:make-handler,timers.lxs:install-later,timers.lxs:install-shared,timers.lxs:nest-handler,timers.lxs:capture-loop,timers.lxs:session-callables,timers.lxs:call-scheduler-aliases,timers.lxs:clock-shadow "$bootstrap" callbacks.S timers.lxs
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined \
    -I"$root/android-runtime" "$root/tests-android-native-timer-values.c" callbacks.S \
    "$root"/android-runtime/{timer-clock.c,timer-clock-policy-generated.S,timer-queue.c,timer-queue-generated.S,timer-session.c,event-registry.c,event-registry-generated.S,native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S} \
    "$root/standalone-runtime/value-arena.S" "$root/standalone-proof/bionic-test-tls.S" -lm -o timer-values-test
timeout 15 "$qemu" ./timer-values-test

# Module-only stage: this does not widen or replace the linked kind-25 ABI.
bash "$root/build-native-callables-assembly.sh" --sparse-fixture "$bootstrap" sparse.S
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -ffunction-sections \
    -Dcalloc=laxis_reader_studio_sparse_owner_allocate -Dfree=laxis_reader_studio_sparse_owner_release \
    -c "$root/android-runtime/studio-session-owner.c" -o sparse-owner-transport.o
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static \
    -Wl,--no-undefined -I"$root/android-runtime" -DLAXIS_SPARSE_QUEUE_FIXTURE -ffunction-sections \
    -Wl,--gc-sections "$root/tests-android-native-timer-values.c" sparse.S sparse-owner-transport.o \
    "$root/android-runtime/native-callable-slots.S" "$root/standalone-runtime/value-arena.S" \
    "$root/standalone-proof/bionic-test-tls.S" -o sparse-queue-test
timeout 90 "$qemu" ./sparse-queue-test
