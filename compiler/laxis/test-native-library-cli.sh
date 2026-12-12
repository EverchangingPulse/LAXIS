#!/usr/bin/env bash
# Accept a command prefix such as qemu-aarch64 followed by the Android CLI.
set -euo pipefail
if [[ ${1:-} == --verify-closed-library-words ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-closed-library-words LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cd "$work"
    cat > maths.lxs <<'LXS'
(defn fold ((n :i64) (acc :i64)) :i64
    (if (< 0 n) (fold (- n 1) (+ acc n)) acc))
(defn bits ((n :i64)) :i64 (bit-and (bit-or (bit-xor n -9223372036854775808) 2) 65535))
(defn remainder ((n :i64)) :i64 (word_rem n 5))
(defn quotient ((n :i64)) :i64 (word_div n 5))
LXS
    cat > entry.lxs <<'LXS'
(load "maths.lxs")
(defn answer () :i64
    (let ((n (fold 4 0)))
        (if (= n 10) (* (bits n) (+ (quotient 10) (remainder 8))) -3)))
LXS
    driver="$root/build-closed-source-assembly.sh"
    bash "$driver" --closed-library entry.lxs "$bootstrap" reference.S maths.lxs entry.lxs
    bash "$driver" --closed-library-words entry.lxs "$bootstrap" words.S entry.lxs maths.lxs
    clang="$llvm/aarch64-linux-android26-clang"
    for input in reference words; do
        "$clang" -c "$input.S" -o "$input.o"
    done
    # Resolve local symbol relocations first; the typed image has no imports.
    for input in reference words; do
        "$clang" -static -nostdlib -Wl,--no-undefined,-e,0 "$input.o" -o "$input"
        "$llvm/llvm-objcopy" --dump-section ".text=$input.text" "$input"
    done
    cmp words.text reference.text
    grep -Fq '("entry.lxs" ("maths.lxs") (("answer" 0 ' words.S
    grep -Fq '("fold" 2 0)' words.S
    answer=$(sed -nE 's/.*\("answer" 0 ([0-9]+)\).*/\1/p' words.S)
    [[ "$answer" =~ ^[0-9]+$ ]]
    cat > probe.S <<ASM
.text
.global _start
_start:
    bl laxis_library_image_base+$answer
    cmp x0,#50
    cset w0,ne
    mov x8,#93
    svc #0
.section .note.GNU-stack,"",%progbits
ASM
    "$clang" -static -nostdlib -Wl,--no-undefined,-e,_start words.o probe.S -o proof
    timeout 10 "$qemu" ./proof
    echo 'PASS: canonical native library instruction bytes match the reference and the compiler-record export executes on ARM64'
    exit
fi
if [[ ${1:-} == --verify-closed-library ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-closed-library LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cd "$work"
    cat > base.lxs <<'LXS'
(defn bump ((n :i64)) :i64 (+ n 1))
LXS
    cat > left.lxs <<'LXS'
(load "base.lxs")
(defn left ((n :i64)) :i64 (bump n))
LXS
    cat > right.lxs <<'LXS'
(load "base.lxs")
(defn right ((n :i64)) :i64 (+ 1 (bump n)))
LXS
    cat > entry.lxs <<'LXS'
(load "left.lxs")
(load "right.lxs")
(defn answer () :i64 (+ (left 4) (right 2)))
LXS
    driver="$root/build-closed-source-assembly.sh"
    deps=(left.lxs right.lxs base.lxs)
    emit() { bash "$driver" --closed-library entry.lxs "$bootstrap" library.S "$@"; }
    emit entry.lxs "${deps[@]}"
    cp library.S expected.S
    cp entry.lxs original.lxs
    cp base.lxs exported.lxs
    emit base.lxs right.lxs entry.lxs left.lxs
    cmp library.S expected.S
    [[ $(grep -c '^laxis_unit_0_bump:$' library.S) == 1 ]]
    cat > probe.S <<'ASM'
.text
.global _start
_start:
    bl laxis_unit_3_answer
    cmp x0,#9
    cset w0,ne
    mov x8,#93
    svc #0
.section .note.GNU-stack,"",%progbits
ASM
    "$llvm/aarch64-linux-android26-clang" -static -nostdlib -Wl,--no-undefined,-e,_start library.S probe.S -o proof
    timeout 10 "$qemu" ./proof
    reject() {
        local expected="$1"; shift
        if emit "$@" > rejected 2>&1; then
            echo "Unexpected acceptance: $expected" >&2; exit 1
        fi
        grep -Fq "$expected" rejected
        cmp library.S expected.S
    }
    reject 'Missing native library unit base.lxs' entry.lxs left.lxs right.lxs
    reject 'Duplicate native library unit' entry.lxs "${deps[@]}" base.lxs
    reject 'Unreferenced native library unit' entry.lxs "${deps[@]}" original.lxs
    printf '(load "entry.lxs")\n' > base.lxs
    reject 'Circular native library dependency at entry.lxs' entry.lxs "${deps[@]}"
    mv exported.lxs base.lxs
    printf '(load "left.lxs") (load "left.lxs") (defn answer () :i64 0)\n' > entry.lxs
    reject 'Duplicate native library dependency' entry.lxs "${deps[@]}"
    printf '(load "../base.lxs") (defn answer () :i64 0)\n' > entry.lxs
    reject 'Invalid native library dependency name' entry.lxs "${deps[@]}"
    printf '(load "left.lxs") (defn answer () :i64 (bump 2))\n' > entry.lxs
    reject 'Unknown closed source call' entry.lxs left.lxs base.lxs
    printf '(load "left.lxs") (defn answer () :i64 (left))\n' > entry.lxs
    reject 'arity' entry.lxs left.lxs base.lxs
    fresh='(defn answer () :i64 0) (load "left.lxs")'
    printf '%s\n' "$fresh" > entry.lxs
    reject 'Native library loads must precede declarations' entry.lxs left.lxs base.lxs
    mv original.lxs entry.lxs
    cp right.lxs backup.lxs
    printf '(defn left ((n :i64)) :i64 n) (defn right ((n :i64)) :i64 n)\n' > right.lxs
    reject 'Ambiguous closed source import' entry.lxs "${deps[@]}"
    mv backup.lxs right.lxs
    rm base.lxs
    ln -s entry.lxs base.lxs
    reject 'inputs may not be symlinks' entry.lxs "${deps[@]}"
    echo 'PASS: dependency-ordered native library links a diamond across real ARM64 units; invalid graphs and undeclared names are refused'
    exit
fi
if [[ ${1:-} == --verify-call-task ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-call-task CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    run_task() { timeout 20 "${runner[@]}" call-task "$@"; }
    printf '%s\n' '(defn helper (value) (list true value))' \
        '(defn entry (value) (helper value))' '(defn rejected (value) (list false value))' > task.lxs
    argument=$'café, "quote"\nsecond line'
    printf '%s\n' "$argument" > expected
    run_task task.lxs entry "$argument" > actual 2> error
    cmp expected actual
    [[ ! -s error ]]
    printf -v long '%0256d' 0
    [[ $(run_task task.lxs entry "$long") == "$long" ]]
    status=0
    run_task task.lxs rejected 'expected failure' > actual 2> error || status=$?
    [[ $status == 1 && $(cat actual) == 'expected failure' && ! -s error ]]
    printf '%s\n' '(defn bad (value) (list true 9))' > bad.lxs
    printf '%s' '(unterminated' > malformed.lxs
    printf '%s\n' '(defn twice (value) (list true value))' \
        '(defn twice (value) (list false value))' > duplicate.lxs
    printf '%s\n' '(print "must not run")' '(defn entry (value) (list true value))' > effects.lxs
    ln -s task.lxs linked.lxs
    reject_task() {
        local status=0
        run_task "$@" > actual 2> error || status=$?
        [[ $status == 1 && ! -s actual && -s error ]]
    }
    reject_task task.lxs missing ok
    reject_task bad.lxs bad ok
    reject_task malformed.lxs entry ok
    reject_task duplicate.lxs twice ok
    reject_task effects.lxs entry ok
    reject_task linked.lxs entry ok
    printf -v oversized '%04097d' 0
    reject_task task.lxs entry "$oversized"
    [[ -z $(ls -A "$TMPDIR") ]]
    echo 'PASS: call-task ARM64 stdout, status, bounds and isolation'
    exit
fi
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
