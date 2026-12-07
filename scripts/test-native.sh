#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
compiler=${CXX:-clang++}
lisp=${1:-build/lisp}
lisp=$(realpath "$lisp")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
arch=$(uname -m)
count=0
check() {
    local definition=$1 expression=$2 expected actual
    shift 2
    expected=$("$lisp" eval "$expression")
    case "$expected" in true) expected=1;; false) expected=0;; esac
    "$lisp" emit-arm64 "$definition" > "$work/expression.lxc"
    if [[ "$arch" == aarch64 || "$arch" == arm64 ]]; then
        "$compiler" -O2 examples/native_driver.cpp -x assembler "$work/expression.lxc" -x none -o "$work/native-expression"
        actual=$("$work/native-expression" "$@")
        [[ "$actual" == "$expected" ]] || { printf 'FAIL: %s: expected %s, got %s\n' "$expression" "$expected" "$actual"; exit 1; }
        printf 'PASS native: %s -> %s\n' "$expression" "$actual"
    else
        "$compiler" --target=aarch64-linux-android21 -x assembler "$work/expression.lxc" -x none -c -o "$work/expression.o"
        printf 'PASS cross-assembly: %s (execution not tested)\n' "$expression"
    fi
    count=$((count+1))
}
check '(* (+ 10 20) 3)' '(* (+ 10 20) 3)'
check '(defn sum ((a :i64) (b :i64)) :i64 (+ a b))' '(do (defn sum ((a :i64) (b :i64)) :i64 (+ a b)) (sum 23 19))' 23 19
check '(defn sum ((a :i64) (b :i64)) :i64 (+ a b))' '(do (defn sum ((a :i64) (b :i64)) :i64 (+ a b)) (sum 9223372036854775807 1))' 9223372036854775807 1
check '(defn max ((a :i64) (b :i64)) :i64 (if (> a b) a b))' '(do (defn max ((a :i64) (b :i64)) :i64 (if (> a b) a b)) (max -9 5))' -9 5
check '(defn max ((a :i64) (b :i64)) :i64 (if (> a b) a b))' '(do (defn max ((a :i64) (b :i64)) :i64 (if (> a b) a b)) (max 9 -5))' 9 -5
check '(defn f ((a :i64) (b :i64) (c :i64)) :i64 (- (* a b) c))' '(do (defn f ((a :i64) (b :i64) (c :i64)) :i64 (- (* a b) c)) (f 7 -3 2))' 7 -3 2
check '(defn f ((a :bool) (b :i64)) :i64 (if a b (- 0 b)))' '(do (defn f ((a :bool) (b :i64)) :i64 (if a b (- 0 b))) (f false 9))' 0 9
check '(defn f ((a :i64)) :bool (< a 0))' '(do (defn f ((a :i64)) :bool (< a 0)) (f -4))' -4
check '(defn f ((a :i64) (b :i64) (c :i64) (d :i64) (e :i64) (f :i64) (g :i64) (h :i64)) :i64 (+ a h))' '(do (defn f ((a :i64) (b :i64) (c :i64) (d :i64) (e :i64) (f :i64) (g :i64) (h :i64)) :i64 (+ a h)) (f 1 2 3 4 5 6 7 8))' 1 2 3 4 5 6 7 8
check '(defn f ((a :i64)) :i64 (if (< a 0) (if (= a -2) 12 20) 30))' '(do (defn f ((a :i64)) :i64 (if (< a 0) (if (= a -2) 12 20) 30)) (f -2))' -2
check '(defn sumdown ((n :i64) (acc :i64)) :i64 (if (= n 0) acc (sumdown (- n 1) (+ acc n))))' '(do (defn sumdown ((n :i64) (acc :i64)) :i64 (if (= n 0) acc (sumdown (- n 1) (+ acc n)))) (sumdown 1000000 0))' 1000000 0
check '(defn fact-tail ((n :i64) (acc :i64)) :i64 (if (< n 2) acc (fact-tail (- n 1) (* acc n))))' '(do (defn fact-tail ((n :i64) (acc :i64)) :i64 (if (< n 2) acc (fact-tail (- n 1) (* acc n)))) (fact-tail 20 1))' 20 1
check '(defn rotate ((n :i64) (a :i64) (b :i64) (c :i64) (d :i64) (e :i64) (f :i64) (g :i64)) :i64 (if (= n 0) (+ (* a 100) g) (rotate (- n 1) b c d e f g a)))' '(do (defn rotate ((n :i64) (a :i64) (b :i64) (c :i64) (d :i64) (e :i64) (f :i64) (g :i64)) :i64 (if (= n 0) (+ (* a 100) g) (rotate (- n 1) b c d e f g a))) (rotate 100001 1 2 3 4 5 6 7))' 100001 1 2 3 4 5 6 7
check '(defn parity ((n :i64) (p :bool)) :bool (if (= n 0) p (parity (- n 1) (= p false))))' '(do (defn parity ((n :i64) (p :bool)) :bool (if (= n 0) p (parity (- n 1) (= p false)))) (parity 100001 true))' 100001 1
check '(defn branch ((n :i64) (acc :i64)) :i64 (if (= n 0) acc (if (> n 10) (branch (- n 2) (+ acc 2)) (branch (- n 1) (+ acc 1)))))' '(do (defn branch ((n :i64) (acc :i64)) :i64 (if (= n 0) acc (if (> n 10) (branch (- n 2) (+ acc 2)) (branch (- n 1) (+ acc 1))))) (branch 100001 0))' 100001 0
check '(defn base ((n :i64)) :i64 (if (= n 0) 42 (base (- n 1))))' '(do (defn base ((n :i64)) :i64 (if (= n 0) 42 (base (- n 1)))) (base 0))' 0
check '(defn fib ((n :i64) (a :i64) (b :i64)) :i64 (if (= n 0) a (fib (- n 1) b (+ a b))))' '(do (defn fib ((n :i64) (a :i64) (b :i64)) :i64 (if (= n 0) a (fib (- n 1) b (+ a b)))) (fib 92 0 1))' 92 0 1
check '(defn fib ((n :i64) (a :i64) (b :i64)) :i64 (if (= n 0) a (fib (- n 1) b (+ a b))))' '(do (defn fib ((n :i64) (a :i64) (b :i64)) :i64 (if (= n 0) a (fib (- n 1) b (+ a b)))) (fib 1000000 0 1))' 1000000 0 1
check '(defn f ((x :i64)) :i64 (if true (+ x 0) (* x 42)))' '(do (defn f ((x :i64)) :i64 (if true (+ x 0) (* x 42))) (f -42))' -42
check '(defn f ((x :i64)) :i64 (+ x 4095))' '(do (defn f ((x :i64)) :i64 (+ x 4095)) (f 9223372036854775807))' 9223372036854775807
check '(defn f ((x :i64)) :bool (> x 42))' '(do (defn f ((x :i64)) :bool (> x 42)) (f 43))' 43
check '(* (+ 9223372036854775807 1) 2)' '(* (+ 9223372036854775807 1) 2)'
if [[ "$arch" == aarch64 || "$arch" == arm64 ]]; then
    printf '%s native cases executed on %s\n' "$count" "$arch"
else
    printf '%s cases cross-assembled on %s; native execution not tested\n' "$count" "$arch"
fi
