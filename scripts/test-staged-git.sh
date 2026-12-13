#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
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
