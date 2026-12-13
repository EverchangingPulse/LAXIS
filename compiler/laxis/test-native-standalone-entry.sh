#!/usr/bin/env bash
# Build-time/offline fixture. The app executable is native-only.
set -euo pipefail
if [[ ${1:-} == --verify-counter-emission ]]; then
    (( $# == 2 )) || { echo "Usage: $0 --verify-counter-emission LAXIS_BOOTSTRAP" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    repo=$(cd -- "$root/../.." && pwd)
    bootstrap=$(realpath -e -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    example="$repo/examples/standalone-counter/src"
    bash "$root/build-closed-source-assembly.sh" --boxed-app "$bootstrap" "$work/counter.S" \
        "$example/counter.lxs" "$example/project-entry.lxs"
    grep -Eq '^(laxis_native_app_dispatch:|[.]set laxis_native_app_dispatch,)' "$work/counter.S"
    grep -Fq 'bl laxis_reader_native_pred_integer' "$work/counter.S"
    for expression in '(host-files)' '(host-read "private.lxs")' '(host-write "private.lxs" "x")'; do
        printf '(defn dispatch (event argument state) %s)\n' "$expression" > "$work/denied.lxs"
        if bash "$root/build-closed-source-assembly.sh" --boxed-app "$bootstrap" "$work/denied.S" \
                "$work/denied.lxs" > "$work/denied.log" 2>&1; then
            echo "Unexpected acceptance of standalone workspace operation: $expression" >&2
            exit 1
        fi
        grep -Fq 'Standalone native app cannot call host-' "$work/denied.log"
        test ! -e "$work/denied.S"
    done
    echo 'PASS: original counter emits native integer?; standalone workspace I/O stays denied.'
    exit 0
fi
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
for case in host recursion forward arity missing timer-value; do
    case "$case" in
        host) form='(defn dispatch (event argument state) (host-read "private.lxs"))'; expected='cannot call host-read';;
        recursion) form='(defn dispatch (event argument state) (dispatch event argument state))'; expected='cannot call dispatch';;
        forward) form='(defn dispatch (event argument state) (later)) (defn later () nil)'; expected='cannot call later';;
        arity) form='(defn dispatch (event argument) nil)'; expected='requires three plain parameters';;
        timer-value) form='(defn dispatch (event argument state) after-ms)'; expected='Standalone timer value needs a session owner: after-ms';;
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
reply_driver="$root/build-studio-request-json-assembly.sh"
bash "$reply_driver" --text-view "$bootstrap" json-view.S
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined \
    -DLAXIS_STANDALONE_TEXT_VIEW_TEST -I"$root/android-runtime" \
    "$root/tests-native-standalone-entry.c" json-view.S \
    "$root"/standalone-runtime/{value-arena.S,studio-aot-byte.S} "$root/standalone-proof/bionic-test-tls.S" \
    -o native-json-view-test
timeout 15 "$qemu" ./native-json-view-test
bash "$root/build-studio-request-json-assembly.sh" --standalone-app "$bootstrap" reply.S
bash "$reply_driver" --standalone-launch-owner "$bootstrap" launch-owner.S
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined,--wrap=malloc,--wrap=free \
    -DLAXIS_STANDALONE_ALLOC_TEST -I"$root/android-runtime" "$root/tests-native-standalone-entry.c" app.S reply.S \
    "$root"/android-runtime/{native-callables.c,native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S} \
    launch-owner.S \
    "$root"/standalone-runtime/{studio-wire-buffer.S,value-arena.S,studio-aot-byte.S} "$root/standalone-proof/bionic-test-tls.S" -lm -o native-app-test
timeout 15 "$qemu" ./native-app-test

# Isolated opt-in legacy session proof does not enter the default app link.
# Traverse more unique literal sites than the 512-entry owner cache.
{
    for group in {1..18}; do
        printf '(defn fill-%s () (do' "$group"
        for index in {1..30}; do printf ' "%s-%s"' "$group" "$index"; done
        printf ' nil))\n'
    done
    printf '(defn fill () (do'
    for group in {1..18}; do printf ' (fill-%s)' "$group"; done
    printf ' nil))\n'
} > timer-entry.lxs
cat >> timer-entry.lxs <<'LXS'
(defn dispatch (event argument state)
    (if (eq? event "init")
        (list (clock-ms) (list "label" "Init"))
        (if (eq? event "register")
            (let ((captured argument))
                (list (after-ms 2
                           (fn (due) (on-event 'fixture (fn (payload) (text+ captured ":" due ":" payload)))))
                      (list "label" "Register")))
            (if (eq? event "tick")
                (list (advance-time-ms 2) (list "label" "Tick"))
                (if (eq? event "fill")
                    (do (fill) (list 0 (list "label" "Full cache")))
                    (list (emit-event 'fixture argument) (list "label" "Result")))))))
LXS
if bash "$driver" --boxed-app "$bootstrap" app.S timer-entry.lxs > rejected.out 2>&1; then
    echo "The default standalone profile unexpectedly accepted timers" >&2
    exit 1
fi
grep -Fq 'Standalone native app cannot call clock-ms' rejected.out
cmp app.S expected.S
printf '%s\n' '(defn dispatch (event argument state) (after-ms 1 (fn (due) (host-read "private.lxs"))))' > rejected.lxs
if bash "$driver" --boxed-app-session "$bootstrap" app.S rejected.lxs > rejected.out 2>&1; then
    echo "The session profile unexpectedly accepted a Studio capability inside a callback" >&2
    exit 1
fi
grep -Fq 'Standalone native app cannot call host-read' rejected.out
cmp app.S expected.S
bash "$driver" --boxed-app-session "$bootstrap" app-session.S timer-entry.lxs
session_sources=(
    "$root"/android-runtime/{timer-clock.c,timer-clock-policy-generated.S,timer-queue.c,timer-queue-generated.S,timer-session.c,event-registry.c,event-registry-generated.S}
    "$root"/android-runtime/{native-callables.c,native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S}
    "$root"/android-runtime/{standalone-app-launch.c,standalone-app-jni.c}
    "$root"/standalone-runtime/{studio-wire-buffer.S,value-arena.S,studio-aot-byte.S} "$root/standalone-proof/bionic-test-tls.S"
)
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined \
    -DLAXIS_STANDALONE_SESSION_OWNER -DLAXIS_STANDALONE_FAKE_JNI \
    -I"$root/android-runtime" "$root/tests-native-standalone-entry.c" \
    app-session.S reply.S "${session_sources[@]}" -lm -o native-app-session-test
timeout 15 "$qemu" ./native-app-session-test
