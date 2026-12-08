#!/usr/bin/env bash
# The verified driver remains native while resuming already interpreted Console steps.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
root=$(cd "$(dirname "$0")/../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
cp "$root/lib/meta.lxs" .
if [[ -n "${META_IMAGE:-}" ]]; then
    cp "$META_IMAGE" meta.lxc
else
    "$@" eval '(compile-file "meta.lxs")'
fi
cat > callbacks.lxs <<'LAXIS'
(defcoroutine sample (n)
    (yield n)
    (let ((n (+ n 1))) (yield n))
    (+ n 2))
(def first (sample 40))
(def second (sample 10))
(assert-equal '((yield 40) (yield 10) (yield 41) (yield 11) (done 42) (done 12) (done unit))
              (list (first) (second) (first) (second) (first) (second) (first)))
(defcoroutine counting (limit)
    (let ((i 0))
        (loop (< i limit) (yield i) (set i (+ i 1)))
        i))
(def count-resume (counting 2))
(assert-equal '((yield 0) (yield 1) (done 2)) (list (count-resume) (count-resume) (count-resume)))
(def attempts 0)
(def retry (meta-coroutine-driver (fn ()
    (set attempts (+ attempts 1))
    (if (= attempts 1) (error "first step failed") '(done 42)))))
(assert-equal "first step failed" (try (retry) (catch error c (ex-message c))))
(assert-equal '((done 42) (done unit) 2) (list (retry) (retry) attempts))
(def bad-arity (meta-coroutine-driver (fn (x) x)))
(assert-equal ':arity-error (try (bad-arity) (catch error c (condition-type c))))
(def bad-target (meta-coroutine-driver 42))
(assert-equal ':type-error (try (bad-target) (catch error c (condition-type c))))
(def transition (let ((offset 2))
    (fn (state input) (list (< state 42) (+ state input) (+ state offset)))))
(def one (meta-coroutine 40 transition))
(def two (meta-coroutine 30 transition))
(assert-equal '((true 42) (true 32) (false 44) (true 35) (false unit))
              (list (one 2) (two 3) (one 2) (two 4) (one 100)))
(def bad-transition (meta-coroutine 0 (fn (x) x)))
(assert-equal ':arity-error (try (bad-transition 1) (catch error c (condition-type c))))
'meta-coroutine-callbacks-pass
LAXIS
test "$("$@" eval '(do (load "meta.lxs") (load "callbacks.lxs"))')" = meta-coroutine-callbacks-pass
test "$("$@" eval '(do (load "meta.lxc")
    (assert-equal (quote native) (car (function-info meta-coroutine-expression)))
    (assert-equal (quote native) (car (function-info meta-coroutine-driver)))
    (assert-equal (quote native) (car (function-info meta-coroutine)))
    (assert-equal (quote native) (car (function-info (meta-coroutine-driver (fn () (quote (done 1)))))))
    (load "callbacks.lxs"))')" = meta-coroutine-callbacks-pass
# An unrelated host primitive is not an ordinary same-runtime Console closure.
test "$("$@" eval '(do (load "meta.lxc")
    (let ((resume (meta-coroutine-driver car)))
         (try (resume) (catch error c (ex-message c)))))')" = '"compiled forwarding requires an ordinary verified native callable"'
echo 'PASS: native coroutine driver preserves Console closure state, ownership and errors'
