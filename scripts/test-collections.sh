#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
cli=$(realpath "${1:-build/lisp}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
checks=0
check() {
    local name=$1 expression=$2 expected=$3 actual
    actual=$("$cli" eval "$expression")
    [[ "$actual" == "$expected" ]] || { printf 'FAIL %s: expected %s, got %s\n' "$name" "$expected" "$actual"; exit 1; }
    printf 'PASS %s\n' "$name"; checks=$((checks+1))
}
reject() {
    local name=$1 expression=$2 expected=$3
    if "$cli" eval "$expression" >"$work/error" 2>&1 || ! grep -F "$expected" "$work/error" >/dev/null; then
        cat "$work/error"; printf 'FAIL %s\n' "$name"; exit 1
    fi
    printf 'PASS %s\n' "$name"; checks=$((checks+1))
}
check 'vector Scheme API' '(do (def v (make-vector 3 8)) (list (vector? v) (vector-length v) (vector-ref v 1) (vector->list (vector-set v 1 4)) (vector->list v)))' '(true 3 8 (8 4 8) (8 8 8))'
check 'tuple round trip' '(do (def t (list->tuple (quote (1 2 3)))) (list (tuple? t) (vector? t) (tuple-size t) (tuple-ref t 0) (tuple->list t)))' '(true false 3 1 (1 2 3))'
check 'mutable array-list append, access, update and pop' '(do (def a (array-list 1 2)) (array-list-reserve! a 32) (array-list-add! a 3) (array-list-set! a 0 7) (list (array-list? a) (array-list-size a) (array-list-ref a 0) (array-list-pop! a) (array-list->list a)))' '(true 3 7 3 (7 2))'
check 'mutable array-list conversion and shared identity' '(do (def a (list->array-list (quote (1 2)))) (def b a) (array-list-add! b 3) (list (eq? a b) (array-list->list a)))' '(true (1 2 3))'
check 'mutable array-list parallel snapshots preserve aliases' '(do (def a (array-list 1)) (def b a) (list (parallel (do (array-list-add! a 2) (array-list-size b)) (array-list-size a)) (array-list->list a)))' '((2 1) (1))'
reject 'mutable array-list cannot escape parallel' '(parallel (array-list 1) 3)' 'parallel results must contain only immutable data'
reject 'mutable array-list nesting rejected' '(vector (array-list 1))' 'collection values must contain only immutable data'
reject 'array-list negative index' '(array-list-ref (array-list 1) -1)' 'index out of bounds'
reject 'array-list empty pop' '(array-list-pop! (array-list))' 'empty collection'
check 'dynamic array' '(do (def a (array 1 2)) (def b (array-insert (array-append a 4) 2 3)) (list (array? a) (array->list b) (array->list (array-pop (array-remove b 1))) (array->list a)))' '(true (1 2 3 4) (1 3) (1 2))'
check 'deque rotation Python convention' '(list (deque->list (deque-rotate (deque 1 2 3) 1)) (deque->list (deque-rotate (deque 1 2 3) -1)) (deque-empty? (deque-rotate (deque) 1)))' '((3 1 2) (2 3 1) true)'
check 'sorted set persistent balanced storage' '(do (def s (sorted-set 10 2 3 2)) (def t (sorted-set-remove (sorted-set-add s 1) 3)) (list (sorted-set->list s) (sorted-set->list t) (sorted-set-min t) (sorted-set-max t) (sorted-set-valid? t) (sorted-set-contains? t 3) (sorted-dictionary? t)))' '((2 3 10) (1 2 10) 1 10 true false false)'
check 'deque operations'  '(do (def d (deque 1 2)) (def e (deque-appendleft (deque-append d 3) 0)) (list (deque-front e) (deque-back e) (deque->list (deque-pop (deque-popleft e))) (deque->list d)))' '(0 3 (1 2) (1 2))'
check 'queue FIFO' '(do (def q (queue 1 2)) (def r (queue-enqueue q 3)) (list (queue-peek r) (queue->list (queue-dequeue r)) (queue->list q)))' '(1 (2 3) (1 2))'
check 'stack LIFO' '(do (def s (stack 1 2)) (def t (stack-push s 3)) (list (stack-peek t) (stack->list (stack-pop t)) (stack->list s)))' '(3 (1 2) (1 2))'
check 'doubly linked list' '(do (def d (doubly-linked-list 1 2 3)) (def e (doubly-linked-list-insert d 1 8)) (list (doubly-linked-list-front e) (doubly-linked-list-back e) (doubly-linked-list->list (doubly-linked-list-remove e 2)) (doubly-linked-list->list (doubly-linked-list-reverse d))))' '(1 3 (1 8 3) (3 2 1))'
check 'linked list ends and updates' '(do (def d (doubly-linked-list 1 2)) (def e (doubly-linked-list-append (doubly-linked-list-prepend d 0) 3)) (list (doubly-linked-list->list (doubly-linked-list-pop-back (doubly-linked-list-pop-front e))) (doubly-linked-list->list (doubly-linked-list-set d 1 9)) (doubly-linked-list->list d)))' '((1 2) (1 9) (1 2))'
check 'circular list wraps both directions' '(do (def r (circular-list 1 2 3)) (list (circular-list-ref r 4) (circular-list-ref r -1) (circular-list-ref r -9223372036854775808) (circular-list->list (circular-list-rotate r 1)) (circular-list->list (circular-list-rotate r -1))))' '(2 3 2 (2 3 1) (3 1 2))'
check 'circular list empty and singleton' '(list (circular-list-empty? (circular-list-rotate (circular-list) -4)) (circular-list-ref (circular-list 8) 99) (circular-list->list (circular-list-remove (circular-list 1) -5)))' '(true 8 ())'
check 'set typed keys and deduplication' '(do (def s (make-set 1 1 true "x" (quote x))) (list (set? s) (set-size s) (set-contains? s "x") (set-contains? s (quote x)) (set-size (set-remove s true)) (set-size s)))' '(true 4 true true 3 4)'
check 'set algebra' '(do (def a (make-set 1 2)) (def b (make-set 2 3)) (list (set-size (set-union a b)) (set-size (set-intersection a b)) (set-contains? (set-difference a b) 1) (set-size (set-symmetric-difference a b)) (set-subset? (make-set 2) a) (set-subset? b a)))' '(3 1 true 2 true false)'
check 'red black tree aliases and ordering' '(do (def t (red-black-tree 10 "ten" 2 "two" -7 "negative")) (list (sorted-dictionary? t) (red-black-tree? t) (sorted-dictionary-keys t) (red-black-tree-min t) (red-black-tree-max t) (red-black-tree-valid? t)))' '(true true (-7 2 10) (-7 . "negative") (10 . "ten") true)'
check 'tree typed key order and lookup' '(do (def t (sorted-dictionary "a" 5 (quote a) 4 true 3 2 1)) (list (sorted-dictionary-keys t) (sorted-dictionary-values t) (sorted-dictionary-get t (quote a)) (sorted-dictionary-get t 9 42)))' '((2 true a "a") (1 3 4 5) 4 42)'
check 'tree persistence and deletion' '(do (def t (sorted-dictionary-from-pairs (quote ((3 . 30) (2 . 20) (1 . 10))))) (def u (sorted-dictionary-set t 2 99)) (def v (sorted-dictionary-remove u 2)) (list (sorted-dictionary-get t 2) (sorted-dictionary-get u 2) (sorted-dictionary-keys v) (sorted-dictionary-valid? v) (sorted-dictionary-size (sorted-dictionary-remove v 8))))' '(20 99 (1 3) true 2)'
check 'tree missing key and stored nil' '(do (def t (sorted-dictionary 1 nil)) (list (sorted-dictionary-get t 1 5) (sorted-dictionary-get t 2 5) (sorted-dictionary-contains? t 1) (sorted-dictionary-contains? t 2)))' '(() 5 true false)'
check 'priority queue stable minimum heap' '(do (def h (priority-queue 3 "x" 1 "a" 1 "b")) (def j (priority-queue-push h 0 "z")) (list (priority-queue-peek j) (priority-queue->list (priority-queue-pop j)) (priority-queue->list h)))' '((0 . "z") ((1 . "a") (1 . "b") (3 . "x")) ((1 . "a") (1 . "b") (3 . "x")))'
check 'collection identity and nested immutable values' '(do (def t (tuple 4)) (def v (vector t)) (list (eq? t (vector-ref v 0)) (eq? t (tuple 4)) (tuple-ref (dictionary-get (dictionary 1 t) 1) 0)))' '(true false 4)'
check 'parallel isolated updates' '(do (parallel-limit 2) (def t (sorted-dictionary 1 2)) (def q (queue 7 8)) (parallel (sorted-dictionary-get (sorted-dictionary-set t 1 9) 1) (queue-peek (queue-dequeue q)) (sorted-dictionary-get t 1)))' '(9 8 2)'
check 'macro collection lookup' '(do (def t (sorted-dictionary (quote a) 17)) (defmacro lookup (k) (sorted-dictionary-get t k)) (lookup a))' '17'
check 'assignment set remains compatible' '(do (def x 1) (set x 2) x)' '2'
check 'collection representation' '(vector 1 2)' '<vector 2>'
reject 'invalid vector index' '(vector-ref (vector 1) -1)' 'index out of bounds'
reject 'invalid vector length' '(make-vector 1000001)' 'invalid vector size'
reject 'wrong type' '(vector-ref (tuple 1) 0)' 'expected vector'
reject 'empty circular access' '(circular-list-ref (circular-list) 1)' 'empty collection'
reject 'empty deque pop' '(deque-pop (deque))' 'empty collection'
reject 'empty queue dequeue' '(queue-dequeue (queue))' 'empty collection'
reject 'empty stack peek' '(stack-peek (stack))' 'empty collection'
reject 'empty priority queue' '(priority-queue-pop (priority-queue))' 'empty collection'
reject 'unsupported set key' '(make-set (list 1))' 'collection key must be'
reject 'unsupported sorted key' '(sorted-dictionary (list 1) 2)' 'collection key must be'
reject 'duplicate sorted key' '(sorted-dictionary 1 2 1 3)' 'duplicate sorted-dictionary key'
reject 'function in vector' '(vector (fn (x) x))' 'immutable data'
reject 'nested function in linked list' '(doubly-linked-list (list (fn (x) x)))' 'immutable data'
reject 'function in tree' '(sorted-dictionary 1 (fn (x) x))' 'immutable data'
reject 'function in heap' '(priority-queue 1 (fn (x) x))' 'immutable data'
reject 'priority type' '(priority-queue "high" 1)' 'integer'
check 'Lisp implementation and native foundation' '(list (car (function-info set-union)) (car (function-info set-subset?)) (car (function-info vector-empty?)) (car (function-info dictionary-keys)) (car (function-info sorted-dictionary-values)) (car (function-info circular-list-reverse)) (car (function-info set-contains?)) (car (function-info sorted-dictionary-set)))' '(function function function function function function native native)'
check 'Aliases share native or Lisp implementation' '(list (eq? vector-length vector-size) (eq? red-black-tree sorted-dictionary) (eq? red-black-tree-get sorted-dictionary-get) (eq? red-black-tree-keys sorted-dictionary-keys))' '(true true true true)'
check 'Set algebra keeps immutable typed keys' '(do (def a (make-set 1 true "x")) (def b (make-set 1 (quote x))) (def result (set-union a b)) (list (set-size result) (set-size a) (set-size b) (set-contains? (set-difference a b) true) (set-contains? (set-symmetric-difference a b) "x") (set-subset? (make-set) b)))' '(4 3 2 true true true)'
check 'Set algebra scales without repeated immutable insertions' '(do (def a (list->set (range 0 10000))) (def b (list->set (range 5000 15000))) (list (set-size (set-union a b)) (set-size (set-intersection a b)) (set-size (set-difference a b)) (set-size (set-symmetric-difference a b)) (set-subset? a (set-union a b))))' '(15000 5000 5000 10000 true)'
check 'Lisp algorithms in parallel branches' '(do (parallel-limit 2) (def a (make-set 1 2)) (def b (make-set 2 3)) (parallel (set-size (set-union a b)) (set-size (set-intersection a b)) (set-subset? a b)))' '(3 1 false)'
check 'Bootstrap closures isolated from user global rebinding' '(do (def set-contains? (fn (a b) false)) (set-size (set-intersection (make-set 1) (make-set 1))))' '1'
check 'Lisp collection algorithms available in macro phase' '(do (defphase-module CollectionExample (syntax (collection-answer) (defmacro collection-answer () (set-size (set-union (make-set 1) (make-set 2))))) (runtime ())) (import-phase CollectionExample syntax collection-answer) (collection-answer))' '2'
check 'Ordered and hash dictionary projections preserve pair semantics' '(do (def a (dictionary 7 (quote (1 2)))) (def b (sorted-dictionary 5 nil 3 (quote (8 9)))) (list (dictionary-keys a) (dictionary-values a) (sorted-dictionary-keys b) (sorted-dictionary-values b)))' '((7) ((1 2)) (3 5) ((8 9) ()))'
reject 'Set algebra validates both operands for empty input' '(set-intersection (make-set) (vector))' 'expected set'
reject 'Set subset validates both operands for empty input' '(set-subset? (make-set) nil)' 'expected set'
reject 'Empty predicate enforces native type' '(vector-empty? (tuple))' 'expected vector'
python3 - "$work/tree.lisp" <<'PY'
import random, sys
rng=random.Random(234)
reference={}
with open(sys.argv[1],'w') as f:
    def emit(s): print(s,file=f)
    emit('(def tree (sorted-dictionary))')
    emit('(def original tree)')
    def verify():
        emit('(assert-equal true (red-black-tree-valid? tree))')
        emit(f'(assert-equal {len(reference)} (sorted-dictionary-size tree))')
        keys=' '.join(map(str,sorted(reference)))
        vals=' '.join(str(reference[k]) for k in sorted(reference))
        emit(f"(assert-equal '({keys}) (sorted-dictionary-keys tree))")
        emit(f"(assert-equal '({vals}) (sorted-dictionary-values tree))")
    for i in range(5000):
        k=rng.randrange(-200,201)
        if rng.random()<.57:
            reference[k]=i
            emit(f'(set tree (sorted-dictionary-set tree {k} {i}))')
        else:
            reference.pop(k,None)
            emit(f'(set tree (sorted-dictionary-remove tree {k}))')
        emit('(assert-equal true (red-black-tree-valid? tree))')
        if i%29==0: verify()
    for k in rng.sample(list(reference),len(reference)):
        del reference[k]; emit(f'(set tree (sorted-dictionary-remove tree {k}))'); verify()
    emit('(assert-equal 0 (sorted-dictionary-size original))')
    emit('(print "Randomized red-black tree checks passed")')
PY
"$cli" run "$work/tree.lisp"
printf 'PASS 5000 randomized updates and full deletion, with balance and reference-model checks\n'; checks=$((checks+1))
cat > "$work/library.lisp" <<'LISP'
(def ordered (sorted-dictionary 3 7 1 2))
(def pending (queue 5 6))
LISP
cat > "$work/verify.lisp" <<'LISP'
(assert-equal 7 (sorted-dictionary-get ordered 3))
(assert-equal 5 (queue-peek pending))
LISP
"$cli" compile-library "$work/library.lisp" "$work/library.nlir"
"$cli" run-compiled "$work/library.lisp" "$work/library.nlir" "$work/verify.lisp"
printf 'PASS compiled library forms construct collections\n'; checks=$((checks+1))
printf '%s advanced collection test groups passed\n' "$checks"
