#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
if [[ ${1:-} == --index-v2 ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --index-v2 LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    clang=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-index-v2-proof "$boot" "$work/git-index.S"
    "$clang" -static "$work/git-index.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -o "$work/git-index"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    for algo in sha1 sha256; do
        dir="$work/$algo"
        width=20; [[ $algo == sha1 ]] || width=32
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            run() { "$runner" "$work/git-index" "${1:-$algo}"; }
            expect_fail() {
                local expected="$1" rc=0
                run "${2:-$algo}" > "$work/actual" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            git write-tree >/dev/null
            git update-index --index-version 2
            # Empty indexes, if present, must publish a verified empty sequence.
            if [[ -f .git/index ]]; then run > "$work/actual"; [[ ! -s "$work/actual" ]]; fi
            printf ordinary > ordinary
            : > empty-file
            printf 'one\r\ntwo\r\n' > crlf-data
            printf executable > executable; chmod +x executable
            ln -s ordinary link
            mkdir 'nested folder'
            printf unicode > 'nested folder/中文 λ'
            raw=$(printf 'binary-\377')
            printf raw > "$raw"
            printf newline > $'newline\nname'
            git -c index.version=2 add -- .
            oid=$(git hash-object -w --stdin <<<conflict)
            printf '100644 %s 1\tmerge conflict\n100644 %s 2\tmerge conflict\n100755 %s 3\tmerge conflict\n' \
                "$oid" "$oid" "$oid" | git update-index --index-info
            tree=$(git mktree </dev/null)
            commit=$(git -c user.name='Offline Git fixture' -c user.email='fixture@example.invalid' \
                commit-tree "$tree" <<< fixture)
            git update-index --add --cacheinfo "160000,$commit,submodule"
            git ls-files --stage -z > "$work/expected"
            run > "$work/actual"
            cmp -- "$work/expected" "$work/actual"
            expect_blob() {
                local expected="$1" rc=0; shift
                "$runner" "$work/git-index" "$algo" raw-blob "$1" > "$work/actual" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            expect_blob 0 ordinary
            expect_blob 0 empty-file
            expect_blob 0 crlf-data
            expect_blob 0 'nested folder/中文 λ'
            expect_blob 0 "$raw"
            expect_blob 3 link
            expect_blob 3 submodule
            expect_blob 3 'merge conflict'
            expect_blob 5 ../outside
            expect_blob 5 untracked
            chmod -x executable
            expect_blob 0 executable
            mv ordinary old-ordinary
            expect_blob 2 ordinary
            printf altered! > ordinary
            expect_blob 1 ordinary
            rm ordinary; ln -s old-ordinary ordinary
            expect_blob 3 ordinary
            rm ordinary; mv old-ordinary ordinary
            truncate -s 1048576 ordinary
            expect_blob 3 ordinary
            printf ordinary > ordinary
            mv 'nested folder' pinned-directory
            ln -s pinned-directory 'nested folder'
            expect_blob 3 'nested folder/中文 λ'
            rm 'nested folder'; mv pinned-directory 'nested folder'
            printf samebytes > proof-race-target
            printf samebytes > proof-race-replacement
            rc=0; "$runner" "$work/git-index" "$algo" probe-race > "$work/actual" || rc=$?
            [[ "$rc" == 4 && ! -s "$work/actual" ]]
            rm proof-race-target
            cp .git/index "$work/index-original"
            size=$(wc -c < .git/index)
            body=$((size - width))
            make_body() { head -c "$body" -- "$work/index-original" > "$work/index-body"; }
            resign() {
                cat "$work/index-body" > .git/index
                openssl dgst "-$algo" -binary "$work/index-body" >> .git/index
            }
            make_body
            printf 'ZZZZ\000\000\000\000' >> "$work/index-body"
            resign
            run > "$work/actual"
            cmp -- "$work/expected" "$work/actual"
            make_body
            printf 'link\000\000\000\000' >> "$work/index-body"
            resign; expect_fail 16
            make_body
            printf 'TEST\000\000\000\004x' >> "$work/index-body"
            resign; expect_fail 15
            make_body
            printf '\003' | dd of="$work/index-body" bs=1 seek=7 conv=notrunc status=none
            resign; expect_fail 12
            make_body
            printf '\377\377\377\377' | dd of="$work/index-body" bs=1 seek=8 conv=notrunc status=none
            resign; expect_fail 13
            make_body
            printf '../' | dd of="$work/index-body" bs=1 seek="$((12 + 42 + width))" conv=notrunc status=none
            resign; expect_fail 14
            make_body
            printf '\100' | dd of="$work/index-body" bs=1 seek="$((12 + 40 + width))" conv=notrunc status=none
            resign; expect_fail 14
            make_body
            printf '\377' | dd of="$work/index-body" bs=1 seek=36 conv=notrunc status=none
            resign; expect_fail 14
            cp "$work/index-original" .git/index
            printf '\001' | dd of=.git/index bs=1 seek=32 conv=notrunc status=none
            expect_fail 11
            cp "$work/index-original" .git/index
            head -c "$width" /dev/zero | dd of=.git/index bs=1 seek="$body" conv=notrunc status=none
            expect_fail 11
            cp "$work/index-original" .git/index
            other=sha1; [[ $algo == sha256 ]] || other=sha256
            expect_fail 11 "$other"
            head -c 11 "$work/index-original" > .git/index
            expect_fail 13
            truncate -s 1048577 .git/index
            expect_fail 17
            rm .git/index
            ln -s "$work/index-original" .git/index
            expect_fail 17
        )
    done
    echo 'Verified native Git index v2: SHA-1/SHA-256, modes, merge stages, raw paths, raw tracked blobs and bounded refusals.'
    exit 0
fi
if [[ ${1:-} == --local-refs ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --local-refs LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    clang=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --studio-git-local-refs "$boot" "$work/git-local.S"
    "$clang" -static "$work/git-local.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -o "$work/git-local"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    run() { (cd -- "$1"; "$runner" "$work/git-local"); }
    same() {
        git -C "$1" --no-pager branch --no-color > "$work/expected"
        run "$1" > "$work/actual"
        cmp -- "$work/expected" "$work/actual"
    }
    rejected() {
        if run "$1" > "$work/rejected"; then echo 'Invalid Git metadata was accepted' >&2; exit 1; fi
        [[ ! -s "$work/rejected" ]]
    }
    seed() {
        git init -q -b main --object-format="$2" -- "$1"
        same "$1"
        git -C "$1" -c user.name='Offline Git fixture' -c user.email='fixture@example.invalid' \
            commit -qm proof --allow-empty
        git -C "$1" branch nested/topic
        git -C "$1" branch ümlaut
        same "$1"
        git -C "$1" pack-refs --all
        git -C "$1" branch loose
        git -C "$1" -c user.name='Offline Git fixture' -c user.email='fixture@example.invalid' \
            commit -qm next --allow-empty
        same "$1"
    }
    seed "$work/sha1" sha1
    seed "$work/sha256" sha256
    discover() { (cd -- "$1"; "$runner" "$work/git-local" git-local-discover "$2"); }
    for fixture in "$work/sha1" "$work/sha256"; do
        printf 'Local repository\nLAXIS-REPO:%s\n[exit 0]' "$fixture" > "$work/expected"
        discover "$fixture" "$fixture" > "$work/actual"
        cmp -- "$work/expected" "$work/actual"
    done
    mkdir -p "$work/sha1/child" "$work/not-a-repo"
    for denied in "$work/sha1/child" "$work/not-a-repo"; do
        if discover "$denied" "$denied" > "$work/actual" 2> "$work/diagnostic"; then exit 1; fi
        [[ ! -s "$work/actual" ]]
    done
    if discover "$work/sha1" "$work/sha256" > "$work/actual" 2> "$work/diagnostic"; then exit 1; fi
    [[ ! -s "$work/actual" ]]
    git -C "$work/sha1" checkout --detach -q
    run "$work/sha1" > "$work/detached"
    [[ $(head -n 1 "$work/detached") == '* (HEAD detached)' ]]
    mkdir "$work/linked"
    printf 'gitdir: %s\n' "$work/sha1/.git" > "$work/linked/.git"
    rejected "$work/linked"
    if discover "$work/linked" "$work/linked" > "$work/actual" 2> "$work/diagnostic"; then exit 1; fi
    [[ ! -s "$work/actual" ]]
    mkdir "$work/symlink"
    ln -s "$work/sha1/.git" "$work/symlink/.git"
    rejected "$work/symlink"
    if discover "$work/symlink" "$work/symlink" > "$work/actual" 2> "$work/diagnostic"; then exit 1; fi
    [[ ! -s "$work/actual" ]]
    ln -s "$work/sha256/.git/HEAD" "$work/sha1/.git/refs/heads/symlink"
    rejected "$work/sha1"
    rm -- "$work/sha1/.git/refs/heads/symlink"
    printf 'invalid\n' > "$work/sha1/.git/refs/heads/broken"
    rejected "$work/sha1"
    mv -- "$work/sha256/.git/refs" "$work/sha256/.git/hidden-refs"
    ln -s hidden-refs "$work/sha256/.git/refs"
    rejected "$work/sha256"
    if discover "$work/sha256" "$work/sha256" > "$work/actual" 2> "$work/diagnostic"; then exit 1; fi
    [[ ! -s "$work/actual" ]]
    echo 'Native local branch refs match host Git for files-backend fixtures; unsupported metadata fails closed.'
    exit 0
fi
build_enable_diagnostics
native=$(realpath "$1")
cert=$(realpath "$2")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/bin" "$work/repo"
ln -s "$native/libnativelisp_git.so" "$work/bin/git"
ln -s "$native/libnativelisp_git_https.so" "$work/bin/git-remote-https"
ln -s "$native/libnativelisp_git_https.so" "$work/bin/git-remote-http"
run() { env -i HOME="$work" PATH="$work/bin:/system/bin:/system/xbin" LD_LIBRARY_PATH="$native" GIT_EXEC_PATH="$work/bin" GIT_SSL_CAINFO="$cert" GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null GIT_TERMINAL_PROMPT=0 GIT_TEMPLATE_DIR= "$@"; }
run "$work/bin/git" --version
run "$work/bin/git" -C "$work/repo" init --template= -b main
printf '%s\n' '(print 42)' > "$work/repo/main.lisp"
run "$work/bin/git" -C "$work/repo" add main.lisp
run "$work/bin/git" -C "$work/repo" -c user.name='Smoke Test' -c user.email='test@example.invalid' commit -m smoke
run "$work/bin/git" -C "$work/repo" log -1 --oneline
printf 'capabilities\n\n' | run "$work/bin/git-remote-https" origin https://github.com/example/example.git > "$work/capabilities"
grep -q '^fetch$' "$work/capabilities"
echo 'Staged Git local repository and HTTPS helper smoke tests passed under Termux UID (not APK UID or live GitHub).'
