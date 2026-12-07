#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
lisp=$(realpath "${1:-build/lisp}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
awk '/^\(defn bootstrap-error /{found=1} /^\(defn bootstrap-compile-buffer /{found=0} found' android/app/src/main/assets/studio.lisp > "$work/compiler.lisp"
arch=$(uname -m)
count=0
check() {
    local form=$1 eval_form=$2 expected actual
    shift 2
    cp "$work/compiler.lisp" "$work/run.lisp"
    printf '\n(def result (bootstrap-compile (quote %s)))\n(assert-equal true (car result))\n(print (at result 2))\n' "$form" >> "$work/run.lisp"
    "$lisp" run "$work/run.lisp" | python3 -c 'import json,sys; print(json.loads(sys.stdin.read()),end="")' > "$work/code.lxc"
    expected=$("$lisp" eval "$eval_form")
    case "$expected" in true) expected=1;; false) expected=0;; esac
    if [[ "$arch" == aarch64 || "$arch" == arm64 ]]; then
        clang++ -O2 examples/native_driver.cpp -x assembler "$work/code.lxc" -x none -o "$work/native"
        actual=$("$work/native" "$@")
        [[ "$actual" == "$expected" ]] || { echo "FAIL: $form expected $expected got $actual"; exit 1; }
        echo "PASS Lisp backend native: $form => $actual"
    else
        clang++ --target=aarch64-linux-android21 -x assembler "$work/code.lxc" -x none -c -o "$work/code.o"
        echo "PASS Lisp backend cross-assembly: $form (expected $expected; execution not tested)"
    fi
    count=$((count+1))
}
check '(* (+ 10 20) 3)' '(* (+ 10 20) 3)'
check '-9223372036854775808' '-9223372036854775808'
check '-65537' '-65537'
check '9223372036854775807' '9223372036854775807'
check '(defn sum ((a :i64) (b :i64)) :i64 (+ a b))' '(do (defn sum ((a :i64) (b :i64)) :i64 (+ a b)) (sum 9223372036854775807 1))' 9223372036854775807 1
check '(defn f ((a :bool) (b :i64)) :i64 (if a b (- 0 b)))' '(do (defn f ((a :bool) (b :i64)) :i64 (if a b (- 0 b))) (f false 9))' 0 9
check '(defn f ((a :i64)) :bool (< a 0))' '(do (defn f ((a :i64)) :bool (< a 0)) (f -4))' -4
check '(defn f ((a :i64)) :i64 (if (< a 0) (if (= a -2) 12 20) 30))' '(do (defn f ((a :i64)) :i64 (if (< a 0) (if (= a -2) 12 20) 30)) (f -2))' -2
check '(defn f ((a :i64) (b :i64) (c :i64) (d :i64) (e :i64) (f :i64) (g :i64) (h :i64)) :i64 (+ a h))' '(do (defn f ((a :i64) (b :i64) (c :i64) (d :i64) (e :i64) (f :i64) (g :i64) (h :i64)) :i64 (+ a h)) (f 1 2 3 4 5 6 7 8))' 1 2 3 4 5 6 7 8
for form in '(+ true 1)' '(if 1 2 3)' '(if true 1 false)' '(unknown 1 2)' '(defn f ((a :i64) (a :i64)) :i64 a)' '(defn f ((a :i64)) :bool a)' '(defn f ((a :i64)) :i64 (f a))'; do
    cp "$work/compiler.lisp" "$work/reject.lisp"
    printf '\n(assert-equal false (car (bootstrap-compile (quote %s))))\n' "$form" >> "$work/reject.lisp"
    "$lisp" run "$work/reject.lisp"
    echo "PASS Lisp backend rejection: $form"
done
printf '%s Lisp compiler assembly cases, 7 invalid forms rejected\n' "$count"
