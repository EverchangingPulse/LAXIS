#!/usr/bin/env bash
# Build-time/offline fixture. The app executable is native-only.
set -euo pipefail
if [[ ${1:-} == --verify-exported-graph-operations || ${1:-} == --verify-exported-graph-aliases ]]; then
    (( $# == 6 )) || { echo 'Usage: --verify-exported-graph-{operations,aliases} BOOTSTRAP LLVM_BIN QEMU CMAKE NINJA' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    repo=$(realpath -- "$root/../..")
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    cmake=$(realpath -- "$5")
    ninja=$(realpath -- "$6")
    ndk=$(realpath -- "$llvm/../../../../..")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat > "$work/CMakeLists.txt" <<'CMAKE'
cmake_minimum_required(VERSION 3.22)
project(laxis_graph_export LANGUAGES C ASM)
include("${LAXIS_SOURCE}/compiler/laxis/android-runtime/components.cmake")
laxis_add_standalone_linked_app_library(laxis_graph_probe
    BOOTSTRAP "${LAXIS_BOOT}" SOURCES "${LAXIS_FIXTURE}")
CMAKE
    fixture="$root/tests/native_graph_export_app.lxs"
    if [[ $1 == --verify-exported-graph-aliases ]]; then
        fixture="$root/tests/native_graph_alias_export_app.lxs"
    fi
    "$cmake" -S "$work" -B "$work/build" -G Ninja -DCMAKE_MAKE_PROGRAM="$ninja" \
        -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 \
        -DLAXIS_SOURCE="$repo" -DLAXIS_BOOT="$bootstrap" -DLAXIS_FIXTURE="$fixture"
    "$cmake" --build "$work/build" --target laxis_graph_probe
    "$llvm/llvm-nm" -D --defined-only "$work/build/liblaxis_app.so" > "$work/exports.lxd"
    grep -Fq 'Java_org_nativelisp_app_LaxisAppActivity_nativeRenderLinked' "$work/exports.lxd"
    ! grep -Fq 'laxis_reader_graph_session_' "$work/exports.lxd"
    grep -Fq 'bl laxis_reader_graph_session_make' "$work/build/laxis_graph_probe_entry-standalone-entry.S"

    cases=('(graph 1)' '(host-files)')
    if [[ $1 == --verify-exported-graph-aliases ]]; then
        entry="$work/build/laxis_graph_probe_entry-standalone-entry.S"
        [[ $(grep -c 'bl laxis_standalone_graph_value' "$entry") == 2 ]]
        ! grep -Fq 'bl laxis_native_call' "$entry"
        ! grep -Fq 'laxis_standalone_graph_value' "$work/exports.lxd"
        cases+=('(let ((graph-add-edge 7)) (graph-add-edge (graph) 1 2))'
                '(let ((add graph-add-edge)) (let ((add 7)) (add (graph) 1 2)))'
                '(%standalone-graph-alias-value graph)'
                '(let ((edge graph-add-edge)) (edge (graph) 1))'
                '(let ((edge graph-add-edge)) edge)')
    fi
    for expression in "${cases[@]}"; do
        printf '(defn dispatch (event argument state) %s)\n' "$expression" > "$work/denied.lxs"
        for profile in --boxed-app-profile --boxed-app; do
            if bash "$root/build-closed-source-assembly.sh" "$profile" "$bootstrap" \
                "$work/denied.lxd" "$work/denied.lxs" > "$work/denied.log" 2>&1; then
                echo "Unexpected exported Graph profile acceptance: $expression" >&2
                exit 1
            fi
            test ! -e "$work/denied.lxd"
        done
    done
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
            cat -- "$root/integrated/managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/native-graph-export-emitter.lxs"
    } > "$work/fixture-compiler.lxs"
    "$bootstrap" call-task "$work/fixture-compiler.lxs" emit-graph-export-probe \
        "$root/tests/native-graph-export-unit.lxs" > "$work/probe.lxd"
    (
        cd "$work/build"
        "$llvm/aarch64-linux-android26-clang" -static -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
            -x assembler "$work/probe.lxd" "$root/standalone-proof/bionic-test-tls.S" -x none \
            -Wl,--start-group liblaxis_graph_probe_entry.a liblaxis_graph_probe_reply.a \
            liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a \
            liblaxis_android_loader_frames.a -Wl,--end-group -lm -o "$work/probe.lxc"
        timeout 15 "$qemu" "$work/probe.lxc"
    )
    if [[ $1 == --verify-exported-graph-aliases ]]; then
        echo 'PASS: actual exported ARM64 app preserves local Graph callable identity and shadowing'
    else
        echo 'PASS: actual standalone app archive runs the four linked Graph operations on ARM64'
    fi
    exit 0
fi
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
    bash "$root/build-closed-source-assembly.sh" --boxed-app-profile "$bootstrap" "$work/profile.lxd" \
        "$example/counter.lxs" "$example/project-entry.lxs"
    grep -xq stateless "$work/profile.lxd"
    printf "%s\n" "(defn dispatch (event argument state) (list '(on-event after-ms) (list \"label\" \"run-for-ms\")))" > "$work/quoted.lxs"
    bash "$root/build-closed-source-assembly.sh" --boxed-app-profile "$bootstrap" "$work/quoted-profile.lxd" "$work/quoted.lxs"
    grep -xq stateless "$work/quoted-profile.lxd"
    printf '%s\n' '(defn now () (clock-ms))' > "$work/helper.lxs"
    printf '%s\n' '(defn dispatch (event argument state) (list (now) (list "label" "Clock")))' > "$work/timer.lxs"
    bash "$root/build-closed-source-assembly.sh" --boxed-app-profile "$bootstrap" "$work/timer-profile.lxd" \
        "$work/helper.lxs" "$work/timer.lxs"
    grep -xq retained "$work/timer-profile.lxd"
    if bash "$root/build-closed-source-assembly.sh" --boxed-app-profile "$bootstrap" "$work/bad-profile.lxd" \
        "$work/timer.lxs" > "$work/bad-profile.log" 2>&1; then
        echo 'A missing helper unexpectedly received an export profile' >&2
        exit 1
    fi
    grep -Fq 'Standalone native app cannot call now' "$work/bad-profile.log"
    test ! -e "$work/bad-profile.lxd"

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
if [[ ${1:-} == --retained-capacity || ${1:-} == --retained-capacity-quick ||
      ${1:-} == --retained-owner-create-close ]]; then
    capacity=false
    profile_flags=()
    if [[ $1 == --retained-capacity || $1 == --retained-capacity-quick ]]; then
        (( $# == 4 )) || { echo "Usage: $0 [--retained-capacity|--retained-capacity-quick] LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64" >&2; exit 2; }
        capacity=true
        if [[ $1 == --retained-capacity ]]; then profile_flags+=(--retained-service-capacity); fi
    fi
    (( $# == 4 || $# == 5 )) || {
        echo "Usage: $0 --retained-owner-create-close LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64 [NATIVE_ARCHIVE_DIR]" >&2
        exit 2
    }

    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    native=
    if (( $# == 5 )); then native=$(realpath -e -- "$5"); fi
    w=$(mktemp -d)
    trap 'rm -rf -- "$w"' EXIT
    cd "$w"

    if $capacity; then cp "$root/tests_standalone_app_capacity_app.lxs" app.lxs
    else
    cat > app.lxs <<'LXS'
(defn register-indirect (argument)
    (let ((schedule after-ms) (subscribe on-event))
        (list (if (eq? schedule after-ms)
                  (funcall schedule 2 (fn (due)
                      (apply subscribe (list 'fixture (fn (payload) argument)))))
                  0)
              (list "label" "Register"))))
(defn dispatch (event argument state)
    (if (eq? event "register")
        (let ((captured argument))
            (list (after-ms 2
                      (fn (due) (on-event 'fixture (fn (payload) captured))))
                  (list "label" "Register")))
        (if (eq? event "first")
            (register-indirect argument)
            (if (eq? event "tick")
            (list (advance-time-ms 2) (list "label" "Tick"))
            (if (eq? event "binary")
                (list (after-ms 2 emit-event) (list "label" "Register"))
                (if (eq? event "bad")
                (list (after-ms 0 (fn (due) due)) (list "label" "Unexpected"))
                (if (eq? event "emit")
                    (list (emit-event 'fixture argument) (list "label" "Emit"))
                    (list state (list "label" "Init")))))))))
LXS
    fi
    bash "$root/build-closed-source-assembly.sh" \
        --boxed-app-session "$bootstrap" app.S app.lxs

    bash "$root/build-studio-request-json-assembly.sh" \
        --standalone-app "$bootstrap" reply.S
    owner_profile=--standalone-owner-retained-test
    if $capacity; then owner_profile=--standalone-owner-capacity-test; fi
    bash "$root/build-studio-request-json-assembly.sh" \
        "$owner_profile" "$bootstrap" retained-test.S

    harness=(retained-test.S)
    if ! $capacity; then
        bash "$root/build-standalone-aot-envelope-assembly.sh" \
            --standalone-app-session-jni "$bootstrap" session-jni.S
        bash "$root/build-standalone-aot-envelope-assembly.sh" \
            --standalone-app-session-jni-test "$bootstrap" session-jni-test.S
        "$llvm/aarch64-linux-android26-clang" -c retained-test.S -o retained-test.o
        "$llvm/llvm-objcopy" --redefine-sym main=retained_fixture_main retained-test.o retained-fixture.o
        harness=(session-jni.S session-jni-test.S retained-fixture.o)
    fi

    service_inputs=()
    extra_link=()
    if [[ -z "$native" ]]; then
        bash "$root/build-studio-request-json-assembly.sh" \
            --standalone-owner-services "${profile_flags[@]}" "$bootstrap" services.S
        bash "$root/build-native-timer-queue-assembly.sh" \
            --owned-virtual-runtime "${profile_flags[@]}" "$bootstrap" timer.S
        service_inputs=(reply.S services.S timer.S)
    else
        "$llvm/aarch64-linux-android26-clang" -c reply.S -o reply.o

        rename_args=()
        while IFS= read -r symbol; do
            rename_args+=(--redefine-sym "$symbol=fixture_$symbol")
        done <<'SYMBOLS'
laxis_reader_studio_json_boolean
laxis_reader_studio_json_control
laxis_reader_studio_json_failure
laxis_reader_studio_json_hex
laxis_reader_studio_json_integer
laxis_reader_studio_json_item_byte
laxis_reader_studio_json_item_length
laxis_reader_studio_json_items
laxis_reader_studio_json_message
laxis_reader_studio_json_model
laxis_reader_studio_json_negative_digits
laxis_reader_studio_json_success
laxis_reader_studio_json_text
laxis_reader_studio_json_text_byte
laxis_reader_studio_json_text_walk
laxis_reader_studio_json_value
laxis_reader_studio_json_view_kind
laxis_reader_studio_json_write_reply
laxis_studio_json_text_byte
laxis_studio_json_text_length
SYMBOLS
        "$llvm/llvm-objcopy" "${rename_args[@]}" reply.o reply-fixture.o

        archives=(
            "$native/liblaxis_studio_seed_joint_run.a"
            "$native/liblaxis_studio_seed_boxed_restart_abi.a"
            "$native/liblaxis_studio_seed_boxed_restart_abi_relocations.a"
            "$native/liblaxis_studio_seed.a"
            "$native/liblaxis_studio_seed_preferences.a"
            "$native/liblaxis_android_data_activation.a"
            "$native/liblaxis_android_linked_calls.a"
            "$native/liblaxis_android_loader_frames.a"
            "$native/liblaxis_android_native_callables.a"
            "$native/liblaxis_android_runtime_bindings.a"
        )

        service_inputs=(reply-fixture.o -Wl,--start-group "${archives[@]}" -Wl,--end-group)
        extra_link=(-Wl,--wrap=laxis_studio_launch_services)
    fi

    "$llvm/aarch64-linux-android26-clang" \
        -Wall -Wextra -Werror -static \
        -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384,--wrap=laxis_native_closure_new,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_cell_get "${extra_link[@]}" \
        -I"$root/android-runtime" \
        "${harness[@]}" app.S \
        "$root/android-runtime/native-callables-generated.S" \
        "$root/android-runtime/native-callable-slots.S" \
        "$root/android-runtime/runtime-bindings-generated.S" \
        "$root/standalone-runtime/studio-wire-buffer.S" \
        "$root/standalone-runtime/value-arena.S" \
        "$root/standalone-runtime/studio-aot-byte.S" \
        "$root/standalone-proof/bionic-test-tls.S" \
        "${service_inputs[@]}" -lm -o native-app-session-test

    if $capacity; then
        arguments=()
        if (( ${#profile_flags[@]} )); then rows=10000; arguments=(wide); else rows=64; fi
        timeout 2400 "$qemu" ./native-app-session-test "${arguments[@]}"
        printf 'PASS: %s simultaneous timers and subscriptions; exact full errors, cancellation, refill, delivery and no replay.\n' "$rows"
        exit 0
    fi
    timeout 20 "$qemu" ./native-app-session-test
    printf '%s\n' 'PASS: ARM64 JNI start/request/close, timer-to-event delivery, session isolation and closed-handle reply using the Android byte-array ABI.'
    printf '%s\n' 'PASS: 2,048 JNI timer conditions retain their exact message without poisoning later callback delivery.'
    printf '%s\n' 'PASS: first-class timer and event functions retain identity and deliver through funcall and apply.'
    printf '%s\n' 'PASS: 12,288 retained renders keep arena frontiers bounded, preserve callbacks and isolate sessions; unsupported retirement, rejected-input rollback, handle capacity and stale-handle rejection pass.'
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
    "$root"/android-runtime/{native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S} \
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
    "$root"/android-runtime/{native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S}
    "$root"/android-runtime/{standalone-app-launch.c,standalone-app-jni.c}
    "$root"/standalone-runtime/{studio-wire-buffer.S,value-arena.S,studio-aot-byte.S} "$root/standalone-proof/bionic-test-tls.S"
)
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined \
    -DLAXIS_STANDALONE_SESSION_OWNER -DLAXIS_STANDALONE_FAKE_JNI \
    -I"$root/android-runtime" "$root/tests-native-standalone-entry.c" \
    app-session.S reply.S "${session_sources[@]}" -lm -o native-app-session-test
timeout 15 "$qemu" ./native-app-session-test
