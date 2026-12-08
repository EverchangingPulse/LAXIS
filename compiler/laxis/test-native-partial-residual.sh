#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
mkdir -p src/lib
cp "$source_root/lib/sequence.lxs" src/lib/
# Use the original definition slices, not adapters or interpreted replacements.
awk '/^\(defn / { keep=($2=="meta-assoc" || $2=="meta-get" || $2=="meta-headed?" || $2=="meta-integer-op?") }
     /^\(defmacro / { keep=0 } keep {print}' "$source_root/lib/meta.lxs" > src/lib/residual-meta-support.lxs
sed -n '/^(defn partial-constant? /,$p' "$source_root/lib/optimizer.lxs" > src/lib/residual-original.lxs
cat > residual.lxs <<'LAXIS'
(load "src/lib/sequence.lxs")
(load "src/lib/residual-meta-support.lxs")
(load "src/lib/residual-original.lxs")
LAXIS
test "$("$@" eval '(compile-file "residual.lxs")')" = '"residual.lxc"'
test "$("$@" eval '(do (load "residual.lxc") (list (car (function-info partial-residual)) (car (function-info partial-residual-let)) (car (function-info meta-get)) (car (function-info sequence-all?))))')" = '(native native native native)'
cat > contract.lxs <<'LAXIS'
(defn result (expression constants depth)
    (try (partial-residual expression constants depth) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result 42 nil 16) (result 'x '((x 17)) 16) (result 'unbound nil 16)
      (result '(quote (+ 1 2)) nil 16)
      (result '(+ 12 30) nil 16) (result '(* x 6) '((x 7)) 16)
      (result '(if true (+ 15 27) (irrelevant)) nil 16)
      (result '(if false (irrelevant) (+ 39 3)) nil 16)
      (result '(if unknown (+ 1 2) (* 3 4)) nil 16)
      (result '(let ((x (+ 1 2))) (+ x 39)) nil 16)
      (result '(opaque (+ 1 2)) nil 16)
      (result '(+ 1 2) nil 0))
LAXIS
native=$("$@" eval '(do (load "residual.lxc") (load "contract.lxs"))')
reference=$("$@" eval '(do (load "residual.lxs") (load "contract.lxs"))')
test "${native//residual.lxc/residual.lxs}" = "$reference" || {
    printf 'Native: %s\nInterpreter: %s\n' "$native" "$reference" >&2
    exit 1
}
case "$native" in
    *'42 42 42 42 (if unknown 3 12) 42 (opaque (+ 1 2)) ('*'Partial residualization limit'*) ;;
    *) printf 'Unexpected residualization result: %s\n' "$native" >&2; exit 1 ;;
esac
cat > rebind.lxs <<'LAXIS'
(def calls 0)
(defn meta-headed? (form name) (set calls (+ calls 1)) true)
(list (partial-residual 'x '((x 42)) 16)
      (try (partial-residual '(+ 1 2) nil 16) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "residual.lxc") (load "rebind.lxs"))')
case "$rejected" in
    '(42 "'*'verified native target: meta-headed?'*' 0)'|'(42 "'*'original meta-headed? binding'*' 0)') ;;
    *) printf 'Unexpected rebound residualizer dependency: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original partial residualization matches twelve in-memory interpreter cases and complete error traces'
