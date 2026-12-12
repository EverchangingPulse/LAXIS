#!/usr/bin/env bash
# Compile and execute the native test prelude without an interpreter on target.
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
llvm=$(realpath -- "$2")
qemu=$(realpath -- "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
cat > assertions.lxs <<'LXS'
(defn compiled-tests ()
    (assert-equal 0 (clock-ms))
    (assert-equal 'ready (print 'ready))
    (assert-equal 1 (on-event 'test-event (fn (value) value)))
    (assert-equal (list 'event) (emit-event 'test-event 'event))
    (assert-equal (list 'one (cons 'two 'three)) (list 'one (cons 'two 'three)))
    (assert-equal 42 (+ 20 22))
    (assert-equal 1 (after-ms 2 (fn (due) (assert-equal 2 due))))
    (assert-equal 1 (advance-time-ms 2))
    (assert-equal 2 (clock-ms)))
(defn assertion-details ()
    (try (assert-equal (cons 'one 'two) (cons 'one 'three))
        (catch :assertion-error problem
            (list (condition-type problem) (ex-message problem) (ex-data problem)))))
(defn unhandled-assertion () (print 7) (assert-equal 7 11))
(defn numeric-kind-mismatch ()
    (try (assert-equal 1 1.0)
        (catch :assertion-error problem (ex-data problem))))
LXS
# The offline boxed catalogue links preceding definitions in the same unit.
cat "$root/android-runtime/native_test.lxs" assertions.lxs > test_program.lxs
"$root/build-closed-source-assembly.sh" --boxed-entries \
    test_program.lxs:assert-equal,test_program.lxs:print,test_program.lxs:compiled-tests,test_program.lxs:assertion-details,test_program.lxs:numeric-kind-mismatch,test_program.lxs:native-test-run,test_program.lxs:unhandled-assertion \
    "$bootstrap" program.S test_program.lxs
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined \
    -I"$root/android-runtime" "$root/tests-android-native-assertions.c" program.S \
    "$root"/android-runtime/{native-test-session.c,timer-clock.c,timer-clock-policy-generated.S,timer-queue.c,timer-queue-generated.S,timer-session.c,event-registry.c,event-registry-generated.S,native-callables.c,native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S,runtime-bindings-transport.c} \
    "$root/standalone-runtime/value-arena.S" "$root/standalone-proof/bionic-test-tls.S" -lm -o test-assertions
timeout 15 "$qemu" ./test-assertions
