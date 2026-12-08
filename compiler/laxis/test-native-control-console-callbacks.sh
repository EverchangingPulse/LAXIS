#!/usr/bin/env bash
# The library stays native. Console callbacks keep the behavior and captured
# scope of their ordinary interpreted definitions.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
root=$(cd "$(dirname "$0")/../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
cp "$root/lib/control.lxs" .
sed -n '/^(defn sequence-any? /,+1p' "$root/lib/sequence.lxs" > sequence.lxs
sed -n '/^(defn meta-assoc /,+2p' "$root/lib/meta.lxs" > meta.lxs
printf '(load "sequence.lxs")\n(load "meta.lxs")\n(load "control.lxs")\n' > phase.lxs
"$@" eval '(compile-file "phase.lxs")'
cat > callbacks.lxs <<'LAXIS'
(assert-equal 42 (with-control (+ 40 2)))
(assert-equal 42 (with-control (+ 2 (call/cc (fn (k) (k 40) 100)))))
(assert-equal 42 (with-effect-handlers (list (list 'inc (fn (x k) (k (+ x 2))))) (perform 'inc 40)))
(assert-equal 42 (let ((f (let ((x 40)) (fn (n) (+ x n)))))
                   (control-call f '(2) (fn (x) x) nil)))
(assert-equal '((4 3) 3)
    (let ((counter 0))
        (list (control-call (fn (a b) (+ a b))
                           (list (do (set counter (+ counter 1)) counter)
                                 (do (set counter (+ counter 2)) counter))
                           (fn (value) (list value counter)) nil)
              counter)))
(assert-equal ':arity-error
    (try (control-call (fn (x) x) '(40 2) (fn (x) (error "continuation ran")) nil)
         (catch error c (condition-type c))))
(assert-equal "Unhandled control effect: missing"
    (try (with-effect-handlers nil (perform 'missing 40)) (catch error c (ex-message c))))
'control-console-callbacks-pass
LAXIS
test "$("$@" eval '(do (load "phase.lxs") (load "callbacks.lxs"))')" = 'control-console-callbacks-pass'
test "$("$@" eval '(do (load "phase.lxc") (assert-equal (quote native) (car (function-info control-compile))) (load "callbacks.lxs"))')" = 'control-console-callbacks-pass'
echo 'PASS: native Control and interpreted Console callbacks preserve results, lexical capture, order, and error precedence'
