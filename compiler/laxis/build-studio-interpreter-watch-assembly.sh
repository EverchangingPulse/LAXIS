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
cp -- "$root/android-runtime/studio-debug-watch-owner.lxs" watch-owner.lxs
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

; Only adapt paired view returns/boxed argv to the native calling ABI.
(defn watch-owner-assembly ()
    (text+
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "watch-owner.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (watch_kind 2 "laxis_arena_kind")
              (watch_class_of 2 "laxis_reader_native_class_of")
              (watch_slot_count 1 "laxis_binding_symbol_slot_count")
              (watch_symbol_scope 2 "laxis_native_symbol_scope_data")
              (watch_boolean 2 "laxis_native_startup_bool")
              (watch_symbol_address 2 "laxis_arena_symbol_view")
              (watch_symbol_length 2 "laxis_native_watch_symbol_length")
              (watch_text_address 2 "laxis_arena_text_view")
              (watch_text_length 2 "laxis_native_watch_text_length")
              (watch_compare 3 "memcmp")
              (watch_name 2 "laxis_reader_native_debug_watch_name")
              (watch_inspect 5 "laxis_native_watch_inspect")
              (watch_reply 3 "laxis_reader_native_debug_watch_reply")))
        ".text\n.p2align 2\nlaxis_native_watch_symbol_length:\n"
        "    stp x29,x30,[sp,#-16]!\n    bl laxis_arena_symbol_view\n"
        "    mov x0,x1\n    ldp x29,x30,[sp],#16\n    ret\n"
        "laxis_native_watch_text_length:\n"
        "    stp x29,x30,[sp,#-16]!\n    bl laxis_arena_text_view\n"
        "    mov x0,x1\n    ldp x29,x30,[sp],#16\n    ret\n"
        "laxis_native_watch_inspect:\n"
        "    stp x29,x30,[sp,#-48]!\n    add x9,sp,#16\n"
        "    stp x1,x2,[x9]\n    stp x3,x4,[x9,#16]\n"
        "    mov x1,x9\n    mov x2,#4\n    bl laxis_aot_interpreter_inspect_frame\n"
        "    ldp x29,x30,[sp],#48\n    ret\n"
        ".global laxis_studio_watch_publish\n.hidden laxis_studio_watch_publish\n"
        ".set laxis_studio_watch_publish,laxis_reader_watch_publish\n"
        ".global laxis_native_studio_debug_watch\n.hidden laxis_native_studio_debug_watch\n"
        ".set laxis_native_studio_debug_watch,laxis_reader_native_studio_debug_watch\n"))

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
                ".set laxis_aot_interpreter_inspect_frame,.Llinked_boxed_2\n"
                (watch-owner-assembly))))))
LXS
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "" > generated.S
test -s generated.S
pending=$(mktemp -- "$(dirname -- "$out")/.laxis-interpreter-watch.XXXXXXXX")
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$pending"
mv -fT -- "$pending" "$out"
pending=
