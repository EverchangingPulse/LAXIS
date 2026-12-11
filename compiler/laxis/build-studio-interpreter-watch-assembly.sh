#!/usr/bin/env bash
# Compile the original LAXIS frame inspector. No target links the bootstrap.
set -euo pipefail
if (( $# != 2 )); then echo "Usage: $0 LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
out=$(realpath -m -- "$2")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
work=$(mktemp -d)
pending=
trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -f -- "$pending"; fi' EXIT
cd "$work"
cp -- "$root/../../interpreter/laxis-interpreter.lxs" interpreter.lxs
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
        standalone-reader-backend closed-source-units closed-callbacks closed-startup closed-boxed-startup; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    cat <<'LXS'
(defn watch-declaration (forms name)
    (let ((matches (filter (fn (form)
                (if (arm64-source-head? form 'defn) (eq? (at form 1) name) false)) forms)))
        (arm64-require (= (length matches) 1) (text+ "Expected one inspector declaration: " name))
        (car matches)))

(defn emit (ignored)
    (let ((forms (read (text+ "(" (read-text-file "interpreter.lxs") "\n)"))))
        (let ((object-test (watch-declaration forms '%li-object-of?))
              (cell-lookup (watch-declaration forms '%li-find-cell))
              (inspect (watch-declaration forms 'laxis-interpreter-inspect-frame))
              (targets '((%li-object-of? 2 0 nil) (%li-find-cell 2 1 nil))))
            (arm64-require (if (= (length (at object-test 2)) 2)
                (if (= (length (at cell-lookup 2)) 2) (= (length (at inspect 2)) 4) false) false)
                "Interpreter Watch entry arity changed")
            (list true (text+
                (arm64-boxed-linked-entry-with-state object-test 0 nil nil)
                (arm64-boxed-linked-entry-with-state cell-lookup 1 nil nil)
                (arm64-boxed-linked-entry-with-state inspect 2 targets nil)
                ".global laxis_aot_interpreter_inspect_frame\n.hidden laxis_aot_interpreter_inspect_frame\n"
                ".type laxis_aot_interpreter_inspect_frame,%function\n"
                ".set laxis_aot_interpreter_inspect_frame,.Llinked_boxed_2\n")))))
LXS
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "" > generated.S
test -s generated.S
pending=$(mktemp -- "$(dirname -- "$out")/.laxis-interpreter-watch.XXXXXXXX")
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$pending"
mv -fT -- "$pending" "$out"
pending=
