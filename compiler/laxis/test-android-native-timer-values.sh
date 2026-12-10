#!/usr/bin/env bash
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
llvm=$(realpath -- "$2")
qemu=$(realpath -- "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
cat > timers.lxs <<'LXS'
(defn due-identity (due) due)
(defn due-fail (due) (car due))
(defn invalid-arity (due extra) extra)
LXS
"$root/build-closed-source-assembly.sh" --boxed-entries timers.lxs:due-identity,timers.lxs:due-fail,timers.lxs:invalid-arity "$bootstrap" callbacks.S timers.lxs
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined \
    -I"$root/android-runtime" "$root/tests-android-native-timer-values.c" callbacks.S \
    "$root"/android-runtime/{timer-clock.c,timer-clock-policy-generated.S,timer-queue.c,timer-queue-generated.S,event-registry.c,event-registry-generated.S,native-callables.c,native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S,runtime-bindings-transport.c} \
    "$root/standalone-runtime/value-arena.S" "$root/standalone-proof/bionic-test-tls.S" -o timer-values-test
timeout 15 "$qemu" ./timer-values-test
