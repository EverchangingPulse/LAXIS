#!/usr/bin/env bash
# Offline-only compiler and ARM64/Bionic regression fixture.
set -euo pipefail
if (( $# != 3 )); then
    echo "Usage: $0 LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64" >&2
    exit 2
fi
bootstrap=$(realpath -- "$1")
llvm=$(realpath -- "$2")
qemu=$(realpath -- "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
cat > tailrec.lxs <<'LXS'
(defn walk (xs a b)
    (if (null? xs) (list a b)
        (let ((rest (cdr xs)))
            (walk rest b a))))
LXS
"$root/build-closed-source-assembly.sh" --boxed-entries tailrec.lxs:walk "$bootstrap" tailrec.S tailrec.lxs
grep -Eq '^[[:space:]]+b \.Llinked_boxed_0_loop$' tailrec.S
if grep -Eq '^[[:space:]]+bl \.Llinked_boxed_0$' tailrec.S; then
    echo 'Tail call unexpectedly re-entered the function prologue' >&2
    exit 1
fi
cp tailrec.S expected.S
for case in nontail wrong shadow; do
    case "$case" in
        nontail) form='(defn bad (x) (list (bad x)))'; expected='direct self-call in tail position';;
        wrong) form='(defn bad (x) (bad))'; expected='Wrong boxed self-call arity';;
        shadow) form='(defn bad (x) (let ((bad x)) (bad x)))'; expected='Boxed self-call is shadowed';;
    esac
    printf '%s\n' "$form" > bad.lxs
    if "$root/build-closed-source-assembly.sh" --boxed-entries bad.lxs:bad "$bootstrap" tailrec.S bad.lxs 2> rejected; then
        echo "Unexpected acceptance: $case" >&2
        exit 1
    fi
    grep -F "$expected" rejected
    cmp tailrec.S expected.S
done
"$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined \
    -I"$root/android-runtime" "$root/tests-boxed-tail-loop.c" tailrec.S \
    "$root"/android-runtime/{native-callables.c,native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S,runtime-bindings-transport.c} \
    "$root/standalone-runtime/value-arena.S" "$root/standalone-proof/bionic-test-tls.S" -o tailtest
timeout 15 "$qemu" ./tailtest
