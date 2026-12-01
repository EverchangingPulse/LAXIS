#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
cli=$(realpath "${1:-build/lisp}")
program="$PWD/android/app/src/main/assets/studio.lisp"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
checks=0
check() {
    local name=$1 expression=$2 expected=$3 actual
    actual=$("$cli" eval "$expression")
    [[ "$actual" == "$expected" ]] || { printf 'FAIL %s: expected %s, got %s\n' "$name" "$expected" "$actual"; exit 1; }
    printf 'PASS %s\n' "$name"
    checks=$((checks+1))
}
reject() {
    local name=$1 expression=$2 expected=$3
    if "$cli" eval "$expression" >"$work/error" 2>&1 || ! grep -F "$expected" "$work/error" >/dev/null; then
        cat "$work/error"; printf 'FAIL %s\n' "$name"; exit 1
    fi
    printf 'PASS %s\n' "$name"
    checks=$((checks+1))
}
check 'empty dictionary' '(dictionary-size (dictionary))' 0
check 'alternating typed keys' '(do (def m (dictionary (quote alpha) 1 "alpha" 2 3 4 true 5)) (list (dictionary-get m (quote alpha)) (dictionary-get m "alpha") (dictionary-get m 3) (dictionary-get m true)))' '(1 2 4 5)'
check 'dotted pairs preserve cdr' '(do (def m (dictionary-from-pairs (quote ((a . 1) (b . (2 3)))))) (list (dictionary-get m (quote a)) (dictionary-get m (quote b))))' '(1 (2 3))'
check 'dictionary type and membership' '(do (def m (dictionary (quote x) nil)) (list (dictionary? m) (dictionary? nil) (dictionary-contains? m (quote x)) (dictionary-contains? m (quote y))))' '(true false true false)'
check 'missing defaults versus stored nil' '(do (def m (dictionary (quote a) nil)) (list (dictionary-get m (quote a) 7) (dictionary-get m (quote b) 8) (dictionary-get m (quote b))))' '(() 8 ())'
check 'functional set and remove' '(do (def m (dictionary (quote a) 1)) (def updated (dictionary-set m (quote a) 9)) (def added (dictionary-set updated (quote b) 2)) (def removed (dictionary-remove added (quote a))) (list (dictionary-get m (quote a)) (dictionary-get updated (quote a)) (dictionary-size added) (dictionary-size removed) (dictionary-get removed (quote b))))' '(1 9 2 1 2)'
check 'entries round trip' '(do (def m (dictionary (quote a) 7 (quote b) 9)) (def n (dictionary-from-pairs (dictionary-items m))) (list (dictionary-get n (quote a)) (dictionary-get n (quote b))))' '(7 9)'
check 'dictionary keys and values' '(do (def d (dictionary (quote a) 7)) (list (dictionary-keys d) (dictionary-values d) (dictionary-items d)))' '((a) (7) ((a . 7)))'
check 'empty dictionary enumeration' '(list (dictionary-keys (dictionary)) (dictionary-values (dictionary)) (dictionary-items (dictionary)))' '(() () ())'
check 'large bulk construction and lookup' '(do (def m (dictionary-from-pairs (map (fn (x) (cons x (+ x 1))) (range 10000)))) (list (dictionary-size m) (dictionary-get m 9999) (dictionary-get m 1234)))' '(10000 10000 1235)'
check 'ordinary macro lookup' '(do (def m (dictionary (quote x) 42)) (defmacro lookup (key) (dictionary-get m key)) (lookup x))' 42
check 'parallel immutable dictionary sharing' '(do (parallel-limit 2) (def m (dictionary (quote x) 42)) (parallel (dictionary-get m (quote x)) (dictionary-get (dictionary-set m (quote x) 7) (quote x))))' '(42 7)'
check 'line indexing LF CRLF blank and UTF-8' '(do (def i (text-line-index "α\r\n\nβ\nlast")) (list (text-line-index? i) (text-line-count i) (text-line-at i 1) (text-line-at i 2) (text-line-at i 3) (text-line-at i 4)))' '(true 4 "α" "" "β" "last")'
check 'empty and final newline semantics' '(list (text-line-count (text-line-index "")) (text-line-count (text-line-index "\n")) (text-line-count (text-line-index "x\n")))' '(0 1 1)'
check 'parallel immutable line index' '(do (parallel-limit 2) (def i (text-line-index "a\nb")) (parallel (text-line-at i 2) (text-line-at i 1)))' '("b" "a")'
check 'generic cons record retrieval' '(do (def i (text-line-index "(alpha . 7)\n(beta . 9)")) (def m (dictionary-from-pairs (quote ((alpha . 1) (beta . 2))))) (cdr (read (text-line-at i (dictionary-get m (quote beta))))))' 9
reject 'duplicate construction keys' '(dictionary (quote a) 1 (quote a) 2)' 'duplicate dictionary key'
reject 'unsupported key type' '(dictionary (list 1) 3)' 'dictionary key must be'
reject 'mutable/function values rejected' '(dictionary (quote f) (fn (x) x))' 'immutable data'
reject 'nested function values rejected' '(dictionary (quote f) (list (fn (x) x)))' 'immutable data'
reject 'invalid pair list' '(dictionary-from-pairs (quote ((x . 1) 2)))' 'entry must be a cons pair'
reject 'improper outer pair list' '(dictionary-from-pairs (quote ((x . 1) . 2)))' 'requires a proper list'
reject 'odd constructor arity' '(dictionary (quote a))' 'alternating keys and values'
reject 'invalid line zero' '(text-line-at (text-line-index "a") 0)' 'line number out of bounds'
reject 'invalid line past end' '(text-line-at (text-line-index "a") 2)' 'line number out of bounds'
printf '%s\n' '(error "must not evaluate")' '(beta . 9)' > "$work/data.lisp"
check 'CLI file reading does not evaluate' "(text-line-at (text-line-index (read-text-file \"$work/data.lisp\")) 2)" '"(beta . 9)"'
reject 'missing file rejected' "(read-text-file \"$work/absent.lisp\")" 'not a regular file'
reject 'isolated file read rejected' "(parallel (read-text-file \"$work/data.lisp\"))" 'file reading unavailable'
dd if=/dev/zero of="$work/large.lisp" bs=1048576 count=1 2>/dev/null; printf 'x' >> "$work/large.lisp"
reject 'oversized file rejected' "(read-text-file \"$work/large.lisp\")" 'exceeds 1 MiB'
printf '%s\n' '(def positions (dictionary-from-pairs (quote ((alpha . 2)))))' '(defmacro indexed (key) (dictionary-get positions key))' > "$work/library.lisp"
printf '%s\n' '(assert-equal 2 (indexed alpha))' > "$work/check.lisp"
"$cli" compile-library "$work/library.lisp" "$work/library.nlir"
"$cli" run-compiled "$work/library.lisp" "$work/library.nlir" "$work/check.lisp"
printf 'PASS compiled library forms construct native dictionaries\n'; checks=$((checks+1))
printf '%s\n' "(defmacro read-at-build () (read-text-file \"$work/data.lisp\"))" '(read-at-build)' > "$work/static.lisp"
if "$cli" expand-macros "$work/static.lisp" >"$work/error" 2>&1 || ! grep -F 'file reading unavailable' "$work/error" >/dev/null; then cat "$work/error"; exit 1; fi
printf 'PASS restricted offline expansion rejects file access\n'; checks=$((checks+1))
workspace="$work/workspace"
for project in '' 'Demo'; do
    root="$workspace"
    if [[ -n "$project" ]]; then root="$workspace/projects/$project"; fi
    mkdir -p "$root/src" "$root/tests" "$root/docs" "$root/modules/sample/src/lib" "$root/modules/sample/tests"
    cat > "$root/project.lisp" <<'MANIFEST'
(project (name "SampleProject") (version "1.0.0") (entry "src/main.lisp") (sources ("src/main.lisp")) (dependencies ()) (exports ()) (profiles ((Debug mixed) (Release interpreted))) (tests ("tests/feature.lisp")))
MANIFEST
    cat > "$root/modules/sample/module.lisp" <<'MANIFEST'
(module (name "SampleModule") (version "1.0.0") (entry "") (sources ("modules/sample/src/lib/sample.lisp")) (dependencies ()) (exports ()) (profiles ((Debug mixed) (Release interpreted))) (tests ("tests/feature.lisp")))
MANIFEST
    printf '%s\n' '(defn sample () 9)' > "$root/modules/sample/src/lib/sample.lisp"
    printf '%s\n' '(print 1)' > "$root/src/main.lisp"
    printf '%s\n' '(error "wrong project test selected")' > "$root/tests/feature.lisp"
    cp "$work/data.lisp" "$root/docs/data.lisp"
    cat > "$root/modules/sample/tests/feature.lisp" <<'LISP'
(def positions (dictionary-from-pairs '((beta . 2))))
(def lines (text-line-index (read-text-file "docs/data.lisp")))
(defmacro get-line (topic) (cdr (read (text-line-at lines (dictionary-get positions topic)))))
(assert-equal 9 (get-line beta))
LISP
    for profile in Debug Release; do
        out=$("$cli" ide-task "$workspace" "$program" "$project" test modules/sample/module.lisp "$profile")
        [[ "$out" == *'PASS TASK'* && "$out" == *'modules/sample/tests/feature.lisp'* ]] || { printf '%s\n' "$out"; exit 1; }
        printf 'PASS module-local test path and file access (%s %s)\n' "${project:-Workspace}" "$profile"; checks=$((checks+1))
    done
    sed -i 's|"tests/feature.lisp"|"modules/sample/tests/feature.lisp"|' "$root/modules/sample/module.lisp"
    out=$("$cli" ide-task "$workspace" "$program" "$project" test modules/sample/module.lisp Debug)
    [[ "$out" == *'PASS TASK'* ]] || { printf '%s\n' "$out"; exit 1; }
    printf 'PASS canonical project-relative module test (%s)\n' "${project:-Workspace}"; checks=$((checks+1))
    printf '%s\n' '(read-text-file "../data.lisp")' > "$root/modules/sample/tests/feature.lisp"
    if "$cli" ide-task "$workspace" "$program" "$project" test modules/sample/module.lisp Debug >"$work/error" 2>&1 || ! grep -F 'invalid project path' "$work/error" >/dev/null; then cat "$work/error"; exit 1; fi
    printf 'PASS project traversal rejected (%s)\n' "${project:-Workspace}"; checks=$((checks+1))
    printf '%s\n' '(read-text-file "ide/studio.lisp")' > "$root/modules/sample/tests/feature.lisp"
    if "$cli" ide-task "$workspace" "$program" "$project" test modules/sample/module.lisp Debug >"$work/error" 2>&1 || ! grep -F 'outside project source scope' "$work/error" >/dev/null; then cat "$work/error"; exit 1; fi
    printf 'PASS reserved IDE path rejected (%s)\n' "${project:-Workspace}"; checks=$((checks+1))
    ln -s "$work/data.lisp" "$root/docs/link.lisp"
    printf '%s\n' '(read-text-file "docs/link.lisp")' > "$root/modules/sample/tests/feature.lisp"
    if "$cli" ide-task "$workspace" "$program" "$project" test modules/sample/module.lisp Debug >"$work/error" 2>&1 || ! grep -F 'symlink not permitted' "$work/error" >/dev/null; then cat "$work/error"; exit 1; fi
    printf 'PASS project symlink rejected (%s)\n' "${project:-Workspace}"; checks=$((checks+1))
done
printf '%s indexed-data and module-tooling checks passed\n' "$checks"
