#!/usr/bin/env bash
set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
PROJECT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
OUT="$PROJECT/android/termux-build"
CLI=${1:-$OUT/native/core/libnativelisp_cli.so}
[[ -x "$CLI" ]] || build_fail "Native CLI not found: $CLI"
CLI=$(realpath "$CLI")
PROGRAM="$PROJECT/android/app/src/main/assets/studio.lisp"
mkdir -p "$OUT"
export BUILD_REPORT_PATH="$OUT/manifest-crash-report.txt"
exec > >(tee "$BUILD_REPORT_PATH") 2>&1
work=$(mktemp -d "${TMPDIR:-/tmp}/native-lisp-manifest-crash.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
workspace="$work/workspace"
root="$workspace/projects/Demo"
mkdir -p "$root/src" "$root/tests" "$workspace/ide"
cat > "$root/project.lisp" <<'LISP'
(project (name "Demo") (version "1.0.0") (entry "src/main.lisp") (sources ("src/main.lisp")) (dependencies ()) (exports ()) (profiles ((Debug mixed) (Release interpreted))) (tests ("tests/core.lisp")))
LISP
printf '%s\n' '(defn answer () 42)' > "$root/src/main.lisp"
printf '%s\n' '(load "src/main.lisp")' '(assert-equal 43 (answer))' > "$root/tests/core.lisp"
printf '%s\n' 'α α' > "$root/src/duplicate.txt"
{ printf 'λ😀'; printf '%040000d' 0 | tr 0 a; } > "$workspace/ide/studio.lisp"
printf '%s\n' '(lxd (kind layout) (name "studio-layout") (payload (layout (root))))' > "$workspace/ide/layout.lxd"
ln -s "$root" "$workspace/ide/other"
printf 'Native manifest crash reproducer\nCLI: %s\nIDE: %s\n' "$CLI" "$PROGRAM"
uname -a
printf 'Stack limit (KiB): '; ulimit -s
if command -v clang++ >/dev/null; then clang++ --version; fi
if command -v sha256sum >/dev/null; then sha256sum "$CLI" "$PROGRAM"; fi
if command -v readelf >/dev/null; then readelf -h "$CLI" || printf "ELF header unavailable.\n"; fi
run_task() {
    (cd "$workspace" && "$CLI" ide-task "$workspace" "$PROGRAM" Demo "$1" '' Debug)
}
status=0
run_task test || status=$?
[[ $status == 1 ]] || build_fail "Expected failing test exit 1, got $status"
printf '%s\n' '(defn answer () 43)' > "$root/src/main.lisp"
run_task test
mkdir -p "$work/replay"
cp -a "$workspace/." "$work/replay/"
rm "$work/replay/ide/other"
ln -s "$work/replay/projects/Demo" "$work/replay/ide/other"
printf '\n=== MANIFEST BUILD ===\n'
status=0
run_task build || status=$?
printf '\nManifest build exit: %s\n' "$status"
if ((status == 139 || status == 134 || status == 138 || status == 132)); then
    printf '\n=== NATIVE DEBUGGER BACKTRACE (fresh fixture) ===\n'
    cd "$work/replay"
    args=("$CLI" ide-task "$work/replay" "$PROGRAM" Demo build '' Debug)
    if [[ ${NATIVE_CRASH_DEBUGGER:-auto} == none ]]; then
        printf 'Debugger disabled.\n'
    elif command -v gdb >/dev/null && [[ ${NATIVE_CRASH_DEBUGGER:-auto} != lldb ]]; then
        gdb -nx -batch -ex 'set pagination off' -ex 'set confirm off' -ex run -ex 'thread apply all bt 60' -ex 'info registers' --args "${args[@]}" || printf 'GDB exited with status %s\n' "$?"
    elif command -v lldb >/dev/null; then
        lldb --no-lldbinit --batch -o 'settings set target.disable-aslr false' -o run -k 'thread backtrace all' -k 'register read' -- "${args[@]}" || printf 'LLDB exited with status %s\n' "$?"
    else
        printf 'No native debugger found. In Termux, install one (for example: pkg install gdb) and rerun.\n'
    fi
    cd "$PROJECT"
elif ((status == 0)); then
    run_task build
    printf '\nThe direct fixture did not reproduce the crash. The original integration test remains authoritative.\n'
fi
printf '\nReport: %s\n' "$BUILD_REPORT_PATH"
exit "$status"
