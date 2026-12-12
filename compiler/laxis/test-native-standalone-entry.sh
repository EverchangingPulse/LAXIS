#!/usr/bin/env bash
# Build-time/offline fixture. The app executable is native-only.
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
llvm=$(realpath -- "$2")
qemu=$(realpath -- "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
cat > counter-lib.lxs <<'LXS'
(defn increment (value) (+ value 1))
LXS
cat > project-entry.lxs <<'LXS'
(defn dispatch (event argument state)
    (if (eq? event "echo") (list state (list "label" "Echo"))
        (let ((next (if (eq? event "init") 0 (increment state))))
            (list next (list "label" (text+ "Count: " next))))))
LXS
driver="$root/build-closed-source-assembly.sh"
bash "$driver" --boxed-app "$bootstrap" app.S counter-lib.lxs project-entry.lxs
cp app.S expected.S
for case in host recursion forward arity missing; do
    case "$case" in
        host) form='(defn dispatch (event argument state) (host-read "private.lxs"))'; expected='cannot call host-read';;
        recursion) form='(defn dispatch (event argument state) (dispatch event argument state))'; expected='cannot call dispatch';;
        forward) form='(defn dispatch (event argument state) (later)) (defn later () nil)'; expected='cannot call later';;
        arity) form='(defn dispatch (event argument) nil)'; expected='requires three plain parameters';;
        missing) form='(defn unrelated (event argument state) nil)'; expected='Missing standalone native dispatch';;
    esac
    printf '%s\n' "$form" > rejected.lxs
    if bash "$driver" --boxed-app "$bootstrap" app.S rejected.lxs > rejected.out 2>&1; then
        echo "Unexpected acceptance: $case" >&2
        exit 1
    fi
    grep -Fq "$expected" rejected.out
    cmp app.S expected.S
done
bash "$root/build-studio-request-json-assembly.sh" --standalone-app "$bootstrap" reply.S
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined \
    -I"$root/android-runtime" "$root/tests-native-standalone-entry.c" app.S reply.S \
    "$root"/android-runtime/{native-callables.c,native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S,runtime-bindings-transport.c} \
    "$root"/android-runtime/{standalone-app-launch.c,standalone-app-reply.c,studio-json-text-view.c} \
    "$root/standalone-runtime/studio-wire-buffer.S" "$root/standalone-runtime/value-arena.S" "$root/standalone-proof/bionic-test-tls.S" -lm -o native-app-test
timeout 15 "$qemu" ./native-app-test
