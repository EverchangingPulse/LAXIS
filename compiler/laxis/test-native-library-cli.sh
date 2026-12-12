#!/usr/bin/env bash
# Accept a command prefix such as qemu-aarch64 followed by the Android CLI.
set -euo pipefail
if [[ ${1:-} == --verify-compile-native ]]; then
    (( $# == 6 )) || { echo 'Usage: --verify-compile-native CLI QEMU SOURCE.lxs CANONICAL.lxc EXPECTED_JSON' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    source=$(realpath -- "$4")
    canonical=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work"/{temporary,client}
    export TMPDIR="$work/temporary"
    cd "$work/client"
    run_cli() { timeout 20 "${runner[@]}" "$@"; }
    [[ -z $(run_cli compile-native "$source" generated.lxc) ]]
    cmp generated.lxc "$canonical"
    [[ $(run_cli run-compiled "$source" generated.lxc) == "$6" ]]
    [[ -z $(run_cli compile-native "$source" "$PWD/absolute.lxc") ]]
    cmp absolute.lxc "$canonical"
    cp generated.lxc keep.lxc
    ln -s keep.lxc symlink.lxc
    printf '(unterminated' > broken.lxs
    reject_compile() {
        local expected="$1"; shift
        local status=0
        run_cli compile-native "$@" > "$work/out" 2> "$work/error" || status=$?
        [[ $status == "$expected" && ! -s "$work/out" && -s "$work/error" ]]
    }
    reject_compile 1 "$source" keep.lxc
    reject_compile 1 "$source" symlink.lxc
    reject_compile 1 broken.lxs partial.lxc
    reject_compile 2 "$source" bad.lxd
    reject_compile 2 "$source" new.lxc "$source"
    status=0
    run_cli compile-library "$source" library.lxc > "$work/out" 2> "$work/error" || status=$?
    [[ $status == 2 && ! -s "$work/out" && ! -e library.lxc ]]
    cmp keep.lxc "$canonical"
    [[ -L symlink.lxc && ! -e partial.lxc && ! -e new.lxc ]]
    (run_cli compile-native "$source" contested.lxc > "$work/out1" 2> "$work/err1") & first=$!
    (run_cli compile-native "$source" contested.lxc > "$work/out2" 2> "$work/err2") & second=$!
    a=0; wait "$first" || a=$?
    b=0; wait "$second" || b=$?
    [[ ( $a == 0 && $b == 1 ) || ( $a == 1 && $b == 0 ) ]]
    cmp contested.lxc "$canonical"
    [[ -z $(ls -A "$TMPDIR") ]]
    [[ -z $(find . -maxdepth 1 -name '.laxis-out-*' -print) ]]
    echo 'PASS: compile-native byte-identical verified records round-trip, fail closed, and publish without clobbering'
    exit
fi
if [[ ${1:-} == --verify-run-compiled ]]; then
    (( $# == 7 )) || { echo 'Usage: --verify-run-compiled CLI QEMU SOURCE.lxs CANONICAL.lxc ALTERNATE.lxc EXPECTED_JSON' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work"/{temporary,client,fixtures}
    cp -- "$4" "$work/fixtures/program.lxs"
    cp -- "$5" "$work/fixtures/program.lxc"
    cp -- "$6" "$work/fixtures/altered.lxc"
    head -c -4 "$5" > "$work/fixtures/truncated.lxc"
    ln -s program.lxc "$work/fixtures/linked.lxc"
    mkfifo "$work/fixtures/fifo.lxc"
    export TMPDIR="$work/temporary"
    cd "$work/client"
    run_saved() { timeout 20 "${runner[@]}" run-compiled "$@"; }
    assert_rejected() {
        local expected="$1"; shift
        local status=0
        run_saved "$@" > "$work/out" 2> "$work/error" || status=$?
        [[ $status == "$expected" && ! -s "$work/out" && -s "$work/error" ]]
    }
    source=../fixtures/program.lxs
    native=../fixtures/program.lxc
    [[ $(run_saved "$source" "$native") == "$7" ]]
    assert_rejected 1 "$source" ../fixtures/altered.lxc
    assert_rejected 1 "$source" ../fixtures/truncated.lxc
    assert_rejected 1 "$source" ../fixtures/linked.lxc
    assert_rejected 1 "$source" ../fixtures/fifo.lxc
    assert_rejected 2 "$source" "$native" "$source"
    assert_rejected 2 "$source" "$source"
    TMPDIR=. assert_rejected 1 "$source" "$native"
    TMPDIR="$PWD" assert_rejected 1 "$source" "$native"
    [[ -z $(ls -A .) && -z $(ls -A "$TMPDIR") ]]
    echo 'PASS: compiled CLI argv, real native execution, altered and unsafe input rejection, isolated workspace and cleanup'
    exit
fi
if [[ ${1:-} == --emit-linked-full-artifact-fixture ]]; then
    (( $# == 3 )) || { echo 'Usage: --emit-linked-full-artifact-fixture LAXIS_BOOTSTRAP EXISTING_OUTPUT_DIR' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    output=$(realpath -- "$3")
    [[ -d "$output" ]]
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root"/integrated/managed/arm64-*.lxs "$root"/integrated/boxed-restart-{link-plan,text-words}.lxs \
        "$root/android-runtime/studio_boxed_selection_preview.lxs" "$root/integrated/artifact-writer.lxs" \
        "$root/tests/boxed-full-artifact.lxs" "$root/tests/boxed-full-artifact-linked.lxs" > "$work/compiler.lxs"
    # Replace the production CLI main object with these two fixture objects
    # when linking the ARM64 Studio test executable. Pass a scratch workspace
    # directory to its main; it calls the actual production compiler.
    "$bootstrap" call-task "$work/compiler.lxs" actual-file-data > "$output/actual-data.S"
    "$bootstrap" call-task "$work/compiler.lxs" actual_emit \
        "($(cat "$root/tests/boxed-full-artifact-linked.lxs"))" > "$output/actual-harness.S"
    exit
fi
if [[ ${1:-} == --verify-full-artifact ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-full-artifact LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root"/integrated/managed/arm64-*.lxs "$root"/integrated/boxed-restart-{link-plan,text-words}.lxs \
        "$root/android-runtime/studio_boxed_selection_preview.lxs" "$root/integrated/artifact-writer.lxs" \
        "$root/tests/boxed-full-artifact.lxs" > "$work/compiler.lxs"
    "$bootstrap" call-task "$work/compiler.lxs" full-fixture-emission \
        "($(cat "$root/tests/boxed-full-artifact.lxs"))" > "$work/fixture.S"
    bash "$root/build-standalone-aot-envelope-assembly.sh" --boxed-link "$bootstrap" "$work/verifier.S"
    "$llvm/aarch64-linux-android26-clang" -static -Wl,--no-undefined "$work"/{fixture,verifier}.S \
        "$root"/standalone-runtime/{studio-aot-envelope-generated,studio-aot-byte,studio-wire-buffer}.S \
        "$root/android-runtime/image-span-buffer.S" "$root/standalone-proof/bionic-test-tls.S" \
        -o "$work/verify"
    timeout 20 "$qemu" "$work/verify"
    echo 'PASS: full LAXAOT2 boxed artifact matches fresh native compiler emission; stale source, altered instructions, truncation and the old record marker are rejected'
    exit
fi
(( $# > 0 )) || { echo 'Expected the Android LAXIS CLI command' >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
mkdir -p built
printf '(defn answer () (+ 40 2))\n' > library.lxs
printf '(assert-equal 42 (answer))\n' > check.lxs
"$@" compile-library library.lxs built/explicit.lxc
case "$(head -c 8 built/explicit.lxc)" in
    LAXAOT1|LAXAOT2) ;;
    *) echo 'Not a native library image' >&2; exit 1 ;;
esac
"$@" run-compiled library.lxs built/explicit.lxc check.lxs
printf 'NLIR2\0' > built/legacy.lxc
if "$@" run-compiled library.lxs built/legacy.lxc check.lxs > refusal 2>&1; then
    echo 'Legacy library image was accepted' >&2; exit 1
fi
grep -Fq 'expected a saved AOT module set' refusal
printf '(defn answer () (+ 41 2))\n' > changed.lxs
if "$@" run-compiled changed.lxs built/explicit.lxc check.lxs > refusal 2>&1; then
    echo 'Stale library image was accepted' >&2; exit 1
fi
printf '(defun no-such-source-shape)\n' > unsupported.lxs
if "$@" compile-library unsupported.lxs built/unsupported.lxc > refusal 2>&1; then
    echo 'Unsupported source unexpectedly produced an image' >&2; exit 1
fi
test ! -e built/unsupported.lxc
ln library.lxs built/alias.lxc
if "$@" compile-library library.lxs built/alias.lxc > refusal 2>&1; then
    echo 'Source hard link was accepted as an output' >&2; exit 1
fi
grep -Fq 'output cannot replace its own source' refusal
cmp library.lxs built/alias.lxc
echo 'PASS: native library compile and authenticated run; stale, legacy and invalid images rejected'
