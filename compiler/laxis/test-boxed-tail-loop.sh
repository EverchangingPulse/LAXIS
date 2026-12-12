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
    a
    (if (null? xs) (list a b)
        (let ((rest (cdr xs)))
            (do a (walk rest b a)))))
LXS
cat > boxed_ops.lxs <<'LXS'
(defn boxed-eq2 (a b) (eq? a b))
(defn boxed-at2 (xs i) (at xs i))
(defn boxed-add2 (a b) (+ a b))
(defn boxed-f64-literal () 1.0000000000000002)
(defn boxed-negative-zero () -0.0)
(defn boxed-big-positive () 18446744073709551616n)
(defn boxed-big-negative () -18446744073709551616n)
(defn boxed-big-small () -129n)
(defn boxed-big-boundary () 127n)
(defn rewrite (event argument)
    (set event argument)
    (let ((event 1))
        (set event (+ event 1))
        (set argument event))
    (list event argument))
(defn assignment-result (x y) (set x y))
(defn assignment-error (x) (set x (car x)) x)
(defn boxed-at-least2 (a b) (>= a b))
(defn boxed-at-most2 (a b) (<= a b))
(defn boxed-error-message (value) (try (error value) (catch error c (ex-message c))))
(defn boxed-error-type () (try (error (condition ':error "preserved" 17)) (catch error c (ex-data c))))
(defn boxed-dict-order ()
    (let ((n 0))
        (let ((table (dictionary "left" (set n (+ n 1)) "right" (set n (+ n 1)))))
            (list (dictionary-get table "left") (dictionary-get table "right")))))
(defn boxed-dict-duplicate () (dictionary "repeat" 1 "repeat" 2))
(defn boxed-dict-empty () (dictionary-get (dictionary) "missing"))
LXS
{
    printf '(defn wide-cond (key) (cond'
    for ((i=0; i<96; ++i)); do printf ' ((eq? key %d) %d)' "$i" "$i"; done
    printf ' (else -1)))\n'
    printf '(defn wide-list () (let ((n 0)) (list'
    for ((i=0; i<180; ++i)); do printf ' (set n (+ n 1))'; done
    printf ')))\n'
} >> boxed_ops.lxs
"$root/build-closed-source-assembly.sh" --boxed-entries \
    tailrec.lxs:walk,bytecode.lxs:bc-find,boxed_ops.lxs:boxed-eq2,boxed_ops.lxs:boxed-at2,boxed_ops.lxs:boxed-add2,boxed_ops.lxs:boxed-f64-literal,boxed_ops.lxs:boxed-negative-zero,boxed_ops.lxs:boxed-big-positive,boxed_ops.lxs:boxed-big-negative,boxed_ops.lxs:boxed-big-small,boxed_ops.lxs:boxed-big-boundary,boxed_ops.lxs:rewrite,boxed_ops.lxs:assignment-result,boxed_ops.lxs:assignment-error,boxed_ops.lxs:wide-cond,boxed_ops.lxs:wide-list,boxed_ops.lxs:boxed-at-least2,boxed_ops.lxs:boxed-at-most2,boxed_ops.lxs:boxed-error-message,boxed_ops.lxs:boxed-error-type,boxed_ops.lxs:boxed-dict-order,boxed_ops.lxs:boxed-dict-duplicate,boxed_ops.lxs:boxed-dict-empty \
    "$bootstrap" tailrec.S tailrec.lxs "$root/../../lib/bytecode.lxs" boxed_ops.lxs
for n in 0 1; do
    grep -Eq "^[[:space:]]+b \.Llinked_boxed_${n}_loop$" tailrec.S
    if grep -Eq "^[[:space:]]+bl \.Llinked_boxed_${n}$" tailrec.S; then
        echo 'Tail call unexpectedly re-entered the function prologue' >&2
        exit 1
    fi
done
cp tailrec.S expected.S
for case in nontail wrong shadow empty_do improper_do shadow_do unknown_set malformed_set odd_dictionary; do
    case "$case" in
        odd_dictionary) form='(defn bad () (dictionary "key"))'; expected='Native dictionary requires at most 128 key/value pairs';;
        unknown_set) form='(defn bad (x) (set unknown x))'; expected='Boxed set requires a lexical local or parameter';;
        malformed_set) form='(defn bad (x) (set x))'; expected='Boxed set expects a binding and a value';;
        empty_do) form='(defn bad () (do))'; expected='Boxed do needs 1..32 expressions';;
        improper_do) form='(defn bad () (do 1 . 2))'; expected='Improper boxed do';;
        shadow_do) form='(defn bad (do) (do 1))'; expected='Invalid or duplicate boxed parameter';;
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
    "$root/standalone-runtime/value-arena.S" "$root/standalone-proof/bionic-test-tls.S" -lm -o tailtest
timeout 15 "$qemu" ./tailtest
