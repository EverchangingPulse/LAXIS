#!/usr/bin/env bash
# End-to-end test from ordinary source files to a linked ARM64 test command.
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64" >&2; exit 2; fi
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
LXS
cat > project/tests/failure.lxs <<'LXS'
(load "src/helpers.lxs")
(print (next 41))
(assert-equal 43 (next 41))
LXS
build() {
    "$root/build-closed-source-assembly.sh" --boxed-test project "$bootstrap" program.S \
        project/src/helpers.lxs "$1"
    "$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined \
        -I"$root/android-runtime" "$root/android-runtime/native-test-main.c" program.S \
        "$root"/android-runtime/{native-test-session.c,timer-clock.c,timer-clock-policy-generated.S,timer-queue.c,timer-queue-generated.S,timer-session.c,event-registry.c,event-registry-generated.S,native-callables.c,native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S,runtime-bindings-transport.c} \
        "$root/standalone-runtime/value-arena.S" "$root/standalone-proof/bionic-test-tls.S" -o tests
}
build project/tests/check.lxs
test "$(timeout 15 "$qemu" ./tests)" = $'42\ntrue'
test "$(timeout 15 "$qemu" ./tests)" = $'42\ntrue'
build project/tests/failure.lxs
code=0
timeout 15 "$qemu" ./tests > test-output || code=$?
test "$code" -eq 1
test "$(cat test-output)" = $'42\nError: assertion failed: expected 43, got 42'
cp program.S original.S
if "$root/build-closed-source-assembly.sh" --boxed-test project "$bootstrap" program.S \
        project/tests/check.lxs > refused 2>&1; then
    echo 'Expected a missing dependency to be rejected' >&2
    exit 1
fi
grep -Fq 'Native test load must name an earlier supplied source' refused
cmp program.S original.S
printf '%s\n' '(assert-equal 42 42)' > outside.lxs
ln -s ../../outside.lxs project/tests/outside.lxs
if "$root/build-closed-source-assembly.sh" --boxed-test project "$bootstrap" program.S \
        project/tests/outside.lxs > refused 2>&1; then
    echo 'Expected an outside-root source to be rejected' >&2
    exit 1
fi
grep -Fq 'Native test source is outside the project or unreadable' refused
cmp program.S original.S
echo 'PASS: ordinary LAXIS test files compile to ARM64 and run with isolated timers, output and failure status'
