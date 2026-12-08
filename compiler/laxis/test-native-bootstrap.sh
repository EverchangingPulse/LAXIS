#!/usr/bin/env bash
# The command may start with an ARM64 emulator followed by the candidate CLI.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_tree=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
cat > smoke.lxs <<'LAXIS'
(+ 40 2)
LAXIS
cat > alias.lxs <<'LAXIS'
(def vector-length vector-size)
LAXIS
cat > empty.lxs <<'LAXIS'
(defn vector-empty? (collection) (= (vector-size collection) 0))
LAXIS
cat > promise.lxs <<'LAXIS'
(do (force (make-promise (fn () 42))))
LAXIS
# Replay the unchanged collections prefix through its public Force declaration.
# The separate budgeted closure and later declarations have their own load gates.
sed '/^; A permit gates admission only/,$d' "$source_tree/lib/collections.lxs" > promise-kernel.lxs
head -n 150 "$source_tree/lib/collections.lxs" > promise-budget-kernel.lxs
cat > promise-budget-fail.lxs <<'LAXIS'
(defn budget-fail () (error "retry this"))
LAXIS
cat > promise-budget-use.lxs <<'LAXIS'
(let-values (((ok v) (force-with-budget (semaphore 1) (make-promise (fn () 42))))) (if ok v 0))
LAXIS

cat > promise-answer.lxs <<'LAXIS'
(defn native-answer () (+ 40 2))
LAXIS
sed '/^(defn alien-records?/,$d' "$source_tree/lib/alien-git.lxs" > alien-validate.lxs
cat > inline-def.lxs <<'LAXIS'
(do (def score 42) score)
LAXIS
cat > inline-set.lxs <<'LAXIS'
(do (def score 0) (set score 42) score)
LAXIS
cat > inline-class.lxs <<'LAXIS'
(do (defclass Parcel () (x)) (slot (new Parcel 42) 'x))
LAXIS
cat > inline-function.lxs <<'LAXIS'
(do (defn parity-float ((x :f64)) :f64 x) (parity-float 1.5))
LAXIS
check() {
    local expression=$1 expected=$2 actual
    shift 2
    actual=$("$@" eval "$expression")
    if [[ $actual != "$expected" ]]; then
        printf 'Expected %s, got %s for %s\n' "$expected" "$actual" "$expression" >&2
        exit 1
    fi
}
check '(compile-file "smoke.lxs")' '"smoke.lxc"' "$@"
check '(load "smoke.lxc")' '42' "$@"
check '(compile-file "alias.lxs")' '"alias.lxc"' "$@"
check '(do (load "alias.lxc") (list (eq? vector-length vector-size) (vector-length (vector 1 2))))' '(true 2)' "$@"
check '(compile-file "empty.lxs")' '"empty.lxc"' "$@"
check '(do (load "empty.lxc") (list (vector-empty? (vector)) (vector-empty? (vector 42))))' '(true false)' "$@"
check '(compile-file "promise.lxs")' '"promise.lxc"' "$@"
check '(load "promise.lxc")' '42' "$@"
check '(compile-file "promise-kernel.lxs")' '"promise-kernel.lxc"' "$@"
check '(do (load "promise-kernel.lxc") (load "promise.lxc"))' '42' "$@"
check '(compile-file "promise-answer.lxs")' '"promise-answer.lxc"' "$@"
check '(do (load "promise-kernel.lxc") (load "promise-answer.lxc") (force (make-promise native-answer)))' '42' "$@"
check '(compile-file "promise-budget-kernel.lxs")' '"promise-budget-kernel.lxc"' "$@"
check '(compile-file "promise-budget-use.lxs")' '"promise-budget-use.lxc"' "$@"
check '(do (load "promise-budget-kernel.lxc") (load "promise-budget-use.lxc"))' '42' "$@"
check "(do (load \"promise-budget-kernel.lxc\") (load \"promise-answer.lxc\")
  (def p (make-promise native-answer))
  (def force (fn (value) 999))
  (def permit (semaphore 1))
  (semaphore-acquire! permit 0)
  (let-values (((denied ignored) (force-with-budget permit p)))
    (let ((state (raw-slot p 'state)))
      (semaphore-release! permit)
      (let-values (((admitted value) (force-with-budget permit p)))
        (list denied ignored state admitted value (force p))))))" '(false unit pending true 42 999)' "$@"

check '(compile-file "promise-budget-fail.lxs")' '"promise-budget-fail.lxc"' "$@"
check "(do (load \"promise-budget-kernel.lxc\") (load \"promise-budget-fail.lxc\")
  (def p (make-promise budget-fail)) (def permit (semaphore 1))
  (list (try (force-with-budget permit p) (catch error c (ex-message c)))
        (raw-slot p 'state)
        (try (force-with-budget permit p) (catch error c (ex-message c)))
        (semaphore-acquire! permit 0)))" '("retry this" pending "retry this" true)' "$@"

check '(compile-file "alien-validate.lxs")' '"alien-validate.lxc"' "$@"
check "(do (load \"alien-validate.lxc\")
  (list (alien-edit? '(edit entity (parent) (dep) (absent) (present 42)))
        (alien-edit? '(edit entity (dup dup) nil (absent) (present 42)))
        (alien-edit? '(edit entity nil nil (absent 7) (present 42)))
        (alien-state-entry? '(entity (present 42)))
        (alien-state-entry? '(nil (present 42)))))" '(true false false true false)' "$@"
check '(compile-file "inline-def.lxs")' '"inline-def.lxc"' "$@"
check '(compile-file "inline-set.lxs")' '"inline-set.lxc"' "$@"
check '(do (def score -1) (list (load "inline-def.lxc") score))' '(42 42)' "$@"
check '(do (def score -1) (list (load "inline-set.lxc") score))' '(42 42)' "$@"
# The complete initializer and tail must authenticate before changing the root.
printf '(do (def score 1) (set score 42) score)\n' > inline-set.lxs
check '(do (def score -1) (try (load "inline-set.lxc") (catch error condition unit)) score)' '-1' "$@"
check '(compile-file "inline-class.lxs")' '"inline-class.lxc"' "$@"
check '(do (defclass Parcel () (old)) (list (load "inline-class.lxc") (class? Parcel)))' '(42 true)' "$@"
check '(compile-file "inline-function.lxs")' '"inline-function.lxc"' "$@"
check '(do (defn parity-float (x) 99) (list (load "inline-function.lxc") (parity-float 2.5)))' '(1.5 2.5)' "$@"
