#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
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
