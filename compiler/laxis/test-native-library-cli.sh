#!/usr/bin/env bash
# Accept a command prefix such as qemu-aarch64 followed by the Android CLI.
set -euo pipefail
if [[ ${1:-} == --verify-studio-refactor-move-scope ]]; then
    (( $# == 2 )) || { echo "Usage: $0 --verify-studio-refactor-move-scope LAXIS_BOOTSTRAP" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    repo=$(cd -- "$root/../.." && pwd)
    bootstrap=$(realpath -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat > "$work/fixture-reader.lxs" <<'LXS'
; The older offline bootstrap does not parse bracket delimiters. Only the
; two test fixtures use this read oracle; retained source bytes stay exact.
(def mf-offline-read read)
(defn read (source)
  (mf-offline-read (codepoints->text
    (map (fn (code) (cond ((= code 91) 40) ((= code 93) 41) (else code)))
         (text->codepoints source)))))
LXS
    "$bootstrap" run "$repo/lib/sequence.lxs" "$repo/ide/editor-refactor.lxs" \
        "$repo/ide/editor-refactor-move.lxs" "$work/fixture-reader.lxs" "$repo/tests/editor_refactor_move.lxs" \
        "$root/android-runtime/studio_project_run_inputs.lxs" "$root/android-runtime/studio_refactor_function_lease.lxs" \
        "$root/android-runtime/studio_refactor_move_scope.lxs" "$repo/tests/studio_refactor_move_scope.lxs" \
        "$repo/lib/laxon.lxs" "$repo/scripts/linked-standalone-manifest.lxs" \
        "$root/android-runtime/studio_refactor_move_wire.lxs" "$repo/tests/studio_refactor_move_wire.lxs"
    exit 0
fi
if [[ ${1:-} == --verify-studio-linked-project-test ]]; then
    (( $# == 2 )) || { echo 'Usage: --verify-studio-linked-project-test LAXIS_BOOTSTRAP' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/integrated/managed/arm64-require.lxs" > "$work/project-lower.lxs"
    sed -n '/^(defn arm64-source-head? /,/^$/p' "$root/integrated/managed/arm64-closed-source-units.lxs" \
        >> "$work/project-lower.lxs"
    sed -n '/^(defn launch-rewrite-exact /,/^$/p' "$root/build-native-workspace-seed-assembly.sh" \
        >> "$work/project-lower.lxs"
    sed -n '/^(defn launch-stock-linked-test-definitions /,/^(defn launch-stock-project-module-set-alias /{
        /^(defn launch-stock-project-module-set-alias /!p;
    }' "$root/build-native-workspace-seed-assembly.sh" >> "$work/project-lower.lxs"
    cat >> "$work/project-lower.lxs" <<'LXS'
(defn emit-linked-test-route (path)
    (let ((forms (read (text+ "(" (read-text-file path) "\n)"))))
        (list true (apply text+ (map (fn (form) (text+ form "\n"))
            (launch-stock-linked-test-definitions forms))))))
LXS
    cp "$root/android-runtime/studio_project_linked_test.lxs" "$work/project-linked-test.lxs"
    (cd "$work"; "$bootstrap" call-task "$work/project-lower.lxs" emit-linked-test-route \
        "$root/android-runtime/studio_project_test.lxs") > "$work/project-dispatch.lxs"
    {
        sed -n '/^(defn member[?] /p' "$root/../../android/app/src/main/assets/studio.lxs"
        sed -n '/^(defn text-suffix[?] /p; /^(defn sequence-all[?] /p' \
            "$root/../../tests/studio_project_run_receipt_real_plan.lxs"
        sed '/^(defn studio-project-run-receipt-inputs /,$d' "$root/android-runtime/studio_project_run_inputs.lxs"
        cat "$work/project-dispatch.lxs" "$root/../../tests/studio_project_linked_test_unit.lxs"
    } > "$work/project-suite.lxs"
    "$bootstrap" run "$work/project-suite.lxs"
    exit 0
fi
if [[ ${1:-} == --verify-stock-linked-project-test || ${1:-} == --verify-stock-linked-project-test-large ]]; then
    (( $# == 4 )) || { echo "Usage: $1 LAXIS_BOOTSTRAP QEMU_AARCH64 STOCK_CLI" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    project="$work/workspace/projects/cli"
    mkdir -p -- "$project/src" "$project/modules/math" "$project/modules/transform" "$project/tests"
    fixture="$root/tests/native-stock-project-module-set.lxs"
    write_fixture() { "$bootstrap" call-task "$fixture" emit-stock-project-module-set-file "$1" > "$project/$2"; }
    write_fixture project cli.lxp
    sed -i 's|(tests ())|(tests ("tests/linked.lxs"))|' "$project/cli.lxp"
    write_fixture math-module modules/math/math.lxd
    write_fixture transform-module modules/transform/transform.lxd
    write_fixture base src/math.lxs
    write_fixture transform src/transform.lxs
    write_fixture entry src/main.lxs
    edited=$(cat -- "$project/src/main.lxs"; printf .); edited=${edited%.}
    run_test() {
        timeout "${1:-120}" "$qemu" "$cli" studio-request "$work/workspace" \
            switch-project cli '' project-menu '' "$edited" \
            file-command project-tests "$edited" panel Tests "$edited" > "$work/reply.lxd"
        [[ $(wc -l < "$work/reply.lxd") == 4 ]]
    }
    if [[ $1 == --verify-stock-linked-project-test-large ]]; then
        mkdir -p -- "$work/workspace/ide"
        cat -- "$root/../../android/app/src/main/assets/studio.lxs" > "$work/workspace/ide/studio.lxs"
        printf '\n; This saved IDE source intentionally differs from the packaged source.\n' \
            >> "$work/workspace/ide/studio.lxs"
        for source in "$project/src/math.lxs" "$project/src/transform.lxs"; do
            { printf '\n; '; head -c 105000 /dev/zero | tr '\000' A; printf '\n'; } >> "$source"
        done
        for ((i=0; i<32; i++)); do printf '%s\n' '(assert-equal 42 (main))'; done > "$project/tests/linked.lxs"
        sha256sum -- "$work/workspace/ide/studio.lxs" "$project"/src/*.lxs "$project/tests/linked.lxs" \
            > "$work/source-hashes.lxd"
        run_test 240
        grep -Fq 'PASS projects/cli/tests/linked.lxs' "$work/reply.lxd"
        grep -Fq '32 native assertions passed' "$work/reply.lxd"
        sha256sum --status -c "$work/source-hashes.lxd"
        echo 'PASS: cold ARM64 Studio runs 32 native assertions with large unchanged sources and a saved IDE copy'
        exit 0
    fi
    printf '%s\n' '(assert-equal 42 (main))' > "$project/tests/linked.lxs"
    run_test
    grep -Fq 'PASS projects/cli/tests/linked.lxs' "$work/reply.lxd"
    grep -Fq '1 native assertions passed' "$work/reply.lxd"
    printf '%s\n' '(assert-equal 43 (main))' > "$project/tests/linked.lxs"
    run_test
    grep -Fq 'FAIL projects/cli/tests/linked.lxs' "$work/reply.lxd"
    grep -Fq 'Expected 43, got 42' "$work/reply.lxd"
    echo 'PASS: stock configured Test runs linked assertion and reports actual mismatch'
    # A discovered test must still resolve to a real project-local file.
    # Neither a symlinked parent nor its failure should poison the retry.
    printf '%s\n' '(assert-equal 42 (main))' > "$project/tests/linked.lxs"
    mv -- "$project/tests" "$project/tests.saved"
    ln -s -- tests.saved "$project/tests"
    run_test
    grep -Fq 'FAIL Invalid Project Run input: projects/cli/tests/linked.lxs' "$work/reply.lxd"
    if grep -Fq 'native assertions passed' "$work/reply.lxd"; then
        echo 'A linked test under a symlink was unexpectedly run' >&2
        exit 1
    fi
    rm -- "$project/tests"
    mv -- "$project/tests.saved" "$project/tests"
    run_test
    grep -Fq 'PASS projects/cli/tests/linked.lxs' "$work/reply.lxd"
    grep -Fq '1 native assertions passed' "$work/reply.lxd"
    echo 'PASS: stock linked Test rejects a symlinked parent and runs after restoration'
    sed -i 's|("tests/linked.lxs")|("tests/linked.lxs" "tests/type-mismatch.lxs")|' "$project/cli.lxp"
    printf '%s\n' '(assert-equal (list true "tag" (list false nil) 42) (list (< (scale 2) 7) "tag" (list false nil) (main)))' > "$project/tests/linked.lxs"
    printf '%s\n' '(assert-equal true 1)' > "$project/tests/type-mismatch.lxs"
    run_test
    grep -Fq 'PASS projects/cli/tests/linked.lxs' "$work/reply.lxd"
    grep -Fq 'FAIL projects/cli/tests/type-mismatch.lxs' "$work/reply.lxd"
    grep -Fq 'Expected true, got 1' "$work/reply.lxd"
    echo 'PASS: one configured run reports both immutable-data success and Boolean/integer mismatch'
    printf '%s\n' '(assert-equal (quote linked-symbol) (quote linked-symbol))' > "$project/tests/linked.lxs"
    printf '%s\n' '(assert-equal (quote linked-symbol) "linked-symbol")' > "$project/tests/type-mismatch.lxs"
    run_test
    grep -Fq 'PASS projects/cli/tests/linked.lxs' "$work/reply.lxd"
    grep -Fq 'FAIL projects/cli/tests/type-mismatch.lxs' "$work/reply.lxd"
    grep -Fq 'Expected linked-symbol, got \"linked-symbol\"' "$work/reply.lxd"
    echo 'PASS: stock configured multi-file Test compares exact quoted symbol data'
    printf '%s\n' "(assert-equal 'linked-symbol 'linked-symbol)" > "$project/tests/linked.lxs"
    run_test
    grep -Fq 'PASS projects/cli/tests/linked.lxs' "$work/reply.lxd"
    grep -Fq 'FAIL projects/cli/tests/type-mismatch.lxs' "$work/reply.lxd"
    echo 'PASS: configured linked Test reads LAXIS quote shorthand'
    write_fixture scalar-project cli.lxp
    sed -i 's|(tests ())|(tests ("tests/linked.lxs"))|' "$project/cli.lxp"
    write_fixture scalar-entry src/main.lxs
    edited=$(cat -- "$project/src/main.lxs"; printf .); edited=${edited%.}
    printf '%s\n' '(assert-equal 42 (* 6 7))' > "$project/tests/linked.lxs"
    run_test
    grep -Fq 'PASS projects/cli/tests/linked.lxs' "$work/reply.lxd"
    grep -Fq '1 native assertions passed' "$work/reply.lxd"
    echo 'PASS: stock scalar configured Test still runs without a linked project'
    exit 0
fi
if [[ ${1:-} == --emit-run-library-seccomp-fixtures ]]; then
    (( $# == 3 )) || { echo 'Usage: --emit-run-library-seccomp-fixtures LAXIS_BOOTSTRAP EXISTING_OUTPUT_DIR' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    output=$(realpath -- "$3")
    [[ -d "$output" ]]
    "$bootstrap" call-task "$root/integrated/managed/arm64-closed-library-worker-emitter.lxs" emit-library-worker-host-filter > "$output/host-filter.S"
    cat > "$output/host-filter-check.S" <<'ASM'
.text
.global _start
_start:
    mov 16(%rsp),%rax
    movzbl (%rax),%r12d
    mov $157,%rax
    mov $38,%rdi
    mov $1,%rsi
    xor %rdx,%rdx
    xor %r10,%r10
    xor %r8,%r8
    syscall
    test %rax,%rax
    jne bad
    mov $157,%rax
    mov $22,%rdi
    mov $2,%rsi
    lea prog(%rip),%rdx
    syscall
    test %rax,%rax
    jne bad
    cmp $'a',%r12d
    je allow
    cmp $'o',%r12d
    je trap_open
    cmp $'s',%r12d
    je trap_socket
    cmp $'r',%r12d
    je trap_read
    mov $1,%rax
    mov $1,%rdi
    jmp trap
allow:
    mov $1,%rax
    mov $3,%rdi
    lea msg(%rip),%rsi
    mov $1,%rdx
    syscall
    cmp $1,%rax
    jne bad
    xor %rdi,%rdi
    jmp finish
trap_open:
    mov $257,%rax
    jmp trap
trap_socket:
    mov $41,%rax
    jmp trap
trap_read:
    xor %rax,%rax
trap:
    xor %rsi,%rsi
    xor %rdx,%rdx
    syscall
bad:
    mov $42,%rdi
finish:
    mov $60,%rax
    syscall
.section .rodata
msg: .ascii "k"
.p2align 3
prog:
    .short 15
    .zero 6
    .quad laxis_test_worker_filter
.section .note.GNU-stack,"",%progbits
ASM
    # This shim never belongs in the production executable. Only the test
    # relink uses --wrap=prctl to check descriptor isolation, typed execution,
    # and supervision on ARM64 user-mode QEMU, which does not install seccomp.
    cat > "$output/worker-test-prctl.S" <<'ASM'
.text
.global __wrap_prctl
.type __wrap_prctl,%function
__wrap_prctl:
    cmp w0,#38
    b.eq bypass
    cmp w0,#22
    b.eq check_fds
    b __real_prctl
check_fds:
.macro absent fd
    mov x0,#\fd
    mov x1,#1
    mov x8,#25
    svc #0
    cmn x0,#9
    b.ne leak
.endm
    absent 0
    absent 1
    absent 2
    absent 5
    mov x0,#3
    mov x1,#1
    mov x8,#25
    svc #0
    cmp x0,#0
    b.lt leak
bypass:
    mov x0,#0
    ret
leak:
    mov x0,#-1
    ret
.section .note.GNU-stack,"",%progbits
ASM
    exit
fi
if [[ ${1:-} == --verify-run-library-host-filter ]]; then
    (( $# == 2 )) || { echo 'Usage: --verify-run-library-host-filter HOST_LINUX_PROBE' >&2; exit 2; }
    program=$(realpath -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    ulimit -c 0
    "$program" allow 3>"$work/packet"
    [[ $(cat "$work/packet") == k ]]
    for forbidden in open socket read write; do
        status=0
        { "$program" "$forbidden" > "$work/stdout"; } 2>"$work/error" || status=$?
        [[ $status == 159 && ! -s "$work/stdout" ]]
    done
    echo 'PASS: real Linux kernel allows the result FD and exit, and kills open, socket, read and other-FD writes'
    exit
fi
if [[ ${1:-} == --verify-studio-session-owner-role ]]; then
    (( $# == 5 )) || { echo 'Usage: --verify-studio-session-owner-role LAXIS_BOOTSTRAP NDK_LLVM_BIN QEMU STUDIO_ARCHIVE_DIR' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    build=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/workspace"
    bash "$root/build-studio-request-json-assembly.sh" --studio-session-owner-probe \
        "$bootstrap" "$work/probe.S"
    (cd "$build"
        "$llvm/aarch64-linux-android26-clang" -static \
            -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384,--wrap=main \
            -Wl,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64,--wrap=laxis_studio_launch_services \
            "$root/standalone-proof/bionic-test-tls.S" "$work/probe.S" \
            -Wl,--start-group liblaxis_*.a -Wl,--end-group -lz -lm -o "$work/probe.lxc")
    timeout 75 "$qemu" "$work/probe.lxc" "$work/workspace"
    echo 'PASS: wrong-role owner refuses requests and only a locked live owner lends the starter workspace'
    exit 0
fi
if [[ ${1:-} == --verify-run-library-root-export ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-run-library-root-export PRODUCTION_ARM64 QEMU PACKAGE_FIXTURE_DIRECTORY' >&2; exit 2; }
    production=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    source_fixtures=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir -m 700 "$work/runner"
    cp -- "$source_fixtures"/pkg_{entry,base,helper}.lxs "$work/runner/"
    cp -- "$source_fixtures/oracle.lxc" "$work/runner/pkg.lxc"
    cd "$work/runner"
    status=0
    timeout 6 "$qemu" -strace "$production" run-library \
        pkg_entry.lxs pkg.lxc forward pkg_base.lxs pkg_helper.lxs -- 10 \
        > "$work/stdout" 2> "$work/trace" || status=$?
    [[ $status == 1 && ! -s "$work/stdout" ]]
    grep -Fq 'root export not found' "$work/trace"
    if grep -Eq '(^|[[:space:]])(clone3?|fork|vfork)\(' "$work/trace"; then
        echo 'Dependency-only export reached worker creation' >&2; exit 1
    fi
    echo 'PASS: production ARM64 rejects a dependency-only export before starting a worker'
    exit 0
fi
if [[ ${1:-} == --verify-run-library-worker ]]; then
    (( $# == 5 )) || { echo 'Usage: --verify-run-library-worker PRODUCTION_ARM64 TEST_WRAP_ARM64 QEMU PACKAGE_FIXTURE_DIRECTORY' >&2; exit 2; }
    production=$(realpath -- "$2")
    fixture=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    source_fixtures=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir -m 700 "$work/runner"
    cp -- "$source_fixtures"/pkg_{entry,base,helper}.lxs "$work/runner/"
    cp -- "$source_fixtures/oracle.lxc" "$work/runner/pkg.lxc"
    cd "$work/runner"
    run_fixture() { timeout 12 "$qemu" "$fixture" "$@" 5>"$work/inherited"; }
    reject_fixture() {
        local diagnostic="$1"; shift
        local status=0
        run_fixture run-library "$@" > "$work/stdout" 2> "$work/stderr" || status=$?
        [[ $status == 1 && ! -s "$work/stdout" ]]
        grep -Fq "$diagnostic" "$work/stderr"
    }
    status=0
    timeout 12 "$qemu" "$production" run-library pkg_entry.lxs pkg.lxc calc pkg_base.lxs pkg_helper.lxs -- 10 \
        > "$work/real_out" 2> "$work/real_error" || status=$?
    if [[ $status == 0 ]]; then
        [[ $(cat "$work/real_out") == 50 && ! -s "$work/real_error" ]]
        echo 'PASS: production ARM64 worker executed with its real syscall filter'
    else
        [[ $status == 1 && ! -s "$work/real_out" ]]
        grep -Fq 'required worker syscall restrictions are unavailable' "$work/real_error"
        echo 'PASS: production refuses execution when this ARM64 environment cannot install the syscall filter'
    fi
    [[ $(run_fixture run-library pkg_entry.lxs pkg.lxc calc pkg_base.lxs pkg_helper.lxs -- 10) == 50 ]]
    reject_fixture 'root export not found' pkg_entry.lxs pkg.lxc forward pkg_base.lxs pkg_helper.lxs -- 10
    reject_fixture 'root export arity does not match' pkg_entry.lxs pkg.lxc calc pkg_base.lxs pkg_helper.lxs
    cp pkg.lxc corrupt.lxc
    printf '\000' | dd of=corrupt.lxc bs=1 seek="$(($(wc -c <corrupt.lxc) - 1))" conv=notrunc status=none
    reject_fixture 'does not match independently compiled sources' pkg_entry.lxs corrupt.lxc calc pkg_base.lxs pkg_helper.lxs -- 10
    status=0
    timeout 6 "$qemu" -strace "$fixture" run-library pkg_entry.lxs corrupt.lxc calc pkg_base.lxs pkg_helper.lxs -- 10 \
        > "$work/stdout" 2> "$work/tamper_trace" 5>"$work/inherited" || status=$?
    [[ $status == 1 && ! -s "$work/stdout" ]]
    if grep -Eq 'clone\(|fork\(' "$work/tamper_trace"; then
        echo 'Tampered artifact reached worker creation' >&2; exit 1
    fi
    printf '; source changed independently\n' >> pkg_base.lxs
    reject_fixture 'does not match independently compiled sources' pkg_entry.lxs pkg.lxc calc pkg_base.lxs pkg_helper.lxs -- 10
    printf '(defn identity ((n :i64)) :i64 n)\n' > numeric.lxs
    run_fixture compile-library numeric.lxs numeric.lxc
    [[ $(run_fixture run-library numeric.lxs numeric.lxc identity -- -9223372036854775808) == -9223372036854775808 ]]
    [[ $(run_fixture run-library numeric.lxs numeric.lxc identity -- +9223372036854775807) == 9223372036854775807 ]]
    reject_fixture 'signed 64-bit decimal integers' numeric.lxs numeric.lxc identity -- 9223372036854775808
    reject_fixture 'signed 64-bit decimal integers' numeric.lxs numeric.lxc identity -- -9223372036854775809
    printf '(defn spin () :i64 (spin))\n' > spin.lxs
    run_fixture compile-library spin.lxs spin.lxc
    status=0
    timeout 6 "$qemu" -strace "$fixture" run-library spin.lxs spin.lxc spin \
        > "$work/stdout" 2> "$work/trace" 5>"$work/inherited" || status=$?
    [[ $status == 1 && ! -s "$work/stdout" ]]
    grep -Fq '2 second monotonic deadline' "$work/trace"
    grep -Eq 'kill\([^,]+,(SIGKILL|9)\)' "$work/trace"
    grep -Fq 'wait4(' "$work/trace"
    [[ ! -s "$work/inherited" ]]
    echo 'PASS: ARM64 test-only filter shim proves exact source verification, i64 bounds, root-only dispatch, inherited FD closure, deadline and reap'
    exit
fi
if [[ ${1:-} == --verify-packaged-compile-library ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-packaged-compile-library CLI QEMU PACKAGE_FIXTURE_DIRECTORY' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    fixtures=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir -m 700 "$work"/{sources,output}
    cp -- "$fixtures"/pkg_{entry,base,helper}.lxs "$work/sources/"
    mkdir -m 777 "$work/foreign"
    printf '(defn unrelated () :i64 3)\n' > "$work/sources/extra.lxs"
    ln -s sources "$work/symlink_dir"
    ln -s output "$work/symlink_out"
    ln -s pkg_entry.lxs "$work/sources/symlink.lxs"
    ln -s ../sources/pkg_entry.lxs "$work/output/pinned.lxc"
    mkfifo "$work/sources/fifo.lxs"
    cd "$work/output"
    run_cli() { timeout 15 "${runner[@]}" "$@"; }
    fail_library() {
        local expected="$1"; shift
        local status=0
        run_cli compile-library "$@" > "$work/stdout" 2> "$work/stderr" || status=$?
        [[ $status == "$expected" && ! -s "$work/stdout" && -s "$work/stderr" ]]
    }
    entry=../sources/pkg_entry.lxs
    base=../sources/pkg_base.lxs
    helper=../sources/pkg_helper.lxs
    # Distinct paths alone do not make distinct package source names.
    mkdir -p "$work/sources/left" "$work/sources/right"
    printf '(load "shared.lxs")\n(defn entry ((n :i64)) :i64 (shared n))\n' \
        > "$work/sources/duplicate_root.lxs"
    printf '(defn shared ((n :i64)) :i64 (+ n 1))\n' > "$work/sources/left/shared.lxs"
    printf '(defn shared ((n :i64)) :i64 (+ n 2))\n' > "$work/sources/right/shared.lxs"
    duplicate_root=../sources/duplicate_root.lxs
    duplicate_left=../sources/left/shared.lxs
    duplicate_right=../sources/right/shared.lxs
    run_cli compile-library "$duplicate_root" individual_left.lxc "$duplicate_left"
    run_cli compile-library "$duplicate_root" individual_right.lxc "$duplicate_right"
    [[ -s individual_left.lxc && -s individual_right.lxc ]]
    if cmp -s individual_left.lxc individual_right.lxc; then
        echo 'Duplicate-name controls unexpectedly encode the same package' >&2
        exit 1
    fi
    fail_library 1 "$duplicate_root" duplicate_basename.lxc "$duplicate_left" "$duplicate_right"
    [[ ! -e duplicate_basename.lxc && -z $(find "$work/output" -name '.laxis-lib-*' -print) ]]
    echo 'PASS: compile-library accepts the individual sources and refuses their duplicate package name'
    TMPDIR=unused-relative run_cli compile-library "$entry" saved.lxc "$base" "$helper"
    run_cli compile-library "$entry" "$PWD/permuted.lxc" "$helper" "$base"
    cmp saved.lxc "$fixtures/oracle.lxc"
    cmp permuted.lxc saved.lxc
    fail_library 1 "$entry" saved.lxc "$base" "$helper"
    fail_library 1 "$entry" pinned.lxc "$base" "$helper"
    fail_library 1 "$entry" missing.lxc "$base"
    fail_library 1 "$entry" duplicate.lxc "$base" "$base" "$helper"
    fail_library 1 "$entry" unrelated.lxc "$base" "$helper" ../sources/extra.lxs
    grep -Fq 'not reachable from the root' "$work/stderr"
    fail_library 1 ../symlink_dir/pkg_entry.lxs unsafe.lxc "$base" "$helper"
    fail_library 1 ../sources/symlink.lxs unsafe.lxc "$base" "$helper"
    fail_library 1 ../sources/fifo.lxs unsafe.lxc
    fail_library 1 "$entry" ../symlink_out/unsafe.lxc "$base" "$helper"
    fail_library 1 "$entry" ../foreign/unsafe.lxc "$base" "$helper"
    fail_library 2 "$entry"
    status=0
    run_cli run-compiled "$entry" saved.lxc > "$work/stdout" 2> "$work/stderr" || status=$?
    [[ $status == 1 && ! -s "$work/stdout" ]]
    [[ -L pinned.lxc && ! -e unsafe.lxc && ! -e missing.lxc && ! -e duplicate.lxc && ! -e unrelated.lxc ]]
    cmp saved.lxc "$fixtures/oracle.lxc"
    cmp -s "$entry" "$fixtures/pkg_entry.lxs"
    [[ -z $(find "$work" -name '.laxis-lib-*' -print) ]]
    echo 'PASS: packaged compile-library emits exact LAXLIB1 from explicit dependencies; refuses unsafe files and never overwrites or runs the artifact'
    exit
fi
if [[ ${1:-} == --emit-closed-library-package-fixture ]]; then
    (( $# == 4 )) || { echo 'Usage: --emit-closed-library-package-fixture LAXIS_BOOTSTRAP SDK_LLVM_BIN EXISTING_OUTPUT_DIR' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    output=$(realpath -- "$4")
    [[ -d "$output" && "$output" =~ ^/[A-Za-z0-9._/-]+$ ]]
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    # Replace the production main object with package.S, activate.S, and
    # package-probe.S in the existing ARM64 seed link. No seed regeneration.
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend \
        closed-library-owner-emitter closed-library-lowering-emitter closed-library-package-emitter; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done > "$work/compiler.lxs"
    "$bootstrap" call-task "$work/compiler.lxs" emit-package \
        "($(cat "$root"/android-runtime/native_closed_library_{envelope,owner,lowering,package,publish}.lxs)
)" > "$work/package.S"
    sed -E '/^\.global laxis_reader_closed_library_owner_((encode|publish)_snapshot_set|encode_debug_text)$/p;
        s/^\.global (laxis_reader_(library_|closed_library_))/\.hidden \1/' \
        "$work/package.S" > "$output/package.S"
    bash "$root/build-standalone-aot-envelope-assembly.sh" --closed-library-activation "$bootstrap" "$output/activate.S"
    cat > "$output/pkg_base.lxs" <<'LXS'
; café
(defn bump ((n :i64)) :i64 (+ n 1))
(defn fold ((n :i64) (acc :i64)) :i64
    (if (< 0 n) (fold (- n 1) (+ acc n)) acc))
(defn bits ((n :i64)) :i64 (bit-and (bit-or (bit-xor n -9223372036854775808) 2) 65535))
(defn rem ((n :i64)) :i64 (word_rem n 5))
(defn quot ((n :i64)) :i64 (word_div n 5))
LXS
    cat > "$output/pkg_helper.lxs" <<'LXS'
(load "pkg_base.lxs")
(defn forward ((n :i64)) :i64 (bump n))
LXS
    cat > "$output/pkg_entry.lxs" <<'LXS'
(load "pkg_helper.lxs")
(load "pkg_base.lxs")
(defn keep () :i64 -9223372036854775808)
(defn calc ((n :i64)) :i64
    (if (= (fold 4 0) 10) (* (bits (if (< n 0) (forward n) n)) (+ (quot 10) (rem 8))) -3))
LXS
    bash "$root/build-closed-source-assembly.sh" --closed-library-envelope-fixture pkg_entry.lxs \
        "$bootstrap" "$work/oracle.S" "$output/pkg_entry.lxs" "$output/pkg_base.lxs" "$output/pkg_helper.lxs"
    "$llvm/aarch64-linux-android26-clang" -c "$work/oracle.S" -o "$work/oracle.o"
    "$llvm/llvm-objcopy" --dump-section ".rodata.laxlib=$output/oracle.lxc" "$work/oracle.o"
    printf '%s\n' '(defn mark ((value :i64)) :i64 value)' > "$output/debug_entry.lxs"
    bash "$root/build-closed-source-assembly.sh" --closed-library-envelope-fixture debug_entry.lxs \
        "$bootstrap" "$work/debug-oracle.S" "$output/debug_entry.lxs"
    "$llvm/aarch64-linux-android26-clang" -c "$work/debug-oracle.S" -o "$work/debug-oracle.o"
    "$llvm/llvm-objcopy" --dump-section ".rodata.laxlib=$output/debug-oracle.lxc" "$work/debug-oracle.o"
    sed "s@TEST_OUTPUT/@$output/@g" > "$output/package-probe.S" <<'ASM'
.section .rodata
.macro raw label, value
    .p2align 3
\label:
    .ascii "\value"
\label\()_end:
.endm
.macro snap label, path
    .p2align 3
\label:
    .incbin "\path"
\label\()_end:
.endm
raw entry_name,pkg_entry.lxs
raw base_name,pkg_base.lxs
raw helper_name,pkg_helper.lxs
raw export_name,calc
raw debug_export_name,mark
raw dest,fresh.lxc
raw existing,symlink.lxc
raw rejected,nope.lxs
raw reserved_source,"(defn alpha ((do :i64)) :i64 do)"
snap entry_source,TEST_OUTPUT/pkg_entry.lxs
snap base_source,TEST_OUTPUT/pkg_base.lxs
snap helper_source,TEST_OUTPUT/pkg_helper.lxs
snap expected,TEST_OUTPUT/oracle.lxc
raw debug_pad,x
snap debug_source,TEST_OUTPUT/debug_entry.lxs
snap debug_expected,TEST_OUTPUT/debug-oracle.lxc
.section .data.rel.ro,"aw",%progbits
.macro row name, source
    .quad \name,\name\()_end-\name,\source,\source\()_end-\source
.endm
.p2align 3
sources:
    row entry_name,entry_source
    row base_name,base_source
    row helper_name,helper_source
    .zero 928
.p2align 3
other_sources:
    row helper_name,helper_source
    row entry_name,entry_source
    row base_name,base_source
    .zero 928
.p2align 3
bad_sources:
    row entry_name,reserved_source
    .zero 992
.data
.p2align 3
first_wire:
    .quad first,16384,0
second_wire:
    .quad second,16384,0
short_wire:
    .quad short,8,0
debug_wire:
    .quad debug_out,4096,0
debug_alias_wire:
    .quad debug_arena,8,0
publish_args:
    .quad 1,0,10,0,0,0,0,0,0,0
debug_args:
    .quad 1,0,0,0,0,0,0,0,0,0
.bss
.p2align 3
first:
    .zero 16384
second:
    .zero 16384
short:
    .zero 8
debug_arena:
    .zero 4096
debug_out:
    .zero 4096
check_state:
    .zero 320
.text
.global main
.macro address reg, symbol
    adrp \reg,\symbol
    add \reg,\reg,:lo12:\symbol
.endm
.macro expect value,id
    mov x10,#\value
    cmp x0,x10
    b.eq 1f
    mov x0,#\id
    b finish
1:
.endm
.macro encode table, count, root, wire, status, id
    address x0,\table
    mov x1,#\count
    mov x2,#\root
    address x3,\wire
    bl laxis_reader_closed_library_owner_encode_snapshot_set
    expect \status,\id
.endm
.macro publish file, status, id
    address x0,sources
    mov x1,#3
    mov x2,#0
    mov x3,x19
    address x4,\file
    ldr x5,=\file\()_end-\file
    bl laxis_reader_closed_library_owner_publish_snapshot_set
    expect \status,\id
.endm
main:
    stp x29,x30,[sp,#-32]!
    mov x29,sp
    stp x19,x20,[sp,#16]
    mov x19,#-1
    mov x20,x0
    cmp x0,#2
    b.eq open_dir
    cmp x0,#3
    b.ne invalid
open_dir:
    ldr x0,[x1,#8]
    ldr x1,=573440
    mov x2,#0
    bl open
    tbnz w0,#31,invalid
    mov x19,x0
    cmp x20,#3
    b.eq race
    encode sources,3,0,first_wire,0,1
    encode other_sources,3,1,second_wire,0,2
    address x11,first_wire
    ldr x2,[x11,#16]
    ldr x12,=expected_end-expected
    cmp x2,x12
    b.ne different
    address x0,first
    address x1,expected
    bl memcmp
    expect 0,3
    address x11,second_wire
    ldr x2,[x11,#16]
    ldr x12,=expected_end-expected
    cmp x2,x12
    b.ne different
    address x0,second
    address x1,expected
    bl memcmp
    expect 0,4
    address x0,first
    ldr x1,=expected_end-expected
    address x2,second
    mov x3,x1
    address x4,export_name
    mov x5,#4
    address x6,publish_args
    address x7,check_state
    bl laxis_reader_closed_library_owner_activate
    expect 0,5
    address x11,publish_args
    ldr x0,[x11,#8]
    expect 50,6
    encode sources,3,0,short_wire,-53,7
    encode bad_sources,1,0,short_wire,-52,8
    address x11,short_wire
    ldr x0,[x11,#16]
    expect 0,9
    address x11,short
    ldr x0,[x11]
    expect 0,10
    // The second text handle starts one byte into the arena's text slab.
    address x0,debug_arena
    mov x1,#4096
    mov x2,#16
    mov x3,#2048
    bl laxis_arena_init
    expect 0,17
    address x0,debug_arena
    address x1,debug_pad
    mov x2,#1
    bl laxis_arena_text
    expect 1,18
    address x0,debug_arena
    address x1,debug_source
    ldr x2,=debug_source_end-debug_source
    bl laxis_arena_text
    expect 2,19
    address x0,debug_arena
    mov x1,#2
    address x2,debug_wire
    bl laxis_reader_closed_library_owner_encode_debug_text
    expect 0,20
    address x11,debug_wire
    ldr x0,[x11,#16]
    ldr x12,=debug_expected_end-debug_expected
    sub x0,x0,x12
    expect 0,21
    address x0,debug_out
    address x1,debug_expected
    mov x2,x12
    bl memcmp
    expect 0,22
    // Exercise the real compiled Debug leaf in this fixture only. The
    // ordinary Android route must never use raw in-process activation.
    .irp boundary,0x8000000000000000,0x7fffffffffffffff
        address x11,debug_args
        ldr x10,=\boundary
        str x10,[x11,#16]
        address x0,debug_out
        ldr x1,=debug_expected_end-debug_expected
        address x2,debug_expected
        mov x3,x1
        address x4,debug_export_name
        mov x5,#4
        address x6,debug_args
        address x7,check_state
        bl laxis_reader_closed_library_owner_activate
        expect 0,29
        address x11,debug_args
        ldr x0,[x11,#8]
        ldr x10,=\boundary
        sub x0,x0,x10
        expect 0,30
    .endr
    address x0,debug_arena
    mov x1,#2
    address x2,short_wire
    bl laxis_reader_closed_library_owner_encode_debug_text
    expect -53,23
    address x0,debug_arena
    mov x1,#9
    address x2,short_wire
    bl laxis_reader_closed_library_owner_encode_debug_text
    expect -52,24
    address x11,short_wire
    ldr x0,[x11,#16]
    expect 0,25
    address x0,debug_arena
    mov x1,#2
    address x2,debug_alias_wire
    bl laxis_reader_closed_library_owner_encode_debug_text
    expect -52,26
    address x11,debug_alias_wire
    ldr x0,[x11,#16]
    expect 0,27
    address x0,debug_arena
    ldr x0,[x0]
    expect 2,28
    publish dest,0,11
    publish dest,-58,12
    publish existing,-58,13
    publish rejected,-52,14
    mov x0,#0
    b finish
race:
    address x0,sources
    mov x1,#3
    mov x2,#0
    mov x3,x19
    address x4,dest
    ldr x5,=dest_end-dest
    bl laxis_reader_closed_library_owner_publish_snapshot_set
    cbz x0,finish
    mov x10,#-58
    cmp x0,x10
    b.ne invalid
    mov x0,#1
    b finish
different:
    mov x0,#15
    b finish
invalid:
    mov x0,#16
finish:
    mov x20,x0
    cmp x19,#0
    b.lt done
    mov x0,x19
    bl close
done:
    mov x0,x20
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#32
    ret
.ltorg
.section .note.GNU-stack,"",%progbits
ASM
    exit
fi
if [[ ${1:-} == --verify-studio-debug-fixture-selection ]]; then
    (( $# == 2 )) || { echo 'Usage: --verify-studio-debug-fixture-selection LAXIS_BOOTSTRAP' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/integrated/managed/arm64-require.lxs" \
        "$root/integrated/managed/arm64-closed-source-units.lxs" > "$work/check.lxs"
    for name in launch-rewrite-exact launch-debug-fixture-owner-route launch-debug-fixture-helpers; do
        awk -v name="$name" '
            /^[(]defn / { taking = ($2 == name); if (taking) found++ }
            taking && /^;/ { taking = 0 }
            taking { print }
            END { if (found != 1) exit 2 }
        ' "$root/build-native-workspace-seed-assembly.sh" >> "$work/check.lxs"
    done
    cat "$root/android-runtime/studio_debug_compile_handoff.lxs" \
        "$root/android-runtime/studio_debug_compile_fixture_route.lxs" > "$work/debug-fixture-route.lxs"
    cp "$root/android-runtime/studio_debug_compile_only_owner_route.lxs" "$work/owner.lxs"
    cat "$root/tests/studio-debug-fixture-selection.lxs" >> "$work/check.lxs"
    (cd "$work"; "$bootstrap" call-task check.lxs verify-studio-debug-fixture-selection "")
    exit 0
fi
if [[ ${1:-} == --verify-debug-studio-canonical-native || ${1:-} == --verify-debug-studio-canonical-replay ]]; then
    mode=$1
    fixture_seed=
    if [[ $mode == --verify-debug-studio-canonical-replay ]] && (( $# == 7 )); then
        fixture_seed=$(realpath -- "$7")
        [[ -s $fixture_seed ]]
    elif (( $# != 6 )); then
        echo 'Usage: --verify-debug-studio-canonical-native|--verify-debug-studio-canonical-replay LAXIS_BOOTSTRAP STOCK_ARM64_CMAKE_BUILD NINJA LLVM_BIN QEMU_AARCH64 [EXACT_FIXTURE_SEED]' >&2
        exit 2
    fi
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    stock=$(realpath -- "$3")
    ninja=$(realpath -- "$4")
    llvm=$(realpath -- "$5")
    qemu=$(realpath -- "$6")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cd "$work"
    clang="$llvm/aarch64-linux-android26-clang"
    bash "$root/build-standalone-aot-envelope-assembly.sh" --debug-compile-owner-data "$bootstrap" "$work/private-owner.S"
    # Test-link aliases only; the stock runtime exports neither of these.
    cat >> private-owner.S <<'ASM'
.global laxis_fixture_encode_debug_source
.hidden laxis_fixture_encode_debug_source
.set laxis_fixture_encode_debug_source,laxis_reader_closed_library_owner_encode_debug_source
.global laxis_fixture_envelope_same
.hidden laxis_fixture_envelope_same
.set laxis_fixture_envelope_same,laxis_reader_library_envelope_same
ASM
    bash "$root/build-native-callables-assembly.sh" --debug-studio-canonical-freeze "$bootstrap" "$work/freeze.S"
    bash "$root/build-native-callables-assembly.sh" --debug-studio-canonical-native-probe "$bootstrap" "$work/probe.S"
    for obj in private-owner freeze probe; do "$clang" -c "$obj.S" -o "$obj.o"; done
    "$ninja" -C "$stock" -t commands lisp | tail -1 > stock-link.lxd
    link_fixture() {
        python3 - "$work" "$stock" "$1" "$2" <<'PY'
from pathlib import Path
import shlex
import subprocess
import sys

work, stock = map(Path, sys.argv[1:3])
kind, variant = sys.argv[3:]
words = shlex.split((work / "stock-link.lxd").read_text())
if words[:2] != [":", "&&"] or words[-2:] != ["&&", ":"]:
    raise SystemExit("Expected the configured Ninja CMake stock lisp link command")
link = words[2:-2]
if kind == "studio":
    target = "liblaxis_studio_seed.a"
    i = link.index(target)
    link = [str(work / word) if word == target else word for word in link]
    link[i:i] = [str(work / obj) for obj in
                 ("private-owner.o", "fixture-boxed.o", f"spans-{variant}.o")]
else:
    i = link.index("CMakeFiles/lisp.dir/lisp-compiled-cli.S.o")
    if link[i+1:i+3] != ["CMakeFiles/lisp.dir/lisp-studio-apk-cli.S.o", "CMakeFiles/lisp.dir/lisp-studio-git-staged.S.o"]:
        raise SystemExit("Expected the configured stock ARM64 production CLI objects")
    link[i:i+3] = [str(work / obj) for obj in ("private-owner.o", f"{kind}.o", "spans.o")]
link[link.index("-o")+1] = str(work / f"{kind}-{variant}.lxc")
subprocess.run(link, cwd=stock, check=True)
PY
    }
    cat > span-emitter.S <<'ASM'
.text
.macro span sym, path
.global \sym
.hidden \sym
\sym:
    adrp x0,99f
    add x0,x0,:lo12:99f
    ret
.global \sym\()_size
.hidden \sym\()_size
\sym\()_size:
    mov x0,#98f-99f
    ret
.pushsection .rodata
.balign 8
99:
    .incbin "\path"
98:
.balign 8
.popsection
.endm
ASM
    printf '%s' $'(defn mark ((n :i64)) :i64\n  n)' > source.lxs
    printf '%s' $'(defn mark ((n :i64)) :i64\n  0)' > wrong-source.lxs
    printf %s 'debug_entry.lxs' > name.lxd
    printf %s 'wrong_entry.lxs' > wrong-name.lxd
    for variant in exact wrong-name wrong-source; do
        source_file=source.lxs name_file=name.lxd
        if [[ $variant == wrong-source ]]; then source_file=wrong-source.lxs; fi
        if [[ $variant == wrong-name ]]; then name_file=wrong-name.lxd; fi
        {
            cat span-emitter.S
            printf 'span laxis_debug_fixture_name, %s\nspan laxis_debug_fixture_source, %s\n' "$name_file" "$source_file"
        } > spans.S
        "$clang" -c spans.S -o spans.o
        link_fixture freeze "$variant"
        timeout 20 "$qemu" "./freeze-$variant.lxc" > "canonical-$variant.lxd"
        [[ $(head -c7 "canonical-$variant.lxd") == LAXLIB1 ]]
        printf '%s: prebuilt %s LAXLIB1 bytes\n' "$variant" "$(wc -c < "canonical-$variant.lxd")"
    done
    timeout 20 "$qemu" ./freeze-exact.lxc > canonical-repeat.lxd
    cmp canonical-exact.lxd canonical-repeat.lxd
    rm -- freeze-exact.lxc freeze-wrong-name.lxc freeze-wrong-source.lxc
    if cmp -s canonical-exact.lxd canonical-wrong-name.lxd ||
       cmp -s canonical-exact.lxd canonical-wrong-source.lxd; then
        echo 'A deliberately mismatched fixture encoded as the exact reference' >&2
        exit 1
    fi

    for variant in exact wrong-name wrong-source; do
        case "$variant" in
            exact) expected=1 ;;
            wrong-name) expected=0 ;;
            wrong-source) expected=2 ;;
        esac
        {
            cat span-emitter.S
            printf 'span laxis_debug_fixture_reference, canonical-%s.lxd\nspan laxis_debug_fixture_source, source.lxs\n' "$variant"
            cat <<ASM
.global laxis_debug_fixture_expected
.hidden laxis_debug_fixture_expected
laxis_debug_fixture_expected:
    mov x0,#$expected
    ret
.global laxis_debug_fixture_verified_receipt
.hidden laxis_debug_fixture_verified_receipt
laxis_debug_fixture_verified_receipt:
    ret
ASM
        } > spans.S
        "$clang" -c spans.S -o spans.o
        link_fixture probe "$variant"
        if timeout 20 "$qemu" -strace "./probe-$variant.lxc" > "$variant.stdout" 2> "$variant.trace"; then
            printf '%s: native replay exit 0\n' "$variant"
        else
            status=$?
            printf '%s: native replay exit %s\n' "$variant" "$status" >&2
            tail -25 "$variant.trace" >&2
            exit "$status"
        fi
        if [[ $mode == --verify-debug-studio-canonical-replay ]]; then
            mv -- spans.o "spans-$variant.o"
        fi
        rm -- "probe-$variant.lxc"
        if grep -Eq 'mmap\(.*PROT_EXEC|mprotect\(.*PROT_EXEC' "$variant.trace"; then
            echo "Unexpected executable mapping in the $variant compile-only probe" >&2
            exit 1
        fi
    done
    echo 'PASS: offline frozen package transfers once; name/source mismatch, wrong generation, duplicate and post-Stop rejected; no executable mapping'
    if [[ $mode == --verify-debug-studio-canonical-replay ]]; then
        if [[ -z $fixture_seed ]]; then
            fixture_seed=$work/fixture-seed.S
            bash "$root/build-native-workspace-seed-assembly.sh" --production-joint-run-and-tasks --with-debug-compile-fixture-data-replay \
                "$bootstrap" "$root/../../android/app/src/main/assets/studio.lxs" "$fixture_seed"
        fi
        "$clang" -c "$fixture_seed" -o laxis_studio_seed-seed.S.o
        cp --reflink=auto "$stock/liblaxis_studio_seed.a" .
        # The input CMake build can have Preview enabled. Generate the
        # exact companion for this intentionally plain retained replay.
        bash "$root/build-studio-request-json-assembly.sh" --joint-studio-session-owner \
            "$bootstrap" "$work/plain-session-owner.S"
        "$clang" -c plain-session-owner.S -o laxis_studio_seed-session-owner.S.o
        "$llvm/llvm-ar" rcs liblaxis_studio_seed.a laxis_studio_seed-seed.S.o laxis_studio_seed-session-owner.S.o
        bash "$root/build-native-callables-assembly.sh" --debug-studio-canonical-fixture "$bootstrap" "$work/fixture-boxed.S"
        "$clang" -c fixture-boxed.S -o fixture-boxed.o
        for variant in exact wrong-name wrong-source; do link_fixture studio "$variant"; done
        runs=(exact wrong-name wrong-source source-edit marked after-stop console)
        for variant in "${runs[@]}"; do
            binary=exact
            if [[ $variant == wrong-* ]]; then binary=$variant; fi
            "$llvm/llvm-nm" "$work/studio-$binary.lxc" | awk '
                $3=="laxis_reader_debug_worker_entry" ||
                $3~/^laxis_reader_debug_compile_boxed_(open|submit|stop|close|poll)$/ ||
                $3=="laxis_reader_debug_studio_fixture_boxed_copy" ||
                $3=="laxis_reader_debug_compile_owner_copy_verified" ||
                $3=="laxis_debug_fixture_verified_receipt" {print $1, $3}
            ' > "$work/fixture-addresses-$variant.lxd"
            test "$(wc -l <"$work/fixture-addresses-$variant.lxd")" = 9
            filter=$(cut -d' ' -f1 "$work/fixture-addresses-$variant.lxd" | sed -E 's/^/0x/;s/$/+1/' | paste -sd,)
            mkdir -p "$work/replay-$variant/src"
            definition=$(cat "$work/source.lxs")
            if [[ $variant == source-edit ]]; then definition=$'(defn mark ((n :i64)) :i64\n  n )'; fi
            src="$definition"
            src+=$'\n(mark 42)\n(mark 43)'
            src+=$'\n(mark 44)'
            src+=$'\n'
            printf %s "$src" > "$work/replay-$variant/src/main.lxs"
            args=(open src/main.lxs "$src")
            if [[ $variant == marked ]]; then args+=(debug-source-breakpoint $'2\nsrc/main.lxs' "$src"); fi
            if [[ $variant == console ]]; then
                args=(panel Console '' eval "$src" '')
            elif [[ $variant == after-stop ]]; then
                args+=(debug-start '' "$src" debug-step '' "$src" debug-step '' "$src" debug-stop '' "$src" debug-continue '' "$src")
            elif [[ $variant == marked ]]; then
                args+=(debug-start '' "$src" debug-continue '' "$src" debug-continue '' "$src" debug-continue '' "$src" debug-stop '' "$src")
            else
                args+=(debug-start '' "$src" debug-step '' "$src" debug-step '' "$src"
                       debug-step '' "$src" debug-step '' "$src" debug-stop '' "$src")
            fi
            timeout 90 "$qemu" -d exec,nochain -dfilter "$filter" -D "$work/studio-fixture-$variant.entry" -strace \
                "$work/studio-$binary.lxc" studio-request "$work/replay-$variant" "${args[@]}" \
                > "$work/studio-fixture-$variant.stdout" 2> "$work/studio-fixture-$variant.trace"
        done
        python3 - "$work" "${runs[@]}" <<'PY'
from pathlib import Path
import re,sys
p=Path(sys.argv[1])
for k in sys.argv[2:]:
    labels={name.split('debug_')[-1]: address for address,name in map(str.split,p.joinpath(f'fixture-addresses-{k}.lxd').read_text().splitlines())}
    entry=p.joinpath(f'studio-fixture-{k}.entry').read_text()
    out=p.joinpath(f'studio-fixture-{k}.stdout').read_text()
    trace=p.joinpath(f'studio-fixture-{k}.trace').read_text()
    count={name:entry.count('/'+address+'/') for name,address in labels.items()}
    print(k,{s:out.count(s) for s in ('=> 42','=> 43','=> 44','Paused at source breakpoint.')},count)
    assert not re.search(r'(?:mmap|mprotect)\(.*PROT_EXEC',trace)
    genuine=count['fixture_verified_receipt']
    if k=='exact':
        assert '=> 42' in out and '=> 43' in out and '=> 44' in out
        assert genuine==1 and count['compile_owner_copy_verified']==1 and count['compile_boxed_submit']==1
    elif k=='wrong-name':
        assert '=> 44' in out and genuine==0 and count['compile_owner_copy_verified']==1
    elif k=='wrong-source':
        assert '=> 44' in out and genuine==0 and count['studio_fixture_boxed_copy']==1
    elif k=='source-edit':
        assert '=> 44' in out and genuine==0 and count['studio_fixture_boxed_copy']==0
        assert count['compile_boxed_submit']==1 and count['compile_boxed_poll']>0
    elif k=='marked':
        assert 'Paused at source breakpoint.' in out and '=> 42' in out and not any(count.values())
    elif k=='after-stop':
        assert '=> 42' in out and '=> 43' not in out
        assert count['compile_boxed_submit']==1 and count['compile_boxed_stop']==1
        assert genuine==0 and count['studio_fixture_boxed_copy']==0
    else:
        assert genuine==0 and not any(count.values())
PY
    fi
    exit
fi
if [[ ${1:-} == --verify-debug-compile-owner-boxed-receipt-probe ]]; then
    (( $# == 3 )) || { echo "Usage: $1 LINKED_PROBE QEMU_AARCH64" >&2; exit 2; }
    program=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    timeout 30 "$qemu" "$program"
    echo 'PASS: private boxed Debug commands reject invalid arguments and reserve replies before native data ownership'
    exit
fi
if [[ ${1:-} == --verify-debug-compile-owner-retained-activation-probe ]]; then
    (( $# == 3 )) || { echo "Usage: $1 LINKED_PROBE QEMU_AARCH64" >&2; exit 2; }
    program=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    timeout 30 "$qemu" "$program"
    echo 'PASS: exact scoped Debug receipt invokes both signed extremes from retained independent code and refuses stale scope, export, and arity'
    exit
fi
if [[ ${1:-} == --verify-debug-compile-owner-receipt-probe ]]; then
    (( $# == 3 )) || { echo "Usage: $1 LINKED_PROBE QEMU_AARCH64" >&2; exit 2; }
    program=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    timeout 30 "$qemu" "$program"
    echo 'PASS: ARM64 verified data receipts consume once and refuse stale or wrong-scope access'
    exit
fi
if [[ ${1:-} == --verify-debug-compile-owner-canonical-probe ]]; then
    (( $# == 3 )) || { echo "Usage: $1 LINKED_PROBE QEMU_AARCH64" >&2; exit 2; }
    program=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    timeout 30 "$qemu" "$program"
    echo 'PASS: independent ARM64 proof owner closes before candidate copy verifies exactly'
    exit
fi
if [[ ${1:-} == --verify-debug-compile-owner-probe || ${1:-} == --verify-debug-compile-owner-activation-probe ]]; then
    (( $# == 3 )) || { echo "Usage: $1 LINKED_PROBE QEMU_AARCH64" >&2; exit 2; }
    program=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/unsealed" "$work/corrupt"
    (cd "$work/unsealed"; timeout 30 "$qemu" "$program") > "$work/unsealed.lxd"
    (cd "$work/corrupt"; timeout 30 "$qemu" "$program" corrupt) > "$work/corrupt.lxd"
    if [[ $1 == --verify-debug-compile-owner-activation-probe ]]; then
        grep -Fxq 'verified-copied-activation' "$work/unsealed.lxd"
        grep -Fxq 'verified-copied-activation' "$work/corrupt.lxd"
        echo 'PASS: standalone ARM64 process activates the copied result after worker close and returns both signed i64 extrema'
    fi
    echo 'PASS: corrupt pthread receipt quarantined without a join; duplicate sealed receipt was rejected'
    echo 'PASS: compile-only owner copies bytes and retires failure; stale generation and reuse refused while reaper was held; Studio Debug interpreted 42'
    echo 'PASS: sealed started and never-started admissions recover separately; missing provenance remains quarantined'
    exit
fi
if [[ ${1:-} == --verify-debug-compile-worker-probe ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-debug-compile-worker-probe LINKED_PROBE QEMU_AARCH64' >&2; exit 2; }
    program=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    timeout 20 "$qemu" "$program"
    echo 'PASS: opt-in compiler-emitted Debug worker matches canonical bytes, protects borrowed results, and retires a stopped job without execution'
    exit
fi
if [[ ${1:-} == --verify-closed-library-package-probe ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-closed-library-package-probe LINKED_PROBE QEMU_AARCH64 EXPECTED.lxc' >&2; exit 2; }
    program=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    expected=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir -m 700 "$work"/{publish,race}
    printf nochange > "$work/publish/existing"
    ln -s existing "$work/publish/symlink.lxc"
    timeout 15 "$qemu" "$program" "$work/publish"
    cmp "$work/publish/fresh.lxc" "$expected"
    [[ -L "$work/publish/symlink.lxc" && $(cat "$work/publish/existing") == nochange ]]
    [[ ! -e "$work/publish/nope.lxs" ]]
    (timeout 15 "$qemu" "$program" "$work/race" race) & first=$!
    (timeout 15 "$qemu" "$program" "$work/race" race) & second=$!
    a=0; wait "$first" || a=$?
    b=0; wait "$second" || b=$?
    [[ ( $a == 0 && $b == 1 ) || ( $a == 1 && $b == 0 ) ]]
    cmp "$work/race/fresh.lxc" "$expected"
    [[ -z $(find "$work" -name '.laxis-lib-*' -print) ]]
    echo 'PASS: production native owner produces independent exact LAXLIB1 artifacts, executes both signed i64 extrema through the Debug leaf compiled from unaligned boxed text, and publishes without clobbering'
    exit
fi
if [[ ${1:-} == --emit-closed-library-lowering-fixture ]]; then
    (( $# == 4 )) || { echo 'Usage: --emit-closed-library-lowering-fixture LAXIS_BOOTSTRAP SDK_LLVM_BIN EXISTING_OUTPUT_DIR' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    output=$(realpath -- "$4")
    [[ -d "$output" && "$output" =~ ^/[A-Za-z0-9._/-]+$ ]]
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    # This profile links the actual production read/plan owner plus the
    # native typed emitter. The normal packaged CLI is not replaced.
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend \
        closed-library-owner-emitter closed-library-lowering-emitter; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done > "$work/compiler.lxs"
    "$bootstrap" call-task "$work/compiler.lxs" emit-lower \
        "($(cat "$root"/android-runtime/native_closed_library_{envelope,owner,lowering}.lxs)
)" > "$work/lower.S"
    sed -E '/^\.global laxis_reader_closed_library_owner_(lower|plan)_snapshot_set$/p;
        s/^\.global (laxis_reader_(library_|closed_library_))/\.hidden \1/' \
        "$work/lower.S" > "$output/lower.S"
    cat > "$output/lower_base.lxs" <<'LXS'
; café
(defn bump ((n :i64)) :i64 (+ n 1))
(defn fold ((n :i64) (acc :i64)) :i64
    (if (< 0 n) (fold (- n 1) (+ acc n)) acc))
(defn bits ((n :i64)) :i64 (bit-and (bit-or (bit-xor n -9223372036854775808) 2) 65535))
(defn rem ((n :i64)) :i64 (word_rem n 5))
(defn quot ((n :i64)) :i64 (word_div n 5))
LXS
    cat > "$output/lower_entry.lxs" <<'LXS'
(load "lower_base.lxs")
(defn keep () :i64 -9223372036854775808)
(defn calc ((n :i64)) :i64
    (if (= (fold 4 0) 10) (* (bits (if (< n 0) (bump n) n)) (+ (quot 10) (rem 8))) -3))
LXS
    bash "$root/build-closed-source-assembly.sh" --closed-library lower_entry.lxs "$bootstrap" "$work/reference.S" \
        "$output/lower_entry.lxs" "$output/lower_base.lxs"
    "$llvm/aarch64-linux-android26-clang" -static -nostdlib -Wl,--no-undefined,-e,0 "$work/reference.S" -o "$work/reference"
    "$llvm/llvm-objcopy" --dump-section ".text=$output/lower_reference.text" "$work/reference"
    sed "s@TEST_OUTPUT/@$output/@g" > "$output/lower-probe.S" <<'ASM'
.section .rodata
.macro raw label, value
    .p2align 3
\label:
    .ascii "\value"
\label\()_end:
.endm
.macro snap label, path
    .p2align 3
\label:
    .incbin "\path"
\label\()_end:
.endm
raw entry_name,lower_entry.lxs
raw base_name,lower_base.lxs
snap entry_source,TEST_OUTPUT/lower_entry.lxs
snap base_source,TEST_OUTPUT/lower_base.lxs
snap expected,TEST_OUTPUT/lower_reference.text
 .p2align 3
wrong_source:
    .ascii "(load \"lower_base.lxs\") (defn wrong () :i64 (bump))"
wrong_source_end:
.p2align 3
effect_source:
    .ascii "(defn effect () :i64 (host-read \"/outside\"))"
effect_source_end:
.p2align 3
shadow_source:
    .ascii "(defn shadow ((word_div :i64)) :i64 (word_div 1 2))"
shadow_source_end:
.p2align 3
ambiguous_source:
    .ascii "(load \"lower_base.lxs\") (defn bump () :i64 3)"
ambiguous_source_end:
.section .data.rel.ro,"aw",%progbits
.macro row name, source
    .quad \name,\name\()_end-\name,\source,\source\()_end-\source
.endm
.p2align 3
sources:
    row entry_name,entry_source
    row base_name,base_source
    .zero 960
 .p2align 3
wrong:
    row entry_name,wrong_source
    row base_name,base_source
    .zero 960
.p2align 3
effect:
    row entry_name,effect_source
    .zero 992
.p2align 3
shadowed:
    row entry_name,shadow_source
    .zero 992
.p2align 3
ambiguous:
    row entry_name,ambiguous_source
    row base_name,base_source
    .zero 960
.bss
.p2align 3
code:
    .zero 32776
exports:
    .zero 13320
.text
.global main
.macro reject table,n,expected_status,failure
    adrp x0,\table
    add x0,x0,:lo12:\table
    mov x1,#\n
    mov x2,#0
    adrp x3,code
    add x3,x3,:lo12:code
    adrp x4,exports
    add x4,x4,:lo12:exports
    mov x9,#90
    str x9,[x3]
    str x9,[x4]
    bl laxis_reader_closed_library_owner_lower_snapshot_set
    mov x9,#\expected_status
    cmp x0,x9
    b.ne 0f
    adrp x3,code
    add x3,x3,:lo12:code
    adrp x4,exports
    add x4,x4,:lo12:exports
    ldr x8,[x3]
    ldr x9,[x4]
    cmp x8,#90
    b.ne 0f
    cmp x9,#90
    b.eq 1f
0:
    mov x0,#\failure
    b finish
1:
.endm
main:
    stp x29,x30,[sp,#-16]!
    mov x29,sp
    adrp x0,sources
    add x0,x0,:lo12:sources
    mov x1,#2
    mov x2,#0
    adrp x3,code
    add x3,x3,:lo12:code
    adrp x4,exports
    add x4,x4,:lo12:exports
    bl laxis_reader_closed_library_owner_lower_snapshot_set
    cbnz x0,error
    adrp x3,code
    add x3,x3,:lo12:code
    adrp x4,expected
    add x4,x4,:lo12:expected
    ldr x8,[x3],#8
    ldr x9,=(expected_end-expected)/4
    cmp x8,x9
    b.ne length
    mov x10,#0
loop:
    cbz x8,ok
    ldr x12,[x3],#8
    ldr w13,[x4],#4
    cmp x12,x13
    b.ne different
    add x10,x10,#1
    sub x8,x8,#1
    b loop
ok:
    adrp x4,exports
    add x4,x4,:lo12:exports
    ldr x9,[x4]
    cmp x9,#7
    b.ne bad_exports
    ldp x8,x9,[x4,#8]
    cmp x8,#1
    b.ne bad_exports
    cmp x9,#1
    b.ne bad_exports
    ldp x8,x9,[x4,#24]
    cmp x8,#0
    b.ne bad_exports
    cmp x9,#4
    b.ne bad_exports
    ldr w9,[x4,#40]
    ldr w8,=0x706d7562
    cmp w9,w8
    b.ne bad_exports
    reject wrong,2,-55,201
    reject effect,1,-54,202
    reject shadowed,1,-52,203
    reject ambiguous,2,-52,204
    mov x0,#0
    b finish
error:
    neg x0,x0
    b finish
bad_exports:
    mov x0,#249
    b finish
length:
    mov x0,#250
    b finish
different:
    add x0,x10,#1
finish:
    ldp x29,x30,[sp],#16
    ret
.ltorg
.section .note.GNU-stack,"",%progbits
ASM
    exit
fi
if [[ ${1:-} == --emit-closed-library-owner-fixture ]]; then
    (( $# == 3 )) || { echo 'Usage: --emit-closed-library-owner-fixture LAXIS_BOOTSTRAP EXISTING_OUTPUT_DIR' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    output=$(realpath -- "$3")
    [[ -d "$output" ]]
    # Relink the production ARM64 Studio CLI seed with owner + fixture
    # instead of studio-cli.c.o. The probe calls real production native reader
    # and bare worker arena, never the Studio interpreter or Android startup.
    bash "$root/build-standalone-aot-envelope-assembly.sh" --closed-library-owner "$bootstrap" "$output/owner.S"
    cat > "$output/owner-probe.S" <<'ASM'
.section .rodata
.macro raw label, value
    .p2align 3
\label:
    .ascii "\value"
\label\()_end:
.endm
raw entry_name,entry.lxs
raw base_name,base.lxs
raw left_name,left.lxs
raw right_name,right.lxs
.p2align 3
entry_source:
    .ascii "(load \"left.lxs\") (load \"right.lxs\") (defn answer () :i64 (+ (left 3) (right 2)))"
entry_source_end:
.p2align 3
base_source:
    .ascii "; café\r\n(defn step ((n :i64)) :i64 (+ n 1))\r\n"
base_source_end:
.p2align 3
left_source:
    .ascii "(load \"\\u0062ase.lxs\") (defn left ((n :i64)) :i64 (step n))"
left_source_end:
.p2align 3
right_source:
    .ascii "(load \"base.lxs\") (defn right ((n :i64)) :i64 (step n))"
right_source_end:
.p2align 3
bad_source:
    .ascii "(defn answer () :i64 3) (load \"left.lxs\")"
bad_source_end:
.p2align 3
cycle_source:
    .ascii "(load \"entry.lxs\") (defn step ((n :i64)) :i64 n)"
cycle_source_end:
.p2align 3
effect_source:
    .ascii "(host-read \"/outside\")"
effect_source_end:
 .p2align 3
invalid_utf8:
    .byte 255
invalid_utf8_end:
.section .data.rel.ro,"aw",%progbits
.macro row name, source
    .quad \name,\name\()_end-\name,\source,\source\()_end-\source
.endm
.p2align 3
good:
    row entry_name,entry_source
    row right_name,right_source
    row base_name,base_source
    row left_name,left_source
    .zero 896
.p2align 3
bad:
    row entry_name,bad_source
    row left_name,left_source
    row base_name,base_source
    .zero 928
.p2align 3
cycle:
    row entry_name,entry_source
    row right_name,right_source
    row base_name,cycle_source
    row left_name,left_source
    .zero 896
.p2align 3
effect:
    row entry_name,effect_source
    .zero 992
 .p2align 3
duplicate:
    row entry_name,entry_source
    row left_name,left_source
    row left_name,left_source
    row base_name,base_source
    .zero 896
.p2align 3
utf8:
    row entry_name,invalid_utf8
    .zero 992
.bss
.p2align 3
published:
    .zero 8968
.text
.global main
.macro start table, count, status, failure
    adrp x0,\table
    add x0,x0,:lo12:\table
    mov x1,#\count
    mov x2,#0
    adrp x3,published
    add x3,x3,:lo12:published
    mov x9,#90
    str x9,[x3]
    bl laxis_reader_closed_library_owner_plan_snapshot_set
    mov x10,#\status
    cmp x0,x10
    b.eq 1f
    mov x0,#\failure
    b end
1:
    adrp x3,published
    add x3,x3,:lo12:published
.endm
.macro expect_word offset,value,fail
    ldr x9,[x3,#\offset]
    cmp x9,#\value
    b.eq 1f
    mov x0,#\fail
    b end
1:
.endm
main:
    stp x29,x30,[sp,#-16]!
    mov x29,sp
    start good,4,0,1
    expect_word 0,4,2
    expect_word 8,2,3
    expect_word 288,3,4
    expect_word 312,2,5
    expect_word 568,1,6
    expect_word 848,0,7
    expect_word 856,2,8
    expect_word 864,1,18
    expect_word 872,3,9
    expect_word 880,1,10
    start bad,3,-52,11
    expect_word 0,90,12
    start cycle,4,-56,13
    expect_word 0,90,14
    start effect,1,-52,15
    expect_word 0,90,16
    start good,2,-54,19
    expect_word 0,90,20
    start duplicate,4,-52,21
    expect_word 0,90,22
    start utf8,1,-52,23
    expect_word 0,90,24
    mov x0,#0
end:
    ldp x29,x30,[sp],#16
    ret
.section .note.GNU-stack,"",%progbits
ASM
    exit
fi
if [[ ${1:-} == --verify-signed-scalars ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-signed-scalars CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    run_cli() { timeout 20 "${runner[@]}" "$@"; }
    assert_scalar() {
        local source="$1" expected="$2" base="$3"
        printf '%s\n' "$source" > "$base.lxs"
        [[ -z $(run_cli compile-native "$base.lxs" "$base.lxc") ]]
        [[ $(run_cli run-compiled "$base.lxs" "$base.lxc") == "$expected" ]]
    }
    assert_scalar '(- -19 23)' -42 signed
    assert_scalar '-9223372036854775808' -9223372036854775808 minimum
    assert_scalar '9223372036854775807' 9223372036854775807 maximum
    assert_scalar '(+ 65536 23)' 65559 wide
    assert_scalar '(* (- 19 23) (+ 2 3))' -20 nested
    assert_scalar '(+ 9223372036854775807 1)' -9223372036854775808 wrap
    reject() {
        local status=0
        run_cli "$@" > out 2> error || status=$?
        [[ $status == 1 && ! -s out && -s error ]]
    }
    for form in '(- 1)' '(- 1 2 3)' '(+ 1.5 2)' '9223372036854775808' \
        '(quote (- -19 23))' '(defn typed ((n :i64)) :i64 (- n 2))'; do
        printf '%s\n' "$form" > invalid.lxs
        reject compile-native invalid.lxs invalid.lxc
        [[ ! -e invalid.lxc ]]
    done
    python3 - <<'PYTHON'
import pathlib
import struct
data = pathlib.Path("signed.lxc").read_bytes()
pos = data.index(b"LAXBOX2\n") + 8
source_bytes, = struct.unpack_from("<I", data, pos)
pos += 4 + source_bytes
entry, words, ro, ro_size, rows = struct.unpack_from("<5I", data, pos)
text = pos + 20
fixups = text + words * 4 + ro_size * 4
catalog = [struct.unpack_from("<4I", data, fixups + i * 16) for i in range(rows)]
assert ro > words * 4 and len(data) == fixups + rows * 16
slot = next(i for i, row in enumerate(catalog) if row[0] == 1 and row[2:] == (31, 3))
lane = next(i for i in range(words)
            if struct.unpack_from("<I", data, text + i * 4)[0] & 0xFF800000 == 0xF2800000)
for name, offset, value in [
    ("slot", fixups + slot * 16 + 8, 8),
    ("arity", fixups + slot * 16 + 12, 4),
    ("machine", text + lane * 4, struct.unpack_from("<I", data, text + lane * 4)[0] ^ 32),
]:
    changed = bytearray(data)
    struct.pack_into("<I", changed, offset, value)
    pathlib.Path(name + ".lxc").write_bytes(changed)
PYTHON
    for tampered in slot arity machine; do
        reject run-compiled signed.lxs "$tampered.lxc"
    done
    [[ -z $(ls -A "$TMPDIR") ]]
    echo 'PASS: signed/wide scalar records execute; wrong forms, altered words and slot/arity tampering fail closed'
    exit
fi
if [[ ${1:-} == --verify-boxed-subtraction-veneer ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-boxed-subtraction-veneer LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    imports="$root/android-runtime/native_boxed_restart_imports.lxs"
    fixture="$root/tests/boxed-subtraction-veneer.lxs"
    cat "$root"/integrated/managed/arm64-*.lxs "$root"/integrated/boxed-restart-{link-plan,text-words}.lxs \
        "$root/android-runtime/studio_boxed_selection_preview.lxs" "$fixture" > "$work/driver.lxs"
    "$2" call-task "$work/driver.lxs" sub-veneer-fixture-emit "($(cat "$imports"))" \
        "($(sed '/^(defn sub-veneer-source-bound/,$d' "$fixture"))" > "$work/fixture.S"
    "$3/aarch64-linux-android26-clang" -static -Wl,--no-undefined "$work/fixture.S" \
        "$root/standalone-proof/bionic-test-tls.S" -o "$work/fixture"
    timeout 20 "$4" "$work/fixture"
    echo 'PASS: signed subtraction emits a sealed record; staging preserves legacy padding and rejects an out-of-span slot'
    exit
fi
if [[ ${1:-} == --verify-boxed-wide-moves ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-boxed-wide-moves LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root"/integrated/managed/arm64-*.lxs "$root"/integrated/boxed-restart-{link-plan,text-words}.lxs \
        "$root/android-runtime/studio_boxed_selection_preview.lxs" > "$work/driver.lxs"
    cat >> "$work/driver.lxs" <<'LXS'
(defn certify-movk-line (line)
    (arm64-restart-encode-text-word line nil 0 4 nil))
(defn refused-movk-line? (line)
    (try (do (certify-movk-line line) false) (catch error failure true)))
(defn certify-movk ()
    (let ((good '("    movk x0, #65535, lsl #16"
                  "    movk x0, #65535, lsl #32"
                  "    movk x0, #65535, lsl #48"))
          (bad '("    movk sp, #65535, lsl #16" "    movk x31, #65535, lsl #16"
                 "    movk x0, #65536, lsl #16" "    movk x0, #-1, lsl #16"
                 "    movk x0, #65535, lsl #0" "    movk x0, #65535, lsl #17"
                 "    movk x0, #65535, lsl #64" "    movk x0, #65535")))
        (arm64-require (eq? (length (filter refused-movk-line? bad)) (length bad))
            "Noncanonical movk accepted")
        (let ((artifact (studio-boxed-virtual-timer-preview -42)))
            (arm64-restart-stage-record (at artifact 2)))
        (list true (apply text+ (map (fn (line)
            (text+ ".word " (certify-movk-line line) "\n")) good)))))
LXS
    printf '.text\nmovz x0, #65494\n' > "$work/encoded.S"
    "$2" call-task "$work/driver.lxs" certify-movk >> "$work/encoded.S"
    cat >> "$work/encoded.S" <<'ASM'
    cmn x0, #42
    cset x0, ne
    mov x8, #93
    svc #0
ASM
    sed -i '2i .global _start\n_start:' "$work/encoded.S"
    awk 'BEGIN{n=0} /^\.word /{n++; print "movk x0, #65535, lsl #" n*16; next} {print}' \
        "$work/encoded.S" > "$work/reference.S"
    for mode in encoded reference; do
        "$3/aarch64-linux-android26-clang" -static -nostdlib -Wl,--no-undefined,-e,_start \
            "$work/$mode.S" -o "$work/$mode"
    done
    for mode in encoded reference; do
        "$3/llvm-objcopy" --dump-section ".text=$work/$mode.text" "$work/$mode"
    done
    cmp "$work/encoded.text" "$work/reference.text"
    timeout 20 "$4" "$work/encoded"
    echo 'PASS: canonical wide-move words match Android Clang, execute on ARM64, and reject malformed fields'
    exit
fi
if [[ ${1:-} == --verify-scalar-parity ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-scalar-parity CLI QEMU REFERENCE_INTERPRETER' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    reference=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    expression='(* (* 65535 65535) (* 65535 65535))'
    printf '%s\n' "$expression" > overflow.lxs
    printf '(defn result () (list true (text+ %s)))\n' "$expression" > interpreted.lxs
    timeout 20 "$reference" call-task interpreted.lxs result > interpreted
    timeout 20 "${runner[@]}" compile-native overflow.lxs overflow.lxc
    timeout 20 "${runner[@]}" run-compiled overflow.lxs overflow.lxc > compiled
    # Current i64 arithmetic wraps. Any future arbitrary-precision change
    # must change interpreter and compilation intentionally in the same step.
    printf '%s\n' -1125874137300991 > expected
    cmp compiled interpreted
    cmp compiled expected
    echo 'PASS: compiled and interpreted signed i64 multiplication preserve the same overflow semantics'
    exit
fi
if [[ ${1:-} == --verify-managed-console-named-unit ]]; then
    (( $# == 2 || $# == 4 )) || { echo 'Usage: --verify-managed-console-named-unit LAXIS_BOOTSTRAP [SDK_LLVM_BIN QEMU_AARCH64]' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    {
        while IFS= read -r unit; do
            cat -- "$root/integrated/${unit%.lxc}.lxs"; printf '\n'
        done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$root/integrated/load-compiler.lxs")
        cat -- "$root/integrated/artifact-writer.lxs" \
            "$root/integrated/managed/arm64-aot-owned-catalog.lxs" \
            "$root/integrated/managed/arm64-studio-managed-console-named-compile.lxs" \
            "$root/integrated/managed/arm64-studio-managed-console-named-replay.lxs" \
            "$root/tests/managed-console-named-compile-unit.lxs"
    } > "$work/compiler.lxs"
    "$bootstrap" call-task "$work/compiler.lxs" verify-managed-console-named-compile ""
    "$bootstrap" call-task "$work/compiler.lxs" verify-managed-console-named-image ""
    "$bootstrap" call-task "$work/compiler.lxs" verify-managed-console-named-shapes ""
    if (( $# == 4 )); then
        llvm=$(realpath -- "$3")
        qemu=$(realpath -- "$4")
        {
            for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
                closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
                cat -- "$root/integrated/managed/arm64-$unit.lxs"; printf '\n'
            done
            cat -- "$root/tests/native-managed-console-verify-emitter.lxs"
        } > "$work/frame-compiler.lxs"
        "$bootstrap" call-task "$work/compiler.lxs" emit-managed-console-named-fixed-entries "" > "$work/leaf.lxd"
        "$bootstrap" call-task "$work/frame-compiler.lxs" emit-managed-console-named-frame-unit \
            "$root/tests/managed-console-named-frame-unit.lxs" > "$work/frame.lxd"
        "$llvm/aarch64-linux-android26-clang" -nostdlib -static -Wl,--no-undefined,-e,_start,-z,max-page-size=16384 \
            -x assembler "$work/leaf.lxd" "$work/frame.lxd" -o "$work/named-frame.lxc"
        timeout 12 "$qemu" "$work/named-frame.lxc"
        echo 'PASS: real named ARM64 code reads incoming operands in order; isolated frame refuses wrong arity'
        "$bootstrap" call-task "$work/frame-compiler.lxs" emit-managed-console-named-roots-unit \
            "$root/android-runtime/native_managed_console_named_roots.lxs" \
            "$root/tests/managed-console-named-roots-unit.lxs" > "$work/roots.lxd"
        "$llvm/aarch64-linux-android26-clang" -nostdlib -static -Wl,--no-undefined,-e,_start,-z,max-page-size=16384 \
            -x assembler "$work/roots.lxd" -o "$work/named-roots.lxc"
        timeout 12 "$qemu" "$work/named-roots.lxc"
        echo 'PASS: named owner adapter roots both operands before entry and returns the result in the caller scope'
        "$bootstrap" call-task "$work/frame-compiler.lxs" emit-managed-console-named-cleanup-unit \
            "$root/android-runtime" "$root/tests" > "$work/cleanup.lxd"
        "$llvm/aarch64-linux-android26-clang" -nostdlib -static -Wl,--no-undefined,-e,_start,-z,max-page-size=16384 \
            -x assembler "$work/cleanup.lxd" -o "$work/named-cleanup.lxc"
        timeout 12 "$qemu" "$work/named-cleanup.lxc"
        echo 'PASS: named Console replies release roots and scratch after result adoption fails'
        "$bootstrap" call-task "$work/frame-compiler.lxs" emit-managed-console-named-boxed-unit \
            "$root/android-runtime/native_managed_aot_frame.lxs" \
            "$root/android-runtime/native_managed_console_named_frame.lxs" \
            "$root/tests/managed-console-named-boxed-unit.lxs" > "$work/boxed.lxd"
        "$llvm/aarch64-linux-android26-clang" -nostdlib -static -Wl,--no-undefined,-e,_start,-z,max-page-size=16384 \
            -x assembler "$work/leaf.lxd" "$work/boxed.lxd" -o "$work/named-boxed.lxc"
        timeout 12 "$qemu" "$work/named-boxed.lxc"
        echo 'PASS: actual named frame checks canonical binding and boxed operands and preserves first refusal'
        "$bootstrap" call-task "$work/frame-compiler.lxs" emit-managed-console-named-selector-unit \
            "$root/android-runtime/native_managed_console_named_selector.lxs" \
            "$root/tests/managed-console-named-selector-unit.lxs" > "$work/selector.lxd"
        "$llvm/aarch64-linux-android26-clang" -nostdlib -static -Wl,--no-undefined,-e,_start,-z,max-page-size=16384 \
            -x assembler "$work/leaf.lxd" "$work/selector.lxd" -o "$work/named-selector.lxc"
        timeout 12 "$qemu" "$work/named-selector.lxc"
        echo 'PASS: immutable ARM64 descriptors select all twelve named entries and refuse invalid plans'
        "$bootstrap" call-task "$work/compiler.lxs" emit-managed-console-named-owner-image "" > "$work/owner-image.lxd"
        "$bootstrap" call-task "$work/frame-compiler.lxs" emit-managed-console-named-owner-unit \
            "$root/android-runtime" "$root/tests" > "$work/owner.lxd"
        "$llvm/aarch64-linux-android26-clang" -nostdlib -static -Wl,--no-undefined,-e,_start,-z,max-page-size=16384 \
            -x assembler "$work/leaf.lxd" "$work/owner.lxd" "$work/owner-image.lxd" -o "$work/named-owner.lxc"
        timeout 12 "$qemu" "$work/named-owner.lxc"
        echo 'PASS: combined named owner roots the real result and rejects stale code, wrong arity, plan and binding'
    fi
    exit
fi
if [[ ${1:-} == --verify-managed-console-prelinked-unit ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-managed-console-prelinked-unit LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    managed="$root/integrated/managed"
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    {
        while IFS= read -r unit; do
            cat -- "$root/integrated/${unit%.lxc}.lxs"; printf '\n'
        done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$root/integrated/load-compiler.lxs")
        cat -- "$root/integrated/managed/arm64-studio-managed-console-replay.lxs" \
            "$root/tests/managed-console-prelinked-code-unit.lxs"
    } > "$work/compiler.lxs"
    "$bootstrap" call-task "$work/compiler.lxs" verify-managed-console-prelinked-code no > "$work/replay.lxd"
    "$bootstrap" call-task "$work/compiler.lxs" emit-managed-console-prelinked-probe no > "$work/probe.lxd"
    "$llvm/aarch64-linux-android26-clang" -nostdlib -static -Wl,--no-undefined,-e,_start \
        -x assembler "$work/replay.lxd" "$work/probe.lxd" -o "$work/proof.lxc"
    timeout 12 "$qemu" "$work/proof.lxc"
    echo 'PASS: immutable ARM64 Console addition and subtraction entries and mirrors'
    {
        cat -- "$work/compiler.lxs" "$root/integrated/artifact-writer.lxs" \
            "$managed/arm64-studio-scalar-tree.lxs" "$managed/arm64-aot-owned-catalog.lxs" \
            "$managed/arm64-aot-owned-plan.lxs" "$managed/arm64-aot-owned-compact-set.lxs" \
            "$managed/arm64-studio-managed-console-compile.lxs" "$root/tests/managed-console-operation-unit.lxs"
    } > "$work/operation.lxs"
    "$bootstrap" call-task "$work/operation.lxs" verify-managed-console-operation no
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/native-managed-console-verify-emitter.lxs"
    } > "$work/owner.lxs"
    "$bootstrap" call-task "$work/owner.lxs" emit-managed-console-owner-operation-unit \
        "$root/android-runtime/native_managed_console_verify.lxs" \
        "$root/android-runtime/native_managed_console_replay.lxs" \
        "$root/android-runtime/native_managed_console_publish.lxs" \
        "$root/tests/managed-console-owner-operation-unit.lxs" > "$work/owner.lxd"
    "$llvm/aarch64-linux-android26-clang" -nostdlib -static -Wl,--no-undefined,-e,_start,-z,max-page-size=16384 \
        -x assembler "$work/owner.lxd" -o "$work/owner.lxc"
    code=0
    timeout 12 "$qemu" "$work/owner.lxc" || code=$?
    if (( code != 0 )); then echo "FAIL: tagged owner result unit (exit $code)" >&2; exit "$code"; fi
    echo 'PASS: tagged owner verifies results, selects matching code, and encodes build artifacts'
    "$bootstrap" call-task "$work/owner.lxs" emit-managed-console-multiply-frame-unit \
        "$root/android-runtime/native_managed_aot_frame.lxs" \
        "$root/tests/managed-console-multiply-frame-unit.lxs" > "$work/frame.lxd"
    "$llvm/aarch64-linux-android26-clang" -nostdlib -static -Wl,--no-undefined,-e,_start,-z,max-page-size=16384 \
        -x assembler "$work/frame.lxd" -o "$work/frame.lxc"
    code=0
    timeout 12 "$qemu" "$work/frame.lxc" || code=$?
    if (( code != 0 )); then echo "FAIL: boxed multiplication frame unit (exit $code)" >&2; exit "$code"; fi
    echo 'PASS: guarded boxed signed multiplication frame and refusal paths'
    exit 0
fi
if [[ ${1:-} == --verify-managed-set-unit ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-managed-set-unit LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    fixture="$root/tests/aot-managed-set-fixture.lxs"
    {
        while IFS= read -r unit; do
            cat -- "$root/integrated/${unit%.lxc}.lxs"; printf '\n'
        done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$root/integrated/load-compiler.lxs")
        cat -- "$root/integrated/artifact-writer.lxs" "$managed/arm64-studio-scalar-tree.lxs" \
            "$managed/arm64-aot-owned-catalog.lxs" "$root/tests/aot-managed-replay-prelinked.lxs" "$fixture"
        printf '%s\n' '(defn studio-source-forms (source) (list true (managed-set-test-source-rows source 0)))'
    } > "$work/data-compiler.lxs"
    "$bootstrap" call-task "$work/data-compiler.lxs" managed-set-test-data no > "$work/data.lxd"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$fixture"
    } > "$work/reader-compiler.lxs"
    "$bootstrap" call-task "$work/reader-compiler.lxs" managed-set-test-emit \
        "$root/android-runtime/native_managed_aot_set.lxs" "$root/android-runtime/native_managed_aot_action.lxs" \
        "$root/standalone-runtime/studio-aot-envelope.lxs" > "$work/reader.lxd"
    "$llvm/aarch64-linux-android26-clang" -static -Wl,--no-undefined,-z,max-page-size=16384 -x assembler \
        "$work/data.lxd" "$work/reader.lxd" "$root/standalone-proof/bionic-test-tls.S" -o "$work/proof.lxc"
    code=0
    timeout 12 "$qemu" "$work/proof.lxc" || code=$?
    if (( code != 0 )); then echo "FAIL: managed authenticated artifact unit (exit $code)" >&2; exit "$code"; fi
    echo 'PASS: authentic mixed add/subtract managed artifacts, refusal paths, and recovery'
    exit 0
fi
if [[ ${1:-} == --verify-studio-preview-jni-units ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-studio-preview-jni-units LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done > "$work/shared.lxs"
    # JNI and the owning session are test doubles. These units do not
    # configure or link Studio and do not require a JVM or an Android app.
    for lane in frame input; do
        cat "$work/shared.lxs" "$root/tests/native-studio-preview-jni-$lane-fixture.lxs" > "$work/$lane.lxs"
        "$bootstrap" call-task "$work/$lane.lxs" "preview-jni-$lane-test-assembly" \
            "$root/android-runtime/studio-preview-jni-$lane.lxs" > "$work/adapter.lxd"
        "$bootstrap" call-task "$work/$lane.lxs" "preview-jni-$lane-test-driver" no > "$work/driver.lxd"
        "$llvm/aarch64-linux-android26-clang" -static -nostdlib -Wl,--no-undefined -x assembler \
            "$work/adapter.lxd" "$work/driver.lxd" -o "$work/$lane.lxc"
        timeout 20 "$qemu" "$work/$lane.lxc"
        printf 'PASS: ARM64 Preview JNI %s unit\n' "$lane"
    done
    exit 0
fi
if [[ ${1:-} == --verify-studio-project-build-cache ]]; then
    (( $# == 2 )) || { echo 'Usage: --verify-studio-project-build-cache LAXIS_BOOTSTRAP' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/android-runtime/studio_project_run_inputs.lxs" \
        "$root/android-runtime/studio_project_build_cache.lxs" \
        "$root/tests/studio-project-build-cache-unit.lxs" > "$work/suite.lxs"
    bootstrap=$(realpath -- "$2")
    "$bootstrap" call-task "$work/suite.lxs" verify-studio-project-build-cache ""
    cat "$root/android-runtime/studio_project_run_inputs.lxs" \
        "$root/android-runtime/studio_project_build_cache.lxs" \
        "$root/android-runtime/studio_project_aot_capture.lxs" \
        "$root/integrated/managed/arm64-aot-owned-catalog.lxs" \
        "$root/tests/studio-project-build-cache-owner-unit.lxs" > "$work/owner.lxs"
    "$bootstrap" call-task "$work/owner.lxs" verify-studio-project-cache-owner ""
    "$bootstrap" call-task "$work/owner.lxs" verify-studio-project-cache-producer ""
    "$bootstrap" call-task "$work/owner.lxs" verify-studio-project-owned-build ""
    "$bootstrap" call-task "$work/owner.lxs" verify-studio-project-linked-session ""
    "$bootstrap" call-task "$work/owner.lxs" verify-studio-project-captured-linked-owner ""
    {
        while IFS= read -r unit; do
            cat -- "$root/integrated/${unit%.lxc}.lxs"
            printf '\n'
        done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$root/integrated/load-compiler.lxs")
        cat "$root/integrated/artifact-writer.lxs" \
            "$root/integrated/managed/arm64-studio-scalar-tree.lxs" \
            "$root/integrated/managed/arm64-aot-owned-catalog.lxs" \
            "$root/integrated/managed/arm64-aot-owned-plan.lxs" \
            "$root/integrated/managed/arm64-aot-owned-compact-set.lxs" \
            "$root/android-runtime/studio_project_run_inputs.lxs" \
            "$root/android-runtime/studio_project_build_cache.lxs" \
            "$root/android-runtime/studio_project_aot_capture.lxs" \
            "$root/tests/aot-owned-catalog.lxs" "$root/tests/studio-project-aot-capture.lxs"
    } > "$work/canonical.lxs"
    "$bootstrap" run "$work/canonical.lxs"
    exit
fi
if [[ ${1:-} == --verify-studio-linked-build-menu ]]; then
    (( $# == 2 )) || { echo 'Usage: --verify-studio-linked-build-menu LAXIS_BOOTSTRAP' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat -- "$root/../../ide/project-linked-build.lxs" \
        "$root/tests/studio-linked-build-menu-unit.lxs" > "$work/fixture.lxs"
    "$bootstrap" call-task "$work/fixture.lxs" studio-linked-build-menu-unit no
    cat -- "$root/../../ide/project-linked-build.lxs" \
        "$root/android-runtime/studio_project_linked_build_route.lxs" \
        "$root/tests/studio-linked-build-route-unit.lxs" > "$work/route.lxs"
    "$bootstrap" call-task "$work/route.lxs" verify-studio-linked-build-route no
    {
        sed -n '/^(defn member[?] /p' "$root/../../android/app/src/main/assets/studio.lxs"
        sed -n '/^(defn ps-field /,/^(defn ps-manifest /{ /^(defn ps-manifest /!p; }' \
            "$root/../../ide/project-system.lxs"
        sed -n '/^(defn ps-unique /p' "$root/../../ide/project-system.lxs"
        cat "$root/android-runtime/studio_project_run_inputs.lxs" \
            "$root/android-runtime/studio_project_linked_build_route.lxs" \
            "$root/tests/studio-linked-build-source-limit-unit.lxs"
    } > "$work/source-limit.lxs"
    "$bootstrap" call-task "$work/source-limit.lxs" verify-studio-linked-build-source-limit ""
    "$bootstrap" call-task "$work/source-limit.lxs" verify-studio-linked-build-saved-dependency ""
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
            standalone-reader-backend closed-source-units closed-callbacks closed-startup closed-boxed-startup; do
            cat -- "$root/integrated/managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/studio-linked-build-route-lowering.lxs"
    } > "$work/lower.lxs"
    "$bootstrap" call-task "$work/lower.lxs" check-linked-route \
        "$root/android-runtime/studio_project_linked_build_route.lxs" > "$work/route.lxd"
    grep -Fq 'bl .Llinked_boxed_105' "$work/route.lxd"
    sed '/^(defn ps-linked-build-submit /,$d' "$root/../../ide/project-linked-build.lxs" > "$work/menu.lxs"
    "$bootstrap" call-task "$work/lower.lxs" check-linked-route "$work/menu.lxs" > "$work/menu.lxd"
    echo 'PASS: Linked Build route lowers to a fixed native compiler call'
    for name in launch-rewrite-exact launch-scalar-definition launch-project-branch \
            launch-project-profile-roots launch-project-data-actions launch-project-command launch-renderer-declarations \
            launch-project-plan-rewrite launch-project-plan launch-project-manifest-status-tree launch-stock-project-module-set-definitions \
            launch-project-streaming-freshness \
            launch-project-manifest-with-status launch-project-manifest-scan-forms \
            launch-project-manifest-with-field-scan launch-project-manifest-with-key-scan \
            launch-helper-name? launch-private-helper-name? launch-class-chain-helper-names \
            launch-class-chain-helper? launch-debug-admission-helper? \
            launch-private-debug-helpers launch-debug-fixture-helpers launch-debug-verified-worker-names \
            launch-debug-verified-route-declarations launch-debug-verified-helpers launch-debug-verified-targets \
            launch-scoped-compiler-helper-index launch-move-preview-helper? launch-helper-plan-lane; do
        awk -v name="$name" '
            /^[(]defn / { taking = ($2 == name); if (taking) found++ }
            taking && /^;/ { taking = 0 }
            taking { print }
            END { if (found != 1) exit 2 }
        ' "$root/build-native-workspace-seed-assembly.sh" >> "$work/lower.lxs"
    done
    cp "$root/../../ide/project-linked-build.lxs" "$work/linked-build-menu.lxs"
    cp "$root/android-runtime/studio_project_linked_build_route.lxs" "$work/linked-build-route.lxs"
    (cd "$work"; "$bootstrap" call-task lower.lxs check-linked-selection \
        "$root/../../android/app/src/main/assets/studio.lxs")
    "$bootstrap" call-task "$work/lower.lxs" verify-studio-helper-label-ranges
    cp "$root/android-runtime/studio_debug_verified_live.lxs" "$work/debug-verified-route.lxs"
    (cd "$work"; "$bootstrap" call-task lower.lxs verify-studio-verified-debug-labels)
    "$bootstrap" call-task "$work/lower.lxs" check-streaming-freshness-lowering \
        "$root/android-runtime/studio_project_run_inputs.lxs" > "$work/streaming-freshness.lxd"
    [[ $(grep -c 'bl laxis_native_studio_workspace_source_matches' "$work/streaming-freshness.lxd") == 2 ]]
    if grep -Fq 'bl laxis_native_studio_workspace_snapshot_read' "$work/streaming-freshness.lxd"; then
        echo 'Freshness checks still allocate a copy of the saved text' >&2
        exit 1
    fi
    echo 'PASS: both stock freshness paths lower to the bounded saved-byte comparison'
    sed -n '/^(defn launch-origin-forms /,/^(defn launch-origin-assembly /{
        /^(defn launch-origin-assembly /!p;
    }' "$root/build-native-workspace-seed-assembly.sh" >> "$work/lower.lxs"
    "$bootstrap" call-task "$work/lower.lxs" check-origin-source-lowering \
        "$root/../../android/app/src/main/assets/studio.lxs" > "$work/origin-source.lxd"
    [[ $(grep -c 'bl laxis_native_studio_workspace_bundled_source_matches' "$work/origin-source.lxd") == 1 ]]
    if grep -Fq 'bl laxis_native_studio_workspace_read' "$work/origin-source.lxd"; then
        echo 'Cold Studio source selection still copies the saved IDE source' >&2
        exit 1
    fi
    echo 'PASS: cold Studio selects the packaged IDE source with a bounded byte comparison'
    "$bootstrap" call-task "$work/lower.lxs" real-plan-projection \
        "$root/../../android/app/src/main/assets/studio.lxs" > "$work/planner.lxs"
    "$bootstrap" call-task "$work/lower.lxs" emit-stock-project-run-scope \
        "$root/android-runtime/studio_scalar_run.lxs" > "$work/stock-project-run.lxs"
    cat "$work/planner.lxs" "$root/android-runtime/studio_project_run_inputs.lxs" \
        "$work/stock-project-run.lxs" "$root/android-runtime/studio_project_linked_build_route.lxs" \
        "$root/../../tests/studio_project_run_receipt_real_plan.lxs" > "$work/receipt.lxs"
    "$bootstrap" run "$work/receipt.lxs"
    "$bootstrap" call-task "$work/lower.lxs" emit-project-scan-units \
        "$root/../../android/app/src/main/assets/studio.lxs" > "$work/manifest-scan.lxs"
    "$bootstrap" run "$root/../../lib/sequence.lxs" "$root/../../ide/project-system.lxs" \
        "$work/manifest-scan.lxs" "$root/../../tests/project_manifest_w10.lxs" \
        "$root/tests/studio-project-manifest-scan-unit.lxs"
    echo 'PASS: projected manifest lookup and validation preserve data and shape checks'
    exit 0
fi
if [[ ${1:-} == --verify-project-linked-child-unit || ${1:-} == --verify-project-linked-stage-unit ||
      ${1:-} == --verify-project-linked-boxed-unit ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-project-linked-{child,stage,boxed}-unit LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    managed="$root/integrated/managed"
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    variant=${1#--verify-project-linked-}
    variant=${variant%-unit}
    fixture=project-linked-$variant-unit
    main=linked_${variant}_unit_main
    component=native_project_linked_catalogue_child
    [[ $variant != stage ]] || component=native_project_linked_build_stage
    [[ $variant != boxed ]] || component=native_project_linked_build_boxed
    extra=()
    [[ $variant != boxed ]] || extra=("$root/standalone-runtime/value-arena.S")
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat <<'LXS'
(defn emit-linked-unit (path main boxed)
    (list true (text+
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file path) "\n)"))
            (append '((native_buffer_capability 0 ""))
                (if (eq? boxed "boxed")
                    '((pco_cons 3 "laxis_arena_cons") (pco_scalar 3 "laxis_arena_scalar")
                      (pco_car 2 "laxis_arena_car") (pco_cdr 2 "laxis_arena_cdr")
                      (pco_payload 2 "laxis_arena_scalar_payload"))
                    nil)))
        ; Unused text-related branches in the assembly arena reference the
        ; C ABI memmove. These tests fail if it is ever reached.
        (if (eq? boxed "boxed") ".text\n.global memmove\nmemmove:\n    brk #0\n" "")
        ".text\n.global _start\n_start:\n"
        "    bl laxis_reader_" main "\n    mov x8,#93\n    svc #0\n")))
LXS
    } > "$work/emitter.lxs"
    cat "$root/android-runtime/$component.lxs" \
        "$root/tests/$fixture.lxs" > "$work/fixture.lxs"
    "$bootstrap" call-task "$work/emitter.lxs" emit-linked-unit "$work/fixture.lxs" "$main" "$variant" > "$work/fixture.lxd"
    "$llvm/aarch64-linux-android26-clang" -nostdlib -static -Wl,--no-undefined \
        -x assembler "$work/fixture.lxd" "${extra[@]}" -o "$work/fixture.lxc"
    code=0
    timeout 12 "$qemu" "$work/fixture.lxc" || code=$?
    if (( code != 0 )); then echo "FAIL: Linked Build $variant (exit $code)" >&2; exit "$code"; fi
    if [[ $variant == stage ]]; then
        echo 'PASS: Linked Build fails closed on compiler, stale lease, cleanup and sink rejection'
    elif [[ $variant == boxed ]]; then
        echo 'PASS: Linked Build boxes exact octets and rolls back incomplete output'
    else
        echo 'PASS: Linked Build child forwards only copied inputs and closes on success or failure'
    fi
    exit 0
fi
if [[ ${1:-} == --verify-native-startup-initializer-unit ]]; then
    (( $# == 5 )) || { echo 'Usage: --verify-native-startup-initializer-unit LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64 STUDIO_BUILD_DIR' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    build=$(realpath -- "$5")
    managed="$root/integrated/managed"
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/native-activation-transaction-emitter.lxs"
    } > "$work/fixture-compiler.lxs"
    bash "$root/build-closed-source-assembly.sh" --startup-data - "$bootstrap" \
        "$work/startup.lxd" "$root/tests/native_startup_initializer_source.lxs"
    "$bootstrap" call-task "$work/fixture-compiler.lxs" emit-initializer-probe \
        "$root/tests/native-startup-initializer-unit.lxs" > "$work/probe.lxd"
    "$llvm/aarch64-linux-android26-clang" -static -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
        -x assembler "$work/probe.lxd" "$work/startup.lxd" "$root/standalone-proof/bionic-test-tls.S" \
        -x none -Wl,--start-group "$build/liblaxis_android_native_callables.a" \
        "$build/liblaxis_android_runtime_bindings.a" "$build/liblaxis_android_data_activation.a" \
        "$build/liblaxis_android_linked_calls.a" -Wl,--end-group -o "$work/probe.lxc"
    code=0
    timeout 15 "$qemu" "$work/probe.lxc" || code=$?
    if (( code != 0 )); then echo "FAIL: compiled startup initializer unit (exit $code)" >&2; exit "$code"; fi
    echo 'PASS: compiled initializer publishes 42, refuses use outside activation, and rolls back after a later initializer refusal'
    exit 0
fi
if [[ ${1:-} == --verify-native-activation-transaction-unit ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-native-activation-transaction-unit LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    managed="$root/integrated/managed"
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend \
            closed-source-units closed-callbacks closed-startup closed-boxed-startup; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/native-activation-transaction-emitter.lxs" \
            "$root/tests/native-startup-alias-unit.lxs"
    } > "$work/fixture-compiler.lxs"
    "$bootstrap" call-task "$work/fixture-compiler.lxs" verify-native-startup-alias-unit
    bash "$root/build-standalone-activation-data-assembly.sh" "$bootstrap" "$work/activation.lxd"
    "$bootstrap" call-task "$work/fixture-compiler.lxs" emit-native-activation-transaction-unit \
        "$root/tests/native-activation-transaction-unit.lxs" > "$work/fixture.lxd"
    "$llvm/aarch64-linux-android26-clang" -nostdlib -static -Wl,--no-undefined,-e,_start,-z,max-page-size=16384 \
        -x assembler "$work/activation.lxd" "$work/fixture.lxd" -o "$work/proof.lxc"
    code=0
    timeout 12 "$qemu" "$work/proof.lxc" || code=$?
    if (( code != 0 )); then echo "FAIL: native activation transaction unit (exit $code)" >&2; exit "$code"; fi
    echo 'PASS: native activation commit, rollback, error precedence, and scope-row boundaries'
    "$bootstrap" call-task "$work/fixture-compiler.lxs" emit-native-activation-storage-unit \
        "$root/tests/native-activation-storage-unit.lxs" > "$work/storage.lxd"
    "$llvm/aarch64-linux-android26-clang" -static -Wl,--no-undefined,-z,max-page-size=16384 \
        -x assembler "$work/activation.lxd" "$work/storage.lxd" \
        "$root/android-runtime/runtime-bindings-generated.S" "$root/standalone-runtime/value-arena.S" \
        "$root/android-runtime/linked-calls-generated.S" "$root/android-runtime/linked-function-slots.S" \
        "$root/standalone-proof/bionic-test-tls.S" -o "$work/storage.lxc"
    code=0
    timeout 12 "$qemu" "$work/storage.lxc" || code=$?
    if (( code != 0 )); then echo "FAIL: native activation storage unit (exit $code)" >&2; exit "$code"; fi
    echo 'PASS: real native activation rollback restores bindings and arena counters; activated primitive alias executes'
    exit 0
fi
if [[ ${1:-} == --verify-closed-library-activation ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-closed-library-activation LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cd "$work"
    cat > maths.lxs <<'LXS'
(defn bump ((n :i64)) :i64 (+ n 1))
LXS
    cat > entry.lxs <<'LXS'
(load "maths.lxs")
(defn keep () :i64 -9223372036854775808)
(defn change ((n :i64)) :i64 (bump n))
(defn sum ((a :i64) (b :i64) (c :i64) (d :i64) (e :i64) (f :i64) (g :i64) (h :i64)) :i64
    (+ a (+ b (+ c (+ d (+ e (+ f (+ g h))))))))
LXS
    clang="$llvm/aarch64-linux-android26-clang"
    writer="$root/build-closed-source-assembly.sh"
    write_fixture() {
        local destination="$1"; shift
        bash "$writer" --closed-library-envelope-fixture entry.lxs "$bootstrap" payload.S "$@"
        "$clang" -c payload.S -o payload.o
        "$llvm/llvm-objcopy" --dump-section ".rodata.laxlib=$destination" payload.o
    }
    write_fixture canonical.lxc maths.lxs entry.lxs
    write_fixture independent.lxc entry.lxs maths.lxs
    cp canonical.lxc altered.lxc
    size=$(wc -c <canonical.lxc)
    printf '\000' | dd of=altered.lxc bs=1 seek="$((size - 1))" conv=notrunc status=none
    text_bytes=$((4 * $(od -An -j20 -N4 -tu4 canonical.lxc)))
    bash "$root/build-standalone-aot-envelope-assembly.sh" --closed-library-activation "$bootstrap" activation.S
    cat > probe.S <<'ASM'
.section .rodata
.macro snapshot prefix, path
    .p2align 3
\prefix:
    .incbin "\path"
\prefix\()_end:
.endm
snapshot trusted,canonical.lxc
snapshot independent,independent.lxc
snapshot altered,altered.lxc
.macro string prefix, value
    .p2align 3
\prefix:
    .ascii "\value"
\prefix\()_end:
.endm
string keep,keep
string change,change
string sum,sum
string bump,bump
string invalid,Change
string short,chang
.data
.p2align 3
args:
    .quad 0,0,9,2,3,4,5,6,7,8
.bss
.p2align 3
workspace:
    .zero 320
.text
.global main
.macro check candidate, canon, export, count, status, result, failure
    adrp x6,args
    add x6,x6,:lo12:args
    mov x8,#\count
    str x8,[x6]
    mov x8,#123
    str x8,[x6,#8]
    adrp x0, \candidate
    add x0,x0,:lo12:\candidate
    ldr x1,=\candidate\()_end-\candidate
    adrp x2, \canon
    add x2,x2,:lo12:\canon
    ldr x3,=\canon\()_end-\canon
    adrp x4, \export
    add x4,x4,:lo12:\export
    ldr x5,=\export\()_end-\export
    adrp x7,workspace
    add x7,x7,:lo12:workspace
    bl laxis_reader_closed_library_owner_activate
    mov x10,#\status
    cmp x0,x10
    b.ne 0f
    adrp x6,args
    add x6,x6,:lo12:args
    ldr x9,[x6,#8]
    ldr x10,=\result
    cmp x9,x10
    b.eq 1f
0:
    mov x0,#\failure
    b finish
1:
.endm
main:
    stp x29,x30,[sp,#-16]!
    mov x29,sp
    check independent,trusted,keep,0,0,0x8000000000000000,1
    check independent,trusted,change,1,0,10,2
    check independent,trusted,sum,8,0,44,3
    check independent,trusted,sum,9,-55,123,10
    check independent,trusted,change,0,-55,123,4
    check independent,trusted,bump,1,-54,123,5
    check independent,trusted,short,1,-54,123,6
    check independent,trusted,invalid,1,-52,123,7
    check altered,trusted,change,1,-51,123,8
    check trusted,trusted,change,1,-52,123,9
    mov x0,#0
finish:
    ldp x29,x30,[sp],#16
    ret
.ltorg
.section .note.GNU-stack,"",%progbits
ASM
    "$clang" -static -Wl,--no-undefined activation.S probe.S "$root/standalone-proof/bionic-test-tls.S" -o proof
    timeout 15 "$qemu" -strace ./proof 2> trace
    [[ $(grep -Ec " mmap\(NULL,$text_bytes,PROT_READ\|PROT_WRITE," trace) == 3 ]]
    [[ $(grep -Ec " mprotect\([^,]+,$text_bytes,(PROT_EXEC\|PROT_READ|PROT_READ\|PROT_EXEC)\)" trace) == 3 ]]
    [[ $(grep -Ec " munmap\([^,]+,$text_bytes\)" trace) == 3 ]]
    if grep -Eq 'PROT_WRITE.*PROT_EXEC|PROT_EXEC.*PROT_WRITE' trace; then
        echo 'Unexpected simultaneously writable and executable mapping' >&2; exit 1
    fi
    echo 'PASS: trusted typed-library exports execute with 0/1/8 args through a verified RW-to-RX transition; invalid selection and untrusted artifacts never map'
    exit
fi
if [[ ${1:-} == --verify-closed-library-envelope ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-closed-library-envelope LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cd "$work"
    mkdir alt
    printf '; café\r\n(defn bump ((n :i64)) :i64 (+ n 1))\r\n' > base.lxs
    printf '; cafè\r\n(defn bump ((n :i64)) :i64 (+ n 1))\r\n' > alt/base.lxs
    printf '(load "base.lxs")\n(defn answer () :i64 (bump 8))\n' > entry.lxs
    clang="$llvm/aarch64-linux-android26-clang"
    writer="$root/build-closed-source-assembly.sh"
    write_fixture() {
        local destination="$1"; shift
        bash "$writer" --closed-library-envelope-fixture entry.lxs "$bootstrap" payload.S "$@"
        "$clang" -c payload.S -o payload.o
        "$llvm/llvm-objcopy" --dump-section ".rodata.laxlib=$destination" payload.o
    }
    write_fixture canonical.lxc base.lxs entry.lxs
    write_fixture independent.lxc entry.lxs base.lxs
    write_fixture edited.lxc entry.lxs alt/base.lxs
    cmp canonical.lxc independent.lxc
    [[ $(wc -c < canonical.lxc) == "$(wc -c < edited.lxc)" ]]
    base_size=$(wc -c < base.lxs)
    # Unit zero starts at byte 24. It has an 8-byte basename, one
    # export, and no deps. Check the original UTF-8/CRLF bytes exactly.
    dd if=canonical.lxc bs=1 skip=48 count="$base_size" status=none | cmp base.lxs -
    u32_edit() {
        local value="$1" offset="$2" dest="$3"
        cp canonical.lxc "$dest"
        printf "\\$(printf '%03o' "$value")" |
            dd of="$dest" bs=1 seek="$offset" conv=notrunc status=none
    }
    package_size=$(wc -c < canonical.lxc)
    u32_edit 0 16 bad_root.lxc
    u32_edit 2 "$((48 + base_size + 8))" bad_aligned.lxc
    u32_edit 2 "$((48 + base_size + 4))" altered_arity.lxc
    entry_size=$(wc -c < entry.lxs)
    u32_edit 1 "$((48 + base_size + 16 + 16 + 9 + entry_size))" bad_edge.lxc
    u32_edit 0 "$((package_size - 1))" altered_code.lxc
    head -c -1 canonical.lxc > truncated.lxc
    bash "$root/build-standalone-aot-envelope-assembly.sh" --closed-library-verify "$bootstrap" verify.S
    cat > probe.S <<'ASM'
.section .rodata
.macro snapshot prefix, path
    .p2align 3
\prefix:
    .incbin "\path"
\prefix\()_end:
.endm
snapshot trusted,canonical.lxc
snapshot same,independent.lxc
snapshot edited,edited.lxc
snapshot root,bad_root.lxc
snapshot offset,bad_aligned.lxc
snapshot arity,altered_arity.lxc
snapshot cycle,bad_edge.lxc
snapshot changed,altered_code.lxc
snapshot truncated,truncated.lxc
.bss
.p2align 3
workspace:
    .zero 320
.text
.global _start
.macro check candidate, canon, expected, failure
    adrp x0, \candidate
    add x0,x0,:lo12:\candidate
    ldr x1,=\candidate\()_end-\candidate
    adrp x2, \canon
    add x2,x2,:lo12:\canon
    ldr x3,=\canon\()_end-\canon
    adrp x4,workspace
    add x4,x4,:lo12:workspace
    bl laxis_reader_closed_library_envelope_verify
    mov x10,#\expected
    cmp x0,x10
    b.eq 1f
    mov x0,#\failure
    b finish
1:
.endm
_start:
    check same,trusted,0,1
    check edited,trusted,-51,2
    check arity,trusted,-51,3
    check changed,trusted,-51,4
    check root,trusted,-52,5
    check offset,trusted,-52,6
    check cycle,trusted,-52,7
    check truncated,trusted,-52,8
    check trusted,trusted,-52,9
    mov x0,#0
finish:
    mov x8,#93
    svc #0
.ltorg
.section .note.GNU-stack,"",%progbits
ASM
    "$clang" -static -nostdlib -Wl,--no-undefined,-e,_start verify.S probe.S -o proof
    timeout 10 "$qemu" ./proof
    echo 'PASS: independently compiled LAXLIB1 snapshots match; ARM64 verifier rejects changed source, exports, machine words, unsafe spans and malformed graphs'
    exit
fi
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
# Exercise the real compiled owner with an independent, non-Studio arena.
# The harness supplies a trusted permit only for isolated temporary 0700 directories.
if [[ ${1:-} == --verify-starter-journal-companion ]]; then
    (( $# == 5 )) || { echo 'Usage: --verify-starter-journal-companion OFFLINE_BOOTSTRAP NDK_CLANG QEMU ARM64_ARCHIVE_DIR' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    repo=$(git -C "$root" rev-parse --show-toplevel)
    bootstrap=$(realpath -e -- "$2")
    clang=$(realpath -e -- "$3")
    qemu=$(realpath -e -- "$4")
    runtime=$(realpath -e -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cd "$work"
    bash "$root/build-native-workspace-seed-assembly.sh" --starter-journal-companion "$bootstrap" owner.S abi.S
    "$clang" --target=aarch64-linux-android26 -c owner.S -o owner.o
    "$clang" --target=aarch64-linux-android26 -c \
        -DLAXIS_STARTER_COMPANION_ONLY -DLAXIS_ENABLE_STARTER_FILESYSTEM -DLAXIS_ENABLE_STARTER_OWNER \
        -DLAXIS_ENABLE_STARTER_OWNER_BRIDGE -DLAXIS_ENABLE_STARTER_JOURNAL_IO -DLAXIS_ENABLE_STARTER_JOURNAL_COMPOSITE \
        -DLAXIS_ENABLE_STARTER_INTENT_DIGEST -DLAXIS_ENABLE_STARTER_OWNER_SERVICE abi.S -o abi.o
    cat > probe.S <<'ASM'
.macro addr reg name
  adrp \reg,\name
  add \reg,\reg,:lo12:\name
.endm
.macro chk code
  mov x28,#\code
  tbnz x0,#63,fail
.endm
.text
.global main
main:
  stp x29,x30,[sp,#-96]!
  stp x19,x20,[sp,#16]
  stp x21,x22,[sp,#32]
  stp x23,x24,[sp,#48]
  stp x25,x26,[sp,#64]
  stp x27,x28,[sp,#80]
  mov x23,x0
  mov x20,x1
  ldr x8,[x20,#8]
  ldrb w21,[x8]
  sub w21,w21,#48
  addr x22,permit
  // Only the harness changes the trusted selection generation.
  cmp x23,#4
  b.ne .Lgeneration_ready
  ldr x8,[x20,#24]
  ldrb w9,[x8]
  cmp w9,#110
  b.ne .Lgeneration_ready
  add x10,x22,#120
  mov w9,#99
  mov w11,#32
.Lgeneration_fill:
  strb w9,[x10],#1
  subs w11,w11,#1
  b.ne .Lgeneration_fill
.Lgeneration_ready:
  addr x24,arena
  addr x25,env
  str x24,[x25]
  mov x0,x24
  mov x1,#0x100000
  mov x2,#16384
  mov x3,#0x40000
  bl laxis_app_arena_init
  chk 10
  mov x0,#-100
  addr x1,ws
  mov x2,#0xc000
  mov x8,#56
  svc #0
  chk 11
  str x0,[x22]
  addr x1,st
  mov x8,#80
  svc #0
  chk 12
  addr x8,st
  ldp x9,x10,[x8]
  stp x9,x10,[x22,#16]
  mov x0,#-100
  addr x1,private_root
  mov x2,#0xc000
  mov x8,#56
  svc #0
  chk 13
  mov x19,x0
  ldr x1,[x22]
  cmp x23,#4
  b.ne .Lprivate_root_selected
  ldr x8,[x20,#24]
  ldrb w9,[x8]
  cmp w9,#114                 // root-alias
  csel x0,x1,x0,eq
.Lprivate_root_selected:
  addr x2,private_journal
  bl laxis_reader_studio_starter_open_private_journal
  chk 14
  mov x0,x19
  ldr x1,[x22]
  add x2,x22,#56
  bl laxis_reader_studio_starter_restore_private_owner
  chk 22
  addr x9,live_root_fd
  str x19,[x9]
  cmp x23,#4
  b.ne .Lstable_owner_ready
  ldr x8,[x20,#24]
  ldrb w9,[x8]
  cmp w9,#109                 // mint-test
  b.ne .Lstable_owner_ready
  addr x0,session_a
  bl laxis_reader_studio_starter_mint_session_generation
  chk 23
  addr x0,session_b
  bl laxis_reader_studio_starter_mint_session_generation
  chk 24
  addr x0,session_a
  addr x1,session_b
  mov x2,#32
  bl memcmp
  cmp w0,#0
  mov x9,#25
  csel x0,x9,xzr,eq
  b exit
.Lstable_owner_ready:
  addr x8,private_journal
  ldp x9,x10,[x8,#8]
  stp x9,x10,[x22,#32]
  ldr x9,[x8]
  str x9,[x22,#8]
  addr x1,command
  ldr x2,=command_end-command
  cmp x23,#4
  b.ne 1f
  ldr x8,[x20,#24]
  ldrb w9,[x8]
  cmp w9,#98
  b.ne .Lnot_bound_argument
  addr x1,bound_command
  ldr x2,=bound_command_end-bound_command
  b 1f
.Lnot_bound_argument:
  cmp w9,#99
  b.ne 1f
  addr x1,changed_command
  ldr x2,=changed_command_end-changed_command
1:
  addr x9,wire_input
  stp x21,x1,[x9]
  str x2,[x9,#16]
  mov x0,x24
  bl laxis_arena_text
  chk 15
  mov x26,x0
  mov x27,xzr
  cbz w21,go
  ldr x1,[x20,#16]
  mov x2,#32
  addr x9,wire_input
  stp x1,x2,[x9,#24]
  mov x0,x24
  bl laxis_arena_text
  chk 16
  mov x27,x0
go:
  ldr x0,[x22]
  mov x1,#0
  mov x2,#0
  mov x3,#0
  mov x4,#0
  addr x5,start_sink
  mov x6,#0
  addr x7,live_owner
  stp xzr,xzr,[sp,#-16]!
  bl laxis_studio_owner_start
  add sp,sp,#16
  chk 20
  addr x9,live_owner
  ldr x0,[x9]
  addr x9,live_context
  stp x0,x25,[x9]
  stp x21,x26,[x9,#16]
  stp x27,x22,[x9,#32]
  mov x10,#0
  cmp x23,#4
  b.ne .Llive_case_ready
  ldr x10,[x20,#24]
  ldrb w10,[x10]
.Llive_case_ready:
  str x10,[x9,#48]
  cmp w10,#117                 // unlocked
  b.eq .Llive_unlocked
  addr x1,live_sink
  addr x2,live_context
  bl laxis_reader_session_owner_starter_scope
  b .Llive_done
.Llive_unlocked:
  addr x2,live_context
  bl live_sink
.Llive_done:
  mov x19,x0
  addr x9,live_owner
  ldr x0,[x9]
  bl laxis_studio_owner_destroy
  chk 21
  addr x9,live_root_fd
  ldr x0,[x9]
  bl laxis_starter_fs_close
  mov x0,x19
  cmp x23,#4
  b.ne .Llive_result
  ldr x10,[x20,#24]
  ldrb w10,[x10]
  cmp w10,#113                 // queued-wire
  b.eq .Lwire_reply
  cmp w10,#122                 // zero-bad
  b.eq .Lwire_invalid
  cmp w10,#117
  b.ne .Llive_check_inode
  cmn x19,#50
  b.ne .Llive_result
  b .Llive_expected_denial
.Llive_check_inode:
  cmp w10,#119                // wrong workspace identity
  b.eq .Llive_expect_identity_error
  cmp w10,#106                // wrong journal identity
  b.ne .Llive_check_hex
.Llive_expect_identity_error:
  cmn x19,#116
  b.ne .Llive_result
  b .Llive_expected_denial
.Llive_check_hex:
  cmp w10,#104                 // hex-invalid
  b.ne .Llive_result
  cmn x19,#13
  b.ne .Llive_result
.Llive_expected_denial:
  mov x0,#0
  b exit
.Lwire_invalid:
  cmn x19,#51
  b.ne .Llive_result
  addr x9,wire_output
  ldr x9,[x9,#16]
  mov x0,#0
  mov x10,#26
  cmp x9,#0
  csel x0,x0,x10,eq
  b exit
.Lwire_reply:
  cbnz x19,.Llive_result
  addr x9,wire_output
  ldp x1,x2,[x9,#8]
  ldr x1,[x9]
  mov x0,#1
  mov x8,#64
  svc #0
  mov x0,#0
  b exit
.Llive_result:
  cmp x0,#0
  b.gt result
  mov x0,#2
  adr x1,integer
  mov x2,x19
  bl dprintf
  mov x0,#17
  b exit
result:
  cmp x23,#4
  b.ne .Lresult_mode
  ldr x9,[x20,#24]
  ldrb w9,[x9]
  cmp w9,#98
  b.eq .Lresult_status
.Lresult_mode:
  cbz w21,issue
.Lresult_status:
  add x9,x24,x19,lsl #5
  ldr x1,[x9,#8]
  b print
issue:
  add x9,x24,x19,lsl #5
  ldp x10,x11,[x9,#8]
  add x9,x24,x10,lsl #5
  ldr x12,[x9,#8]
  cbz x12,fail_issue
  add x9,x24,x11,lsl #5
  ldr x1,[x9,#8]
print:
  mov x0,x24
  bl laxis_arena_text_view
  cbz x0,fail_text
  mov x2,x1
  mov x1,x0
  mov x0,#1
  mov x8,#64
  svc #0
  mov x0,#0
  b exit
fail_issue:
  mov x0,#18
  b exit
fail_text:
  mov x0,#19
  b exit
fail:
  mov x0,x28
exit:
  ldp x27,x28,[sp,#80]
  ldp x25,x26,[sp,#64]
  ldp x23,x24,[sp,#48]
  ldp x21,x22,[sp,#32]
  ldp x19,x20,[sp,#16]
  ldp x29,x30,[sp],#96
  ret
start_sink:
  mov x0,#0
  ret
live_sink:
  stp x19,x20,[sp,#-32]!
  str x30,[sp,#16]
  mov x19,x2
  mov x20,x0
  ldr x9,[x19,#48]
  cmp w9,#108                 // live-bound
  b.eq .Lbound_open
  cmp w9,#98                  // bound-claim
  b.eq .Lbound_open
  cmp w9,#113                 // queued-wire
  b.eq .Lbound_open
  cmp w9,#122                 // zero-bad
  b.eq .Lbound_open
  addr x1,private_journal
  ldr x2,[x19,#16]
  ldr x5,[x19,#40]
  add x3,x5,#56
  add x4,x5,#120
  ldr x9,[x19,#48]
  cmp w9,#104                 // hex-invalid
  b.ne .Lpermit_prepare
  mov w9,#88
  strb w9,[x3]
.Lpermit_prepare:
  cmp w9,#106                 // journal-stale
  b.ne .Lpermit_prepared_args
  ldr x10,[x1,#16]
  eor x10,x10,#1
  str x10,[x1,#16]
.Lpermit_prepared_args:
  bl laxis_reader_studio_starter_prepare_workspace_permit
  cbnz x0,.Lpermit_result
  ldr x5,[x19,#40]
  ldr x2,[x19,#16]
  mov x10,#1
  lsl x10,x10,x2
  ldr x9,[x5,#48]
  cmp x9,x10
  mov x0,#-52
  b.ne .Lpermit_result
  // A stale recorded descriptor is ignored, but an incorrect identity
  // must still fail before it can enter the companion.
  ldr x10,[x5,#8]
  str x10,[x5]
  ldr x9,[x19,#48]
  cmp w9,#119                 // wrong-inode
  b.ne .Lpermit_request
  ldr x10,[x5,#24]
  eor x10,x10,#1
  str x10,[x5,#24]
.Lpermit_request:
  mov x0,x20
  ldr x1,[x19,#8]
  ldr x3,[x19,#24]
  ldr x4,[x19,#32]
  bl laxis_reader_studio_starter_live_workspace_request
  b .Lpermit_result
.Lbound_open:
  addr x9,live_root_fd
  ldr x1,[x9]
  bl laxis_reader_studio_starter_open_workspace_session
  cmp x0,#0
  b.le .Lpermit_result
  str x0,[sp,#24]
  ldr x9,[x19,#48]
  cmp w9,#113
  b.eq .Lbound_wire
  cmp w9,#122
  b.eq .Lbound_wire
  mov x1,x20
  ldr x2,[x19,#8]
  ldp x3,x4,[x19,#16]
  ldr x5,[x19,#32]
  bl laxis_reader_studio_starter_workspace_session_request
  cmp x0,#0
  b.le .Lbound_close
  ldr x9,[x19,#48]
  cmp w9,#98
  b.ne .Lbound_close
  // In the same locked native session, extract the admitted ID from the
  // prepare result and submit it once using that exact generation.
  ldr x2,[x19,#8]
  ldr x9,[x2]
  add x10,x9,x0,lsl #5
  ldp x11,x12,[x10,#8]
  add x10,x9,x11,lsl #5
  ldr x13,[x10,#8]
  cbz x13,.Lbound_bad_reply
  add x10,x9,x12,lsl #5
  ldr x5,[x10,#8]
  ldr x0,[sp,#24]
  mov x1,x20
  mov x3,#1
  ldr x4,[x19,#24]
  bl laxis_reader_studio_starter_workspace_session_request
  b .Lbound_close
.Lbound_wire:
  addr x0,wire_output
  addr x1,wire_bytes
  mov x2,#4096
  bl laxis_studio_wire_init
  addr x2,wire_input
  ldr x9,[x2]
  cmp x9,#2
  b.ne .Lwire_check_bad
  stp xzr,xzr,[x2,#8]
.Lwire_check_bad:
  addr x3,wire_output
  ldr x9,[x19,#48]
  cmp w9,#122
  b.ne .Lwire_send
  mov x9,#4097
  str x9,[x2,#16]
  mov x9,#1
  str x9,[x3,#16]               // exercise clearing a stale reply
.Lwire_send:
  ldr x0,[sp,#24]
  mov x1,x20
  bl laxis_reader_studio_starter_workspace_request_wire
  b .Lbound_close
.Lbound_bad_reply:
  mov x0,#-52
.Lbound_close:
  mov x20,x0
  ldr x0,[sp,#24]
  bl laxis_reader_studio_starter_close_workspace_session
  cmp x0,#0
  csel x0,x20,x0,eq
.Lpermit_result:
  ldr x30,[sp,#16]
  ldp x19,x20,[sp],#32
  ret
.align 3
integer: .asciz "native status %ld\n"
ws: .asciz "workspace"
private_root: .asciz "no-backup"
command: .ascii "(\"counter\" \"LAXIS Counter\" \"org.example.counter\")"
command_end:
bound_command: .ascii "(\"bound-counter\" \"Bound Counter\" \"org.example.boundcounter\")"
bound_command_end:
changed_command: .ascii "(\"counter\" \"Changed Counter\" \"org.example.counter\")"
changed_command_end:
.data
.align 3
permit: .zero 48
.xword 7
.fill 64,1,97
.fill 32,1,98
.bss
.align 3
live_owner: .zero 8
live_root_fd: .zero 8
wire_input: .zero 40
wire_output: .zero 24
wire_bytes: .zero 4096
private_journal: .zero 24
session_a: .zero 32
session_b: .zero 32
live_context: .zero 56
st: .zero 144
env: .zero 18488
.align 3
arena: .zero 0x100000
ASM
    "$clang" --target=aarch64-linux-android26 -c probe.S -o probe.o
    archives=()
    for archive in liblaxis_studio_seed liblaxis_studio_seed_joint_run liblaxis_studio_seed_boxed_restart_abi \
        liblaxis_studio_seed_boxed_restart_abi_relocations liblaxis_studio_seed_preferences liblaxis_android_native_callables \
        liblaxis_android_runtime_bindings liblaxis_android_data_activation liblaxis_android_linked_calls liblaxis_android_loader_frames; do
        archives+=("$runtime/$archive.a")
    done
    "$clang" --target=aarch64-linux-android26 -static -nostdlib++ -Wl,--gc-sections \
        -Wl,--wrap=laxis_studio_launch_services,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64 \
        -o probe.lxc probe.o owner.o abi.o -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm
    mkdir -m700 workspace
    mkdir -m700 workspace/projects
    mkdir -m755 no-backup
    journal=no-backup/laxis-starter-journal
    if "$qemu" ./probe.lxc 0 > rejected.lxd; then exit 1; fi
    [[ ! -e $journal && ! -s rejected.lxd ]]
    chmod 700 no-backup
    if "$qemu" ./probe.lxc 0 unused root-alias > rejected.lxd; then exit 1; fi
    [[ ! -e workspace/laxis-starter-journal && ! -s rejected.lxd ]]
    mkdir -m700 alternate-private
    ln -s ../alternate-private "$journal"
    if "$qemu" ./probe.lxc 0 > rejected.lxd; then exit 1; fi
    [[ -L $journal && ! -s rejected.lxd && -z $(find alternate-private -mindepth 1 -print -quit) ]]
    rm -- "$journal"
    mkdir -m755 "$journal"
    if "$qemu" ./probe.lxc 0 > rejected.lxd; then exit 1; fi
    [[ -z $(find "$journal" -mindepth 1 -print -quit) && ! -s rejected.lxd ]]
    rmdir -- "$journal"
    "$qemu" ./probe.lxc 0 unused mint-test
    owner_record="no-backup/laxis-starter-identity/$(printf '%032d' 0).lxd"
    [[ $(wc -c < "$owner_record") == 64 && $(cat -- "$owner_record") =~ ^[0-9a-f]{64}$ ]]
    cp -- "$owner_record" expected-owner.lxd
    "$qemu" ./probe.lxc 0 unused unlocked
    "$qemu" ./probe.lxc 0 unused wrong-inode
    "$qemu" ./probe.lxc 0 unused hex-invalid
    "$qemu" ./probe.lxc 0 unused journal-stale
    [[ $(stat -c %a "$journal") == 700 ]]
    [[ -z $(find "$journal" -mindepth 1 -print -quit) && ! -e workspace/projects/counter ]]
    echo 'PASS: fixed native starter journal is private; aliases, symlinks, and wrong modes are refused'
    id=$("$qemu" ./probe.lxc 0)
    [[ $id =~ ^[0-9a-f]{32}$ && ! -e workspace/projects/counter && -f "$journal/$id.lxd" ]]
    [[ $("$qemu" ./probe.lxc 2 "$id") == not-started ]]
    [[ $("$qemu" ./probe.lxc 1 "$id" changed) == unauthorized && ! -e workspace/projects/counter ]]
    [[ $("$qemu" ./probe.lxc 1 "$id" next) == unauthorized && ! -e workspace/projects/counter ]]
    [[ $("$qemu" ./probe.lxc 2 "$id") == not-started ]]
    [[ $("$qemu" ./probe.lxc 1 "$id" next) == unauthorized && ! -e workspace/projects/counter ]]
    fresh_id=$("$qemu" ./probe.lxc 0 unused next)
    [[ $fresh_id =~ ^[0-9a-f]{32}$ && $fresh_id != "$id" && -f "$journal/$fresh_id.lxd" ]]
    [[ $("$qemu" ./probe.lxc 1 "$fresh_id" next) == committed ]]
    project=workspace/projects/counter
    [[ -s $project/counter.lxp && -s $project/app.lxd && -s $project/src/project-entry.lxs && -s $project/tests/check-project.lxs ]]
    grep -Fq '(id "org.example.counter")' "$project/app.lxd"
    grep -Fq '(tests ("tests/check-project.lxs"))' "$project/counter.lxp"
    git -C "$repo" show HEAD:examples/standalone-counter/src/counter.lxs > expected-entry.lxs
    cmp -- expected-entry.lxs "$project/src/project-entry.lxs"
    { printf '%s\n' '(load "src/project-entry.lxs")'; git -C "$repo" show HEAD:examples/standalone-counter/tests/counter-tests.lxs; } > expected-tests.lxs
    cmp -- expected-tests.lxs "$project/tests/check-project.lxs"
    before=$(sha256sum -- "$project/app.lxd" "$project/counter.lxp" "$project/src/project-entry.lxs" "$project/tests/check-project.lxs")
    [[ $("$qemu" ./probe.lxc 2 "$fresh_id" next) == committed ]]
    [[ $("$qemu" ./probe.lxc 1 "$fresh_id" next) == unauthorized ]]
    conflict=$("$qemu" ./probe.lxc 0)
    [[ $conflict =~ ^[0-9a-f]{32}$ && $conflict != "$id" ]]
    [[ $("$qemu" ./probe.lxc 1 "$conflict") == not-published ]]
    [[ $before == "$(sha256sum -- "$project/app.lxd" "$project/counter.lxp" "$project/src/project-entry.lxs" "$project/tests/check-project.lxs")" ]]
    [[ ! -e workspace/projects/.laxis-starter-counter ]]
    cmp -- expected-owner.lxd "$owner_record"
    bound_id=$("$qemu" ./probe.lxc 0 unused live-bound)
    [[ $bound_id =~ ^[0-9a-f]{32}$ ]]
    [[ $("$qemu" ./probe.lxc 1 "$bound_id" live-bound) == unauthorized ]]
    [[ $("$qemu" ./probe.lxc 2 "$bound_id" live-bound) == not-started ]]
    [[ $("$qemu" ./probe.lxc 0 unused bound-claim) == committed ]]
    [[ -s workspace/projects/bound-counter/app.lxd && -s workspace/projects/bound-counter/src/project-entry.lxs ]]
    echo 'PASS: the same live starter session can publish; a restarted session can only recover its predecessor'
    wire_result=$("$qemu" ./probe.lxc 0 unused queued-wire)
    wire_id=$(python3 - "$wire_result" <<'PYJSON'
import json,re,sys
assert (reply := json.loads(sys.argv[1]))[0] is True
assert reply[1][0] is True and re.fullmatch(r"[a-f0-9]{32}", reply[1][1])
print(reply[1][1])
PYJSON
    )
    [[ -f "$journal/$wire_id.lxd" ]]
    [[ $("$qemu" ./probe.lxc 1 "$wire_id" queued-wire) == '[true,["unauthorized","No verified starter receipt is available."]]' ]]
    wire_recovered=$("$qemu" ./probe.lxc 2 "$wire_id" queued-wire)
    [[ $wire_recovered == '[true,["not-started",'* ]]
    count_before_bad_wire=$(find "$journal" -maxdepth 1 -type f | wc -l)
    [[ -z $("$qemu" ./probe.lxc 0 unused zero-bad) ]]
    [[ $(find "$journal" -maxdepth 1 -type f | wc -l) == "$count_before_bad_wire" ]]
    echo 'PASS: starter transport copies only JSON replies and clears output on oversized input'
    before_journal_count=$(find "$journal" -maxdepth 1 -type f | wc -l)
    printf '%s' 'broken-owner' > "$owner_record"
    if "$qemu" ./probe.lxc 0 > rejected.lxd; then exit 1; fi
    [[ $(cat -- "$owner_record") == broken-owner && ! -s rejected.lxd ]]
    [[ $(find "$journal" -maxdepth 1 -type f | wc -l) == "$before_journal_count" ]]
    echo 'PASS: owner persists across restarts, session mint changes generation, and corrupt identity cannot issue a request'
    echo 'PASS: native starter permits are single-mode; invalid identity, changed, replayed, and occupied requests do not publish'
    exit
fi
if [[ ${1:-} == --verify-starter-template-native-leaf ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-starter-template-native-leaf LEAF QEMU OFFLINE_BOOTSTRAP' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    leaf=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    bootstrap=$(realpath -- "$4")
    driver="$root/build-native-workspace-seed-assembly.sh"
    task="$root/studio_starter_template_source.lxs"
    revision=$(git -C "$root" rev-parse --verify HEAD^{commit})
    digest=$(sha256sum -- "$leaf")
    digest=${digest%% *}
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cd "$work"
    bash "$driver" --starter-template-source "$bootstrap" reference.lxs
    bash "$driver" --starter-template-source-native "$leaf" "$digest" native.lxs "$qemu"
    cmp reference.lxs native.lxs
    if bash "$driver" --starter-template-source-native "$leaf" "$(printf '%064d' 0)" native.lxs "$qemu"; then exit 1; fi
    cmp reference.lxs native.lxs
    for counter in $'quotes "\\\\\t\r\n\n' $'déjà 你好 😍\n\n' $'control \b\f\001\n' ''; do
        tests=$'tests\n\n'
        printf '%s' "$counter" > counter.lxs
        printf '%s' "$tests" > tests.lxs
        before=0 after=0
        "$bootstrap" call-task "$task" emit-starter-template-source counter.lxs tests.lxs "$revision" > expected.lxs || before=$?
        "$qemu" "$leaf" "$counter" "$tests" "$revision" > actual.lxs || after=$?
        [[ $before == "$after" ]]
        cmp expected.lxs actual.lxs
    done
    reject() {
        if "$qemu" "$leaf" "$@" > actual.lxs; then exit 1; fi
        [[ ! -s actual.lxs ]]
    }
    reject $'invalid \xff' tests "$revision"
    reject $'overlong \xc0\x80' tests "$revision"
    reject $'surrogate \xed\xa0\x80' tests "$revision"
    reject counter tests short
    reject counter tests "$(printf '%064d' 0 | tr 0 g)"
    # Use a disposable Git SHA-256 repo so the real driver authenticates the
    # offending bytes before rejecting them, without changing production files.
    git init -q --object-format=sha256 nul
    mkdir -p nul/compiler/laxis nul/examples/standalone-counter/{src,tests}
    cp -- "$driver" nul/compiler/laxis/
    printf 'first\0last\n' > nul/examples/standalone-counter/src/counter.lxs
    cp -- tests.lxs nul/examples/standalone-counter/tests/counter-tests.lxs
    git -C nul add .
    git -C nul -c core.hooksPath=/dev/null -c user.name='LAXIS fixture' -c user.email='fixture@example.invalid' \
        -c commit.gpgsign=false commit -qm 'Committed NUL-containing starter fixture'
    if bash "nul/compiler/laxis/${driver##*/}" --starter-template-source-native \
        "$leaf" "$digest" native.lxs "$qemu" 2> error; then exit 1; fi
    grep -Fq 'Starter sources may not contain NUL' error
    cmp reference.lxs native.lxs
    echo 'PASS: static ARM64 starter matches pinned reference; malformed bytes/revision and NUL refused'
    exit
fi
if [[ ${1:-} == --verify-native-gradle-core-receipt ]]; then
    (( $# == 4 )) || { echo 'Usage: --verify-native-gradle-core-receipt LEAF QEMU OFFLINE_BOOTSTRAP' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
    driver="$root/scripts/build-graphics-apk.sh"
    policy="$root/scripts/studio-gradle-payload.lxs"
    leaf=$(realpath -e -- "$2")
    qemu=$(realpath -e -- "$3")
    bootstrap=$(realpath -e -- "$4")
    leaf_sha=$(sha256sum -- "$leaf")
    leaf_sha=${leaf_sha%% *}
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cd "$work"
    a=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef
    b=${a%f}0
    try_receipt() {
        local expected=$1 revision=$2 tree=$3 compiler=$4 rows=$5 staged=$6 got=0 reference=0
        local rows_sha
        printf '%s' "$rows" > rows.lxd
        rows_sha=$(sha256sum -- rows.lxd)
        rows_sha=${rows_sha%% *}
        "$bootstrap" call-task "$policy" studio-gradle-core-stage-receipt \
            "$revision" "$tree" "$compiler" "$a" "$b" rows.lxd "$a" "$b" "$staged" \
            > legacy.lxd 2> legacy.err || reference=$?
        bash "$driver" --emit-native-gradle-core-receipt "$leaf" "$leaf_sha" rows.lxd "$rows_sha" \
            "$revision" "$tree" "$compiler" "$a" "$b" "$a" "$b" "$staged" "$qemu" \
            > native.lxd 2> native.err || got=$?
        [[ $got == "$expected" && $reference == "$expected" ]]
        cmp legacy.lxd native.lxd
    }
    try_receipt 0 "$a" "$b" "$a" "$b"$'\n'"$a"$'\n' "$b"
    try_receipt 0 "$a" "$b" "$a" "$a" "$b"
    try_receipt 0 "${a:0:40}" "${b:0:40}" "$a" "$a"$'\n' "$b"
    max=
    for (( n=0; n<64; n++ )); do max+="$a"$'\n'; done
    try_receipt 0 "$a" "$b" "$a" "$max" "$b"
    # Check that the bounded runner itself preserves the old oversized-index response.
    printf '%s' "$max$a"$'\n' > rows.lxd
    reference=0 got=0
    "$bootstrap" call-task "$policy" studio-gradle-core-stage-receipt "$a" "$b" "$a" "$a" "$b" rows.lxd "$a" "$b" "$b" > legacy.lxd || reference=$?
    "$qemu" "$leaf" "$a" "$b" "$a" "$a" "$b" "$max$a"$'\n' "$a" "$b" "$b" > native.lxd || got=$?
    [[ $reference == 1 && $got == 1 ]]
    cmp legacy.lxd native.lxd
    try_receipt 1 "${a^^}" "$b" "$a" "$a" "$b"
    try_receipt 1 "${a:0:40}" "$b" "$a" "$a" "$b"
    try_receipt 1 "$a" "$b" "${a^^}" "$a" "$b"
    try_receipt 1 "$a" "$b" "$a" "$a" "${b^^}"
    try_receipt 1 "$a" "$b" "$a" '' "$b"
    try_receipt 1 "$a" "$b" "$a" "$a"$'\n\n' "$b"
    try_receipt 1 "$a" "$b" "$a" "${a:0:63}G" "$b"
    try_receipt 1 "$a" "$b" "$a" "${a:0:63}" "$b"
    try_receipt 1 "$a" "$b" "$a" "$a $b" "$b"
    printf '%s\0\n' "$a" > rows.lxd
    rows_sha=$(sha256sum -- rows.lxd)
    native_reject() {
        local status=0
        bash "$driver" --emit-native-gradle-core-receipt "$1" "$2" rows.lxd "$3" \
            "$a" "$b" "$a" "$a" "$b" "$a" "$b" "$b" "$qemu" > native.lxd 2> native.err || status=$?
        [[ $status == 2 && ! -s native.lxd ]]
        grep -Fq "$4" native.err
    }
    zero=$(printf '%064d' 0)
    native_reject "$leaf" "$leaf_sha" "${rows_sha%% *}" 'may not contain NUL'
    native_reject "$leaf" "$leaf_sha" "$zero" 'launcher checksum mismatch'
    native_reject "$leaf" "$zero" "${rows_sha%% *}" 'runner checksum mismatch'
    echo 'PASS: static ARM64 stage receipt matches legacy bytes and status; immutable hashes and NUL checks passed'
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
if [[ ${1:-} == --verify-native-float-result ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-float-result CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    check_result() {
        local name="$1" source="$2" expected="$3"
        printf '%s\n' "$source" > "$name.lxs"
        timeout 35 "${runner[@]}" compile-native "$name.lxs" "$name.lxc"
        timeout 35 "${runner[@]}" run-compiled "$name.lxs" "$name.lxc" > "$name.out"
        local actual
        IFS= read -r actual < "$name.out"
        [[ $actual == "$expected" && $(wc -l < "$name.out") == 1 ]]
    }
    check_result fraction "(restart-case (invoke-restart 'answer 1.5) (answer (n) (+ n .25)))" 1.75
    check_result negative_zero "(restart-case (invoke-restart 'answer -0.0) (answer (n) n))" -0.0
    check_result integer_float "(restart-case (invoke-restart 'answer 8.0) (answer (n) (+ n 3)))" 11.0
    check_result scientific "(restart-case (invoke-restart 'answer 2.2250738585072014e-308) (answer (n) n))" 2.2250738585072014e-308
    check_result precision "(restart-case (invoke-restart 'answer 0.1) (answer (n) n))" 0.10000000000000001
    check_result bigint "(restart-case (invoke-restart 'answer 9223372036854775808n) (answer (n) n))" '"9223372036854775808n"'
    check_result word "(restart-case (invoke-restart 'answer 7) (answer (n) (+ n 35)))" 42
    printf '%s\n' 'PASS: saved native float results are JSON numbers and exact BigInt strings are unchanged'
    exit 0
fi
if [[ ${1:-} == --verify-native-float-literal ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-float-literal CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    run_cli() { timeout 35 "${runner[@]}" "$@"; }
    check_literal() {
        local name="$1" source="$2" expected="$3"
        printf '%s\n' "$source" > "$name.lxs"
        run_cli compile-native "$name.lxs" "$name.lxc"
        [[ $(run_cli run-compiled "$name.lxs" "$name.lxc") == "$expected" ]]
    }
    check_literal control "(restart-case (invoke-restart 'answer 7) (answer (n) (+ n 35)))" 42
    check_literal exact "(restart-case (invoke-restart 'answer 1.5) (answer (n) (if (= n 1.5) 43 0)))" 43
    check_literal negative "(restart-case (invoke-restart 'answer -0.25) (answer (n) (if (= (+ n .5) 0.25) 44 0)))" 44
    check_literal exponent "(restart-case (invoke-restart 'answer 1e17) (answer (n) (if (> n 99999999999999999) 45 0)))" 45
    check_literal halfway "(restart-case (invoke-restart 'answer 1.00000000000000011102230246251565404236316680908203125) (answer (n) (if (= n 1) 46 0)))" 46
    check_literal above "(restart-case (invoke-restart 'answer 1.00000000000000011102230246251565404236316680908203126) (answer (n) (if (> n 1) 47 0)))" 47
    check_literal near_min "(restart-case (invoke-restart 'answer 2.2250738585072014e-308) (answer (n) (if (> n -0.0) 48 0)))" 48
    sed 's/1\.5/1.6/g' exact.lxs > stale.lxs
    local_status=0
    run_cli run-compiled stale.lxs exact.lxc > refused.lxd 2>&1 || local_status=$?
    [[ $local_status == 1 ]]
    grep -Fxq 'native artifact: invalid native image or unsupported result' refused.lxd
    run_cli compile-native stale.lxs fresh.lxc
    [[ $(run_cli run-compiled stale.lxs fresh.lxc) == 43 ]]
    # 1.0 and 1.5 need the same number of immediate instructions.
    sed 's/1\.5/1.0/g' exact.lxs > same-shape.lxs
    local_status=0
    run_cli run-compiled same-shape.lxs exact.lxc > refused.lxd 2>&1 || local_status=$?
    [[ $local_status == 1 ]]
    grep -Fxq 'native artifact: image differs from the native compiler output' refused.lxd
    printf '%s\n' 'PASS: saved ARM64 uses the exact binary64 literal and rejects stale source'
    exit 0
fi
if [[ ${1:-} == --verify-native-stepped-range-cli ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-stepped-range-cli CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    check_range() {
        local name="$1" source="$2" expected="$3" actual
        printf '%s\n' "$source" > "$name.lxs"
        timeout 35 "${runner[@]}" compile-native "$name.lxs" "$name.lxc"
        actual=$(timeout 35 "${runner[@]}" run-compiled "$name.lxs" "$name.lxc")
        [[ $actual == "$expected" ]] || {
            printf 'Range %s: expected %s, got %s\n' "$name" "$expected" "$actual" >&2
            exit 1
        }
    }
    check_range default '(range 2 5)' '[2,3,4]'
    check_range ascending '(range 1 7 2)' '[1,3,5]'
    check_range descending '(range 7 0 -2)' '[7,5,3,1]'
    check_range opposite '(null? (range 1 7 -2))' true
    check_range upper '(range 9223372036854775806 9223372036854775807 2)' '[9223372036854775806]'
    check_range lower '(range -9223372036854775807 -9223372036854775808 -2)' '[-9223372036854775807]'
    check_range min_step '(range 0 -9223372036854775808 -9223372036854775808)' '[0]'
    for source in '(range 1 7 0)' '(range 0 1000001 1)'; do
        printf '%s\n' "$source" > refused.lxs
        timeout 35 "${runner[@]}" compile-native refused.lxs refused.lxc
        status=0
        timeout 35 "${runner[@]}" run-compiled refused.lxs refused.lxc > refused.out 2> refused.err || status=$?
        [[ $status == 1 && ! -s refused.out && -s refused.err ]]
        rm -f -- refused.lxc
    done
    printf '%s\n' 'PASS: compiled stepped range preserves signed boundaries, cap and zero-step rejection'
    exit 0
fi
if [[ ${1:-} == --verify-native-line-index-cli ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-line-index-cli CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    check_line_index() {
        local name="$1" source="$2" expected="$3" actual
        printf '%s\n' "$source" > "$name.lxs"
        timeout 35 "${runner[@]}" compile-native "$name.lxs" "$name.lxc"
        actual=$(timeout 35 "${runner[@]}" run-compiled "$name.lxs" "$name.lxc")
        [[ $actual == "$expected" ]] || {
            printf 'Line index %s: expected %s, got %s\n' "$name" "$expected" "$actual" >&2
            exit 1
        }
    }
    check_line_index count '(let ((i (text-line-index "α\r\nβ\n"))) (list (text-line-index? i) (text-line-count i)))' '[true,2]'
    check_line_index first '(text-line-at (text-line-index "α\r\nβ\n") 1)' '"α"'
    check_line_index second '(text-line-at (text-line-index "α\r\nβ\n") 2)' '"β"'
    check_line_index empty '(text-line-count (text-line-index ""))' 0
    check_line_index other '(text-line-index? 42)' false
    for line in 0 3; do
        printf '(text-line-at (text-line-index "a\\nb") %s)\n' "$line" > "outside-$line.lxs"
        timeout 35 "${runner[@]}" compile-native "outside-$line.lxs" "outside-$line.lxc"
        status=0
        timeout 35 "${runner[@]}" run-compiled "outside-$line.lxs" "outside-$line.lxc" > refused.out 2> refused.err || status=$?
        [[ $status == 1 && ! -s refused.out && -s refused.err ]]
    done
    printf '%s\n' 'PASS: compiled line indexes preserve one-based Unicode lookup, CRLF and bounds'
    exit 0
fi
if [[ ${1:-} == --verify-native-dictionary-suite-cli ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-dictionary-suite-cli CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    check_dictionary() {
        local name="$1" source="$2" expected="$3" actual
        printf '%s\n' "$source" > "$name.lxs"
        timeout 35 "${runner[@]}" compile-native "$name.lxs" "$name.lxc"
        actual=$(timeout 35 "${runner[@]}" run-compiled "$name.lxs" "$name.lxc")
        [[ $actual == "$expected" ]] || {
            printf 'Dictionary %s: expected %s, got %s\n' "$name" "$expected" "$actual" >&2
            exit 1
        }
    }
    check_dictionary inspect '(let ((d (dictionary 2 23))) (list (dictionary? d) (dictionary-size d) (cdr (car (dictionary-items d)))))' '[true,1,23]'
    check_dictionary immutability '(let ((old (dictionary 2 23))) (let ((new (dictionary-set old 2 42))) (list (dictionary-get old 2) (dictionary-get new 2) (dictionary-get (dictionary-remove new 2) 2 17))))' '[23,42,17]'
    check_dictionary nil '(let ((d (dictionary 2 nil))) (list (dictionary-contains? d 2) (null? (dictionary-get d 2 17)) (dictionary-contains? d 3)))' '[true,true,false]'
    check_dictionary pair '(dictionary-get (dictionary-from-pairs (list (cons 4 99))) 4)' 99
    check_dictionary text_key '(dictionary-get (dictionary-remove (dictionary "k" 1 "j" 2) "k") "j" 17)' 2
    printf '%s\n' 'PASS: saved native dictionaries support inspection, immutable updates, pair construction and present nil'
    exit 0
fi
if [[ ${1:-} == --verify-native-standard-lists-cli ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-standard-lists-cli CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    check_standard_list() {
        local name="$1" source="$2" expected="$3" actual
        printf '%s\n' "$source" > "$name.lxs"
        timeout 35 "${runner[@]}" compile-native "$name.lxs" "$name.lxc"
        actual=$(timeout 35 "${runner[@]}" run-compiled "$name.lxs" "$name.lxc")
        [[ $actual == "$expected" ]] || {
            printf 'Standard list %s: expected %s, got %s\n' "$name" "$expected" "$actual" >&2
            exit 1
        }
    }
    check_standard_list append '(append (list 1) (list) (list 2 3))' '[1,2,3]'
    check_standard_list reverse '(reverse (list 1 2 3))' '[3,2,1]'
    check_standard_list filter '(let ((limit 1)) (filter (fn (x) (> x limit)) (list 1 2 3)))' '[2,3]'
    check_standard_list reduce '(reduce (fn (a b) (+ a b)) (list 1 2 3) 0)' 6
    check_standard_list reduce_initial '(reduce (fn (a b) (+ a b)) (list) 42)' 42
    check_standard_list range '(range 3)' '[0,1,2]'
    check_standard_list range_empty '(null? (range 0))' true
    printf '%s\n' 'PASS: saved code uses native append, reverse, filter, reduce and one-argument range'
    exit 0
fi
if [[ ${1:-} == --verify-native-partial-array-map-cli ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-partial-array-map-cli CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    check_array_map() {
        local name="$1" source="$2" expected="$3" actual
        printf '%s\n' "$source" > "$name.lxs"
        timeout 35 "${runner[@]}" compile-native "$name.lxs" "$name.lxc"
        actual=$(timeout 35 "${runner[@]}" run-compiled "$name.lxs" "$name.lxc")
        [[ $actual == "$expected" ]] || {
            printf 'Array placeholder %s: expected %s, got %s\n' "$name" "$expected" "$actual" >&2
            exit 1
        }
    }
    check_array_map shape '(let ((result (map (fn (a b) (- a b)) 10 _ (array 1 2 3)))) (list (array? result) (array->list result)))' '[true,[9,8,7]]'
    check_array_map empty '(array? (map (fn (x) (error "not called")) _ (array)))' true
    check_array_map named '(array->list (map car _ (array (list 8) (list 9))))' '[8,9]'
    check_array_map eager '(let ((n 0)) (let ((result (map (fn (a b) (+ a b)) (do (set n (+ n 1)) 10) _ (array 1 2 3)))) (list (array->list result) n)))' '[[11,12,13],1]'
    check_array_map shadow '(let ((array (fn (x) (list x)))) (map car _ (array (list 6 7))))' '[6]'
    printf '%s\n' 'PASS: compiled eager-array map placeholders preserve array type, empty input and evaluation order'
    exit 0
fi
if [[ ${1:-} == --verify-native-partial-list-map-cli ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-partial-list-map-cli CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    check_placeholder() {
        local name="$1" source="$2" expected="$3" actual
        printf '%s\n' "$source" > "$name.lxs"
        timeout 35 "${runner[@]}" compile-native "$name.lxs" "$name.lxc"
        actual=$(timeout 35 "${runner[@]}" run-compiled "$name.lxs" "$name.lxc")
        [[ $actual == "$expected" ]] || {
            printf 'Placeholder %s: expected %s, got %s\n' "$name" "$expected" "$actual" >&2
            exit 1
        }
    }
    check_placeholder right '(map (fn (a b) (- a b)) 10 _ (list 1 2 3))' '[9,8,7]'
    check_placeholder left '(map (fn (a b) (- a b)) _ 10 (list 1 2 3))' '[-9,-8,-7]'
    check_placeholder named '(map car _ (list (list 8) (list 9)))' '[8,9]'
    check_placeholder eager '(let ((n 0)) (list (map (do (set n 1) (fn (a b c) (list a b c))) (do (set n (+ (* n 10) 2)) 7) _ (do (set n (+ (* n 10) 3)) 8) (do (set n (+ (* n 10) 4)) (list 10 20))) n))' '[[[7,10,8],[7,20,8]],1234]'
    for invalid in '(map (fn (a b) (+ a b)) _ _ (list 1 2))' '(map (fn (a b) (+ a b)) 10 _)'; do
        printf '%s\n' "$invalid" > invalid.lxs
        status=0
        timeout 35 "${runner[@]}" compile-native invalid.lxs invalid.lxc > refused.out 2> refused.err || status=$?
        [[ $status == 1 && ! -e invalid.lxc && ! -s refused.out && -s refused.err ]]
    done
    printf '%s\n' 'PASS: saved native list placeholders preserve slot, encounter order and one-time fixed arguments'
    exit 0
fi
if [[ ${1:-} == --verify-native-zip-map-cli ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-zip-map-cli CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    check_zip() {
        local name="$1" source="$2" expected="$3" actual
        printf '%s\n' "$source" > "$name.lxs"
        timeout 35 "${runner[@]}" compile-native "$name.lxs" "$name.lxc"
        actual=$(timeout 35 "${runner[@]}" run-compiled "$name.lxs" "$name.lxc")
        [[ $actual == "$expected" ]] || {
            printf 'Zip %s: expected %s, got %s\n' "$name" "$expected" "$actual" >&2
            exit 1
        }
    }
    check_zip shortest '(map (fn (a b c) (+ (+ a b) c)) (list 1 2 3) (list 10 20) (list 100 200 300))' '[111,222]'
    check_zip reentrant '(map (fn (a b) (map (fn (x y) (+ (+ a b) (+ x y))) (list 2 3) (list 1 11))) (list 1 3) (list 10 30))' '[[14,25],[36,47]]'
    check_zip order '(let ((n 0)) (list (map (do (set n 1) (fn (a b) (+ a b))) (do (set n (+ (* n 10) 2)) (list 8)) (do (set n (+ (* n 10) 3)) (list 9))) n))' '[[17],123]'
    check_zip empty '(null? (map (fn (x y) (error "not called")) (list) (list 1 2)))' true
    printf '%s\n' '(map (fn (x y) (+ x y)) (list) (cons 1 2))' > malformed.lxs
    timeout 35 "${runner[@]}" compile-native malformed.lxs malformed.lxc
    status=0
    timeout 35 "${runner[@]}" run-compiled malformed.lxs malformed.lxc > refused.out 2> refused.err || status=$?
    [[ $status == 1 && ! -s refused.out && -s refused.err ]]
    printf '%s\n' 'PASS: saved compiled multi-list map zips shortest, preserves evaluation order and validates a malformed later list'
    exit 0
fi
if [[ ${1:-} == --verify-native-single-map-cli ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-single-map-cli CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    check_native_map() {
        local name="$1" source="$2" expected="$3" actual
        printf '%s\n' "$source" > "$name.lxs"
        timeout 35 "${runner[@]}" compile-native "$name.lxs" "$name.lxc"
        actual=$(timeout 35 "${runner[@]}" run-compiled "$name.lxs" "$name.lxc")
        [[ $actual == "$expected" ]] || {
            printf 'Map %s: expected %s, got %s\n' "$name" "$expected" "$actual" >&2
            exit 1
        }
    }
    check_native_map order '(map (fn (x) (+ x 2)) (list 1 2))' '[3,4]'
    check_native_map capture '(let ((n 4)) (map (fn (x) (+ x n)) (list 1 2)))' '[5,6]'
    check_native_map empty '(null? (map (fn (x) (error "not called")) (list)))' true
    check_native_map named '(map car (list (list 8) (list 9)))' '[8,9]'
    check_native_map identity '(let ((f car)) (if (eq? f car) (map f (list (list 8) (list 9))) false))' '[8,9]'
    check_native_map shadow '(let ((car (fn (x) (+ x 10)))) (map car (list 1 2)))' '[11,12]'
    printf '%s\n' '(map (fn (x) x) (cons 1 2))' > improper.lxs
    timeout 35 "${runner[@]}" compile-native improper.lxs improper.lxc
    status=0
    timeout 35 "${runner[@]}" run-compiled improper.lxs improper.lxc > refused.out 2> refused.err || status=$?
    [[ $status == 1 && ! -s refused.out && -s refused.err ]]
    printf '%s\n' 'PASS: saved native single-list map preserves order, captures and empty inputs'
    exit 0
fi
if [[ ${1:-} == --verify-native-dictionary-lookup-cli ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-dictionary-lookup-cli CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    check_lookup() {
        local name="$1" source="$2" expected="$3" actual
        printf '%s\n' "$source" > "$name.lxs"
        timeout 35 "${runner[@]}" compile-native "$name.lxs" "$name.lxc"
        actual=$(timeout 35 "${runner[@]}" run-compiled "$name.lxs" "$name.lxc")
        [[ $actual == "$expected" ]] || {
            printf 'Lookup %s: expected %s, got %s\n' "$name" "$expected" "$actual" >&2
            exit 1
        }
    }
    check_lookup hit '(dictionary-get (dictionary 2 23) 2)' 23
    check_lookup miss '(null? (dictionary-get (dictionary 2 23) 1))' true
    check_lookup fallback '(dictionary-get (dictionary) 2 17)' 17
    check_lookup present_nil '(null? (dictionary-get (dictionary 2 nil) 2 17))' true
    check_lookup eager '(let ((order 0)) (list (dictionary-get (do (set order (+ (* order 10) 1)) (dictionary 2 23)) (do (set order (+ (* order 10) 2)) 2) (do (set order (+ (* order 10) 3)) 17)) order))' '[23,123]'
    for invalid in '(dictionary-get (dictionary))' '(dictionary-get (dictionary) 2 17 42)'; do
        printf '%s\n' "$invalid" > invalid.lxs
        status=0
        timeout 35 "${runner[@]}" compile-native invalid.lxs invalid.lxc > refused.out 2> refused.err || status=$?
        [[ $status == 1 && ! -e invalid.lxc && ! -s refused.out && -s refused.err ]]
    done
    printf '%s\n' 'PASS: saved code preserves dictionary lookup arity, nil, fallback and eager order'
    exit 0
fi
if [[ ${1:-} == --verify-native-list-access-cli ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-list-access-cli CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    check_list() {
        local name="$1" source="$2" expected="$3"
        printf '%s\n' "$source" > "$name.lxs"
        timeout 35 "${runner[@]}" compile-native "$name.lxs" "$name.lxc"
        [[ $(timeout 35 "${runner[@]}" run-compiled "$name.lxs" "$name.lxc") == "$expected" ]]
    }
    check_list index '(at (list 8 9) 1)' 9
    check_list head '(car (list 8 9))' 8
    check_list tail '(cdr (list 8 9))' '[9]'
    check_list list_length '(length (list 8 9))' 2
    check_list is_nil '(null? (cdr (list 8)))' true
    check_list is_cons '(cons? (cons 8 9))' true
    check_list proper_list '(list? (cons 8 9))' false
    printf '%s\n' '(at (list 8 9) 2)' > outside.lxs
    timeout 35 "${runner[@]}" compile-native outside.lxs outside.lxc
    status=0
    timeout 35 "${runner[@]}" run-compiled outside.lxs outside.lxc > refused.out 2> refused.err || status=$?
    [[ $status == 1 && ! -s refused.out && -s refused.err ]]
    printf '%s\n' 'PASS: saved code reads native lists and rejects an out-of-bounds index'
    exit 0
fi
if [[ ${1:-} == --verify-native-compiled-random ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-compiled-random CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    check_draw() {
        local name="$1" source="$2" expected="$3"
        printf '%s\n' "$source" > "$name.lxs"
        timeout 35 "${runner[@]}" compile-native "$name.lxs" "$name.lxc"
        [[ $(timeout 35 "${runner[@]}" run-compiled "$name.lxs" "$name.lxc") == "$expected" ]]
    }
    check_draw bigint_one "(restart-case (invoke-restart 'answer 1n) (answer (n) (random n)))" '"0n"'
    check_draw plain_bigint '(+ 9223372036854775808n 2n)' '"9223372036854775810n"'
    check_draw plain_float '(+ 1.5 .25)' 1.75
    check_draw plain_random '(random 1n)' '"0n"'
    check_draw plain_order '(if (<= 9223372036854775808n 9223372036854775809n) (if (>= 7n 7) 51 0) 0)' 51
    check_draw plain_predicates '(if (bigint? 9223372036854775808n) (if (float? .5) (if (integer? 7) (if (number? 7n) 52 0) 0) 0) 0)' 52
    check_draw word_one "(restart-case (invoke-restart 'answer 1) (answer (n) (random n)))" 0
    check_draw big_range "(restart-case (invoke-restart 'answer 9223372036854775808n) (answer (n) (let ((x (random n))) (if (< -1 x) (if (< x n) 42 0) 0))))" 42
    check_draw float_range "(restart-case (invoke-restart 'answer 0.125) (answer (n) (let ((x (random n))) (if (< x 0.0) 0 (if (< x n) 43 0)))))" 43
    printf '%s\n' "(restart-case (invoke-restart 'answer 0.125) (answer (n) (random n)))" > float.lxs
    timeout 35 "${runner[@]}" compile-native float.lxs float.lxc
    timeout 35 "${runner[@]}" run-compiled float.lxs float.lxc > float.out
    grep -Exq '([0-9]+\.[0-9]+([eE][+-][0-9]+)?|[0-9]+[eE][+-][0-9]+)' float.out
    printf '%s\n' "(restart-case (invoke-restart 'answer 0n) (answer (n) (random n)))" > invalid.lxs
    timeout 35 "${runner[@]}" compile-native invalid.lxs invalid.lxc
    status=0
    timeout 35 "${runner[@]}" run-compiled invalid.lxs invalid.lxc > refused.out 2> refused.err || status=$?
    [[ $status == 1 && ! -s refused.out && -s refused.err ]]
    printf '%s\n' 'PASS: saved code draws typed values from the native owner and rejects a zero random bound'
    exit 0
fi
if [[ ${1:-} == --verify-native-bigint-conversion ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-bigint-conversion CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    check_conversion() {
        local name="$1" source="$2" expected="$3"
        printf '%s\n' "$source" > "$name.lxs"
        timeout 35 "${runner[@]}" compile-native "$name.lxs" "$name.lxc"
        [[ $(timeout 35 "${runner[@]}" run-compiled "$name.lxs" "$name.lxc") == "$expected" ]]
    }
    check_conversion word "(restart-case (invoke-restart 'answer -9223372036854775808) (answer (n) (bigint n)))" '"-9223372036854775808n"'
    check_conversion decimal "(restart-case (invoke-restart 'answer \"+000\") (answer (s) (bigint s)))" '"0n"'
    check_conversion identity "(restart-case (invoke-restart 'answer 9223372036854775808n) (answer (n) (bigint n)))" '"9223372036854775808n"'
    check_conversion arithmetic "(restart-case (invoke-restart 'answer \"215\") (answer (s) (% (bigint s) 9n)))" '"8n"'
    printf '%s\n' "(restart-case (invoke-restart 'answer \"x0\") (answer (s) (bigint s)))" > invalid.lxs
    timeout 35 "${runner[@]}" compile-native invalid.lxs invalid.lxc
    status=0
    timeout 35 "${runner[@]}" run-compiled invalid.lxs invalid.lxc > refused.out 2> refused.err || status=$?
    [[ $status == 1 && ! -s refused.out && -s refused.err ]]
    printf '%s\n' 'PASS: saved code uses the native BigInt constructor and rejects invalid decimal text'
    exit 0
fi
if [[ ${1:-} == --verify-native-bigint-literal ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-bigint-literal CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    run_cli() { timeout 35 "${runner[@]}" "$@"; }
    check_literal() {
        local name="$1" source="$2" expected="$3"
        printf '%s\n' "$source" > "$name.lxs"
        run_cli compile-native "$name.lxs" "$name.lxc"
        [[ $(run_cli run-compiled "$name.lxs" "$name.lxc") == "$expected" ]]
    }
    check_literal control "(restart-case (invoke-restart 'answer 7) (answer (n) (+ n 35)))" '42'
    check_literal positive "(restart-case (invoke-restart 'answer 9223372036854775808n) (answer (n) (+ n 1)))" '"9223372036854775809n"'
    check_literal negative "(restart-case (invoke-restart 'answer -9223372036854775809n) (answer (n) (+ n -1)))" '"-9223372036854775810n"'
    check_literal zero "(restart-case (invoke-restart 'answer -0n) (answer (n) (+ n 0)))" '"0n"'
    check_literal compare "(restart-case (invoke-restart 'answer 9223372036854775808n) (answer (n) (if (= (+ n 1) 9223372036854775809n) 42 0)))" '42'
    check_literal quotient "(restart-case (invoke-restart 'answer -9223372036854775808n) (answer (n) (/ n 3)))" '"-3074457345618258602n"'
    check_literal remainder "(restart-case (invoke-restart 'answer 9223372036854775808n) (answer (n) (% n -3)))" '"2n"'
    # Visit the higher import first, then the lower slots: reservation must
    # retain the maximum import reached, regardless of record ordering.
    check_literal combined "(restart-case (invoke-restart 'answer 9223372036854775808n) (answer (n) (+ (% n 3) (/ n 3))))" '"3074457345618258604n"'
    check_literal zero-result "(restart-case (invoke-restart 'answer -9223372036854775808n) (answer (n) (% n 2)))" '"0n"'
    printf -v wide '1%01535d' 0
    check_literal wide-remainder "(restart-case (invoke-restart 'answer ${wide}n) (answer (n) (% n 3n)))" '"1n"'
    # Keep the source length and artifact shape identical: only change the value.
    sed 's/9223372036854775808n/9223372036854775809n/' positive.lxs > stale.lxs
    if run_cli run-compiled stale.lxs positive.lxc > refused.lxd 2>&1; then
        exit 1
    fi
    grep -Fq 'image differs from the native compiler output' refused.lxd
    printf '%s\n' 'PASS: signed native BigInt literals, exact JSON result and source-bound artifacts'
    exit 0
fi
if [[ ${1:-} == --verify-native-byte-line ]]; then
    (( $# == 5 )) || { echo 'Usage: --verify-native-byte-line LAXIS_BOOTSTRAP NDK_LLVM_BIN QEMU STUDIO_ARCHIVE_DIR' >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    bin=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    archives=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    fixture="$root/tests/native-boxed-byte-line-fixture.lxs"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?'             'control-global-name?' closed-phase independent-ir-program             standalone-i64-decisions standalone-workspace standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"
            printf '\n'
        done
        cat -- "$fixture"
    } > "$work/driver.lxs"
    "$bootstrap" call-task "$work/driver.lxs" emit-byte-line-unit "$fixture" > "$work/unit.lxd"
    (
        cd -- "$archives"
        "$bin/aarch64-linux-android26-clang" -static -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384             -Wl,--wrap=laxis_studio_launch_services,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64             -x assembler "$work/unit.lxd" -x none "$root/standalone-proof/bionic-test-tls.S"             -Wl,--start-group liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a liblaxis_studio_seed_joint_run.a             liblaxis_android_data_activation.a liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a             liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a             liblaxis_studio_seed_boxed_restart_abi_relocations.a liblaxis_android_loader_frames.a -Wl,--end-group             -lz -lm -o "$work/unit.lxc"
    )
    timeout 20 "$qemu" "$work/unit.lxc"
    printf '%s\n' 'PASS: native byte line preserves values and rejects malformed decimal operands'
    exit 0
fi
if [[ ${1:-} == --verify-native-bigint-wide ]]; then
    (( $# == 3 )) || { echo 'Usage: --verify-native-bigint-wide CLI QEMU' >&2; exit 2; }
    runner=("$(realpath -- "$3")" "$(realpath -- "$2")")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir "$work/temporary"
    export TMPDIR="$work/temporary"
    cd "$work"
    run_cli() { timeout 100 "${runner[@]}" "$@"; }
    # The signed prefix has a 4096-character budget, excluding n.
    printf -v spaces '%4096s' ''
    positive=${spaces// /9}
    negative=-${positive:1}
    check_wide() {
        local name="$1" literal="$2"
        printf "(restart-case (invoke-restart 'answer %sn) (answer (n) n))\n" "$literal" > "$name.lxs"
        run_cli compile-native "$name.lxs" "$name.lxc"
        [[ $(run_cli run-compiled "$name.lxs" "$name.lxc") == "\"${literal}n\"" ]]
    }
    check_wide positive "$positive"
    check_wide negative "$negative"
    printf -v prefix '1%04095d' 0
    for over in "${prefix}9" "-${prefix}"; do
        printf "(restart-case (invoke-restart 'answer %sn) (answer (n) n))\n" "$over" > outside.lxs
        if run_cli compile-native outside.lxs outside.lxc > out.lxd 2> error.lxd; then
            exit 1
        fi
        [[ ! -e outside.lxc && ! -s out.lxd && -s error.lxd ]]
    done
    printf '%s\n' 'PASS: 4096-character signed BigInt round-trip and reader-limit rejection'
    exit 0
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
    printf '(+ 19 23)\n' > scalar.lxs
    [[ -z $(run_cli compile-native scalar.lxs scalar.lxc) ]]
    [[ $(run_cli run-compiled scalar.lxs scalar.lxc) == 42 ]]
    printf '(* (+ 19 23) 2)\n' > nested.lxs
    [[ -z $(run_cli compile-native nested.lxs nested.lxc) ]]
    [[ $(run_cli run-compiled nested.lxs nested.lxc) == 84 ]]
    printf '(+ 19 24)\n' > scalar.lxs
    status=0
    run_cli run-compiled scalar.lxs scalar.lxc > "$work/out" 2> "$work/error" || status=$?
    [[ $status == 1 && ! -s "$work/out" && -s "$work/error" ]]
    printf '(defn typed ((n :i64)) :i64 (+ n 2))\n' > typed.lxs
    reject_compile 1 typed.lxs typed.lxc
    [[ ! -e typed.lxc && -z $(ls -A "$TMPDIR") ]]
    echo 'PASS: plain scalar arithmetic emits verified native records, not preview assembly'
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
