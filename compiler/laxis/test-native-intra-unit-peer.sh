#!/usr/bin/env bash
# The retry path must not treat a missing, duplicated, or imported symbol
# as a source-declared peer. All fixtures run from this disposable directory.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
root=$(cd "$(dirname "$0")/../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
cat > caller.lxs <<'LAXIS'
(defn named-native-caller (n)
    (let ((x n))
        (set x (+ x 2))
        (named-native-peer x)))
LAXIS
printf '(defn named-native-peer (x) (+ x 2))\n' > sibling.lxs
cat caller.lxs sibling.lxs > peer.lxs
cat sibling.lxs caller.lxs > earlier.lxs
cat caller.lxs sibling.lxs sibling.lxs > duplicate.lxs
{ printf '(load "sibling.lxs")\n'; cat caller.lxs; } > imported.lxs
test "$("$@" eval '(compile-file "peer.lxs")')" = '"peer.lxc"'
test "$("$@" eval '(do (load "peer.lxc") (list (car (function-info named-native-caller)) (named-native-caller 38)))')" = '(native 42)'
test "$("$@" eval '(compile-file "earlier.lxs")')" = '"earlier.lxc"'
test "$("$@" eval '(do (load "earlier.lxc") (list (car (function-info named-native-caller)) (named-native-caller 38)))')" = '(native 42)'

compile_rejected() {
    local source=$1
    shift
    if "$@" eval "(compile-file \"$source.lxs\")" > "$source.log" 2>&1 || [[ -e "$source.lxc" ]]; then
        echo "Expected rejection: $source.lxs" >&2
        exit 1
    fi
}
pids=()
for fixture in caller duplicate imported; do
    compile_rejected "$fixture" "$@" &
    pids+=("$!")
done
for pid in "${pids[@]}"; do wait "$pid"; done
test -s caller.log && test -s duplicate.log && test -s imported.log
test ! -e caller.lxc && test ! -e duplicate.lxc && test ! -e imported.lxc
# The preferred scalar emitter cannot call this helper, but the normal
# checked lexical emitter already has an authenticated route for ag-member?.
printf "(defn same-file-profile (n) (if (ag-member? n '(ready)) 42 17))\n" > scope.lxs
grep '^[(]defn ag-member?' "$root/lib/assistant.lxs" >> scope.lxs
test "$("$@" eval '(compile-file "scope.lxs")')" = '"scope.lxc"'
test "$("$@" eval '(do (load "scope.lxc") (list (car (function-info same-file-profile)) (same-file-profile (quote ready)) (same-file-profile (quote missing))))')" = '(native 42 17)'
# Inline callbacks are still authenticated against the parent source unit.
cat > filter.lxs <<'LAXIS'
(defn named-native-filter (xs)
    (do (filter (fn (value) (named-native-predicate value)) xs)))
(defn named-native-predicate (value) (< 1 value))
LAXIS
cat > comprehension.lxs <<'LAXIS'
(defn named-native-comprehension (xs)
    (do (for/list ((value xs) (where (named-native-predicate value))) value)))
(defn named-native-predicate (value) (< 1 value))
LAXIS
test "$("$@" eval '(compile-file "filter.lxs")')" = '"filter.lxc"'
test "$("$@" eval '(do (load "filter.lxc") (list (car (function-info named-native-filter)) (named-native-filter (quote (1 2 3)))))')" = '(native (2 3))'
test "$("$@" eval '(compile-file "comprehension.lxs")')" = '"comprehension.lxc"'
test "$("$@" eval '(do (load "comprehension.lxc") (list (car (function-info named-native-comprehension)) (named-native-comprehension (quote (1 2 3)))))')" = '(native (2 3))'
echo 'PASS: verified same-unit calls from inline filter and comprehension predicates'
echo 'PASS: captured earlier and later verified native peers; missing, duplicate, and imported peers were rejected'
