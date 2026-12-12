#!/usr/bin/env bash
# End-to-end test from ordinary source files to a linked ARM64 test command.
set -euo pipefail
profile=--boxed-test
if [[ ${1:-} == --owned-services ]]; then profile=--boxed-owned-test; shift; fi
if (( $# != 3 )); then echo "Usage: $0 [--owned-services] LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
llvm=$(realpath -- "$2")
qemu=$(realpath -- "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
mkdir -p project/src project/tests
cat > project/src/helpers.lxs <<'LXS'
(defn next (value) (+ value 1))
LXS
cat > project/tests/check.lxs <<'LXS'
(load "src/helpers.lxs")
(assert-equal 0 (clock-ms))
(print (next 41))
(assert-equal 1 (after-ms 2 (fn (due) (assert-equal 2 due))))
(assert-equal 1 (advance-time-ms 2))
(assert-equal 42 (next 41))
(assert-equal 1 (on-event 'test-topic (fn (payload) (+ payload (clock-ms)))))
(assert-equal '(42) (emit-event 'test-topic 40))
(assert-equal true (off-event 1))
(assert-equal nil (emit-event 'test-topic 40))
(assert-equal 0 (run-for-ms 1))
(assert-equal 3 (clock-ms))
(assert-equal 2 (let ((start every-ms)) (start 5 (fn (due) due))))
(assert-equal true (let ((stop cancel-timer)) (stop 2)))
LXS
cat > project/tests/numeric.lxs <<'LXS'
(load "src/helpers.lxs")
(defn literal-values () '(a b))
(defn typed-step ((value :i64)) :i64 (+ value 1))
(defn collect-values ((factor :i64))
    (let ((total 0))
        (let ((out (for/list ((x (do (set total 1) '(2 3 4))))
                     (set total (+ total x))
                     (* factor x))))
            (list out total))))
(defn count-loop (limit)
    (let ((count 0))
        (list (loop false (set count 99))
            (loop (< count limit) (set count (+ count 1)) count) count)))
(defn catch-loop ()
    (try (loop true (assert-equal 1 2))
        (catch :assertion-error problem (condition-type problem))))
(assert-equal 5 (typed-step 4))
(assert-equal (list unit 3 3) (count-loop 3))
(assert-equal ':assertion-error (catch-loop))
(assert-equal '( (4 6 8) 10) (collect-values 2))
(assert-equal true (eq? (literal-values) (literal-values)))
(assert-equal 0 (reduce + nil))
(assert-equal 4 (reduce + nil 4))
(assert-equal -2 (* 9223372036854775807 2))
(assert-equal 3.0 (* 2 1.5))
(assert-equal -36893488147419103232n (* -2 18446744073709551616n))
(assert-equal 340282366920938463463374607431768211456n (* -18446744073709551616n -18446744073709551616n))
(assert-equal 0n (* -18446744073709551616n 0))
LXS
cat > project/tests/bad-types.lxs <<'LXS'
(load "src/helpers.lxs")
(defn typed-step ((value :i64)) :i64 (+ value 1))
(typed-step false)
LXS
cat > project/tests/bad-return.lxs <<'LXS'
(load "src/helpers.lxs")
(defn typed-step ((value :i64)) :i64 false)
(typed-step 1)
LXS
cat > project/tests/failure.lxs <<'LXS'
(load "src/helpers.lxs")
(print (next 41))
(assert-equal 43 (next 41))
LXS
build() {
    "$root/build-closed-source-assembly.sh" "$profile" project "$bootstrap" program.S \
        project/src/helpers.lxs "$1"
    link_test
}
timer_sources=("$root"/android-runtime/{native-test-session.c,timer-clock.c,timer-clock-policy-generated.S,timer-queue.c,timer-queue-generated.S,timer-session.c,event-registry.c,event-registry-generated.S})
if [[ $profile == --boxed-owned-test ]]; then
    cat "$root"/integrated/managed/arm64-*.lxs > timer-compiler.lxs
    "$bootstrap" call-task "$w/timer-compiler.lxs" emit-owned-event-runtime \
        "($(cat "$root"/android-runtime/{event_registry,native_timer_event_layout,native_owned_event,native_owned_event_activation}.lxs))" > events.S
    bash "$root/build-native-timer-queue-assembly.sh" --live-owned-services-abi "$bootstrap" timers.S
    # Deliberately omit the legacy Test owner and C timer objects.
    timer_sources=(timers.S events.S)
fi
link_test() {
    "$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined \
        -I"$root/android-runtime" "$root/android-runtime/native-test-main.c" program.S \
        "${timer_sources[@]}" \
        "$root"/android-runtime/{native-callables.c,native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S,runtime-bindings-transport.c} \
        "$root/standalone-runtime/value-arena.S" "$root/standalone-proof/bionic-test-tls.S" -lm -o tests
}
build project/tests/check.lxs
test "$(timeout 15 "$qemu" ./tests)" = $'42\ntrue'
test "$(timeout 15 "$qemu" ./tests)" = $'42\ntrue'
build project/tests/numeric.lxs
test "$(timeout 15 "$qemu" ./tests)" = true
cp "$root/../../tests/native-timer-conditions.lxs" project/tests/timer-conditions.lxs
build project/tests/timer-conditions.lxs
test "$(timeout 15 "$qemu" ./tests)" = true
cp "$root/../../tests/native-bounded-queue.lxs" project/tests/bounded-queue.lxs
build project/tests/bounded-queue.lxs
test "$(timeout 15 "$qemu" ./tests)" = $'<bounded-queue 0>\n<bounded-queue 1>\ntrue'
test "$(timeout 15 "$qemu" ./tests)" = $'<bounded-queue 0>\n<bounded-queue 1>\ntrue'
echo 'PASS: boxed native FIFO wrap, type/fault precedence, and count formatting'
for invalid in bad-types bad-return; do
    build "project/tests/$invalid.lxs"
    code=0
    timeout 15 "$qemu" ./tests > test-output 2>&1 || code=$?
    test "$code" -eq 2
    grep -Fq 'Native test image failed (status -52)' test-output
done

# Use the shipped sample bytes, rather than a rewritten copy of the test.
cp "$root/../../android/app/src/main/assets/studio.lxs" studio.lxs
"$bootstrap" call-task "$root/android-runtime/studio_stock_test_source.lxs" extract src/native.lxs | head -c -1 > project/src/native.lxs
"$bootstrap" call-task "$root/android-runtime/studio_stock_test_source.lxs" extract tests/core.lxs | head -c -1 > project/tests/core.lxs
"$root/build-closed-source-assembly.sh" "$profile" project "$bootstrap" program.S \
    project/src/native.lxs project/tests/core.lxs
link_test
test "$(timeout 15 "$qemu" ./tests)" = true
echo 'PASS: unmodified bundled Studio core tests pass as a native ARM64 command'

build project/tests/failure.lxs
code=0
timeout 15 "$qemu" ./tests > test-output || code=$?
test "$code" -eq 1
test "$(cat test-output)" = $'42\nError: assertion failed: expected 43, got 42'
cp program.S original.S
if "$root/build-closed-source-assembly.sh" "$profile" project "$bootstrap" program.S \
        project/tests/check.lxs > refused 2>&1; then
    echo 'Expected a missing dependency to be rejected' >&2
    exit 1
fi
grep -Fq 'Native test load must name an earlier supplied source' refused
cmp program.S original.S
printf '%s\n' '(assert-equal 42 42)' > outside.lxs
ln -s ../../outside.lxs project/tests/outside.lxs
if "$root/build-closed-source-assembly.sh" "$profile" project "$bootstrap" program.S \
        project/tests/outside.lxs > refused 2>&1; then
    echo 'Expected an outside-root source to be rejected' >&2
    exit 1
fi
grep -Fq 'Native test source is outside the project or unreadable' refused
cmp program.S original.S
echo 'PASS: ordinary LAXIS test files compile to ARM64 and run with isolated timers, output and failure status'
