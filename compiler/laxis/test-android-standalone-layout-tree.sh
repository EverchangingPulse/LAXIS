#!/usr/bin/env bash
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 SDK_LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; fi
llvm=$(realpath "$1") qemu=$(realpath "$2") bootstrap=$(realpath "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
repo=$(cd -- "$root/../.." && pwd)
proof="$root/standalone-proof"
runtime="$root/standalone-runtime"
managed="$root/integrated/managed"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    cat <<'LXS'
(defn emit-lex (source) (list true (arm64-standalone-i64-decision-assembly (read source))))
(defn emit-read (source) (list true (arm64-standalone-workspace-assembly (read source))))
(defn emit-tree (source) (list true (arm64-standalone-reader-assembly (read source))))
(defn emit-values (source) (list true (arm64-standalone-layout-model-assembly (read source))))
(defn emit-navigation (source) (list true (arm64-standalone-navigation-assembly (read source))))
LXS
} > compiler.lxs
emit() { "$qemu" "$bootstrap" call-task "$work/compiler.lxs" "$1" "$2"; }
emit emit-lex "$(cat "$runtime/layout-lex-step.lxs")" > lex.S
emit emit-read "$(cat "$proof/startup-layout.lxs")" > read.S
emit emit-read "$(cat "$proof/startup-layout-draft.lxs")" > draft.S
awk '/^[(]def layout-(events|parts|roles|panels|navs) /' \
    "$repo/android/app/src/main/assets/studio.lxs" > catalog-input.lxs
test "$(wc -l < catalog-input.lxs)" = 5
"$qemu" "$bootstrap" call-task "$runtime/layout-schema-catalog.lxs" emit_layout_catalog "$work/catalog-input.lxs" > catalog.lxs
emit emit-tree "($(cat "$runtime/layout-tree.lxs" "$runtime/layout-text.lxs" "$runtime/layout-select.lxs" "$runtime/studio-json-text.lxs" "$runtime/studio-json-model.lxs" "$runtime/studio-layout-widgets.lxs" "$runtime/layout-viewport.lxs" "$proof/layout-policy.lxs" "$runtime/layout-token-pack.lxs" "$runtime/layout-manifest.lxs" "$runtime/layout-numeric.lxs" "$runtime/layout-schema.lxs" "$work/catalog.lxs")
)" > tree.S
emit emit-values "($(cat "$runtime/layout-tree.lxs" "$runtime/layout-text.lxs" "$runtime/layout-select.lxs" "$runtime/studio-json-text.lxs" "$runtime/studio-json-model.lxs" "$runtime/studio-layout-widgets.lxs" "$runtime/layout-viewport.lxs" "$proof/layout-policy.lxs" "$runtime/layout-token-pack.lxs" "$runtime/layout-manifest.lxs" "$runtime/layout-numeric.lxs" "$runtime/layout-schema.lxs" "$runtime/layout-value-stream.lxs" "$work/catalog.lxs")
)" > typed-tree.S
emit emit-navigation "($(cat "$runtime/studio-navigation.lxs")
)" > nav.S
reject() {
    if emit emit-tree "$1" > bad.S 2> bad.log; then echo 'Unsafe standalone source accepted' >&2; exit 1; fi
    test ! -s bad.S
    grep -qF "$2" bad.log
}
reject '((defn a ((x :i64)) :i64 (eval x)))' 'Unknown standalone reader call'
reject '((defn a ((x :i64)) :i64 (arena_cons x 0)))' 'Standalone reader call arity mismatch'
reject '((defn a ((arena_cons :i64)) :i64 (arena_cons 0 0 0)))' 'Standalone reader call name is shadowed'
reject '((defn a ((x :i64) (x :i64)) :i64 x))' 'Duplicate reader parameter'
reject '((defn a ((x :i64)) :i64 y))' 'Unbound standalone reader operand'
reject '((defn a ((x :i64)) :i64 (lexeme_eq x x x)))' 'Expected bounded standalone lexeme literal'
reject '((defn lexeme_eq ((x :i64)) :i64 x))' 'Duplicate standalone reader function'
mkdir -p workspace/ide cold custom/ide
awk '/^[(]def layout-default-source / {print}' "$repo/android/app/src/main/assets/studio.lxs" > embedded-definition
cat > embedded-extract.lxs <<'LXS'
(defn embedded (path)
    (let ((form (read (read-text-file path))))
        (if (eq? (at form 1) 'layout-default-source)
            (list true (at form 2)) (error "Missing Studio embedded default layout"))))
LXS
"$qemu" "$bootstrap" call-task "$work/embedded-extract.lxs" embedded "$work/embedded-definition" > embedded-layout
layout="$work/workspace/ide/layout-active.lxd"
cp "$repo/android/app/src/main/assets/layout.lxd" "$layout"
awk '
    /^[(]defn member[?] / {print}
    /^[(]def layout-keys / {layout=1}
    /^[(]def layout-current / {layout=0}
    /^[(]defn lxd-read / {envelope=1}
    /^[(]defn ps-field / {envelope=0}
    layout || envelope {print}
' "$repo/android/app/src/main/assets/studio.lxs" > stock-layout.lxs
"$qemu" "$bootstrap" call-task "$runtime/layout-schema-oracle.lxs" stock_layout_schema "$work/stock-layout.lxs" "$layout"
"$qemu" "$bootstrap" call-task "$runtime/layout-tree-oracle.lxs" layout-repr "$layout" > expected
cc="$llvm/aarch64-linux-android26-clang"
objects=(lex.S read.S draft.S tree.S nav.S "$runtime/layout-prepare.S" "$runtime/studio-wire-buffer.S" "$runtime/layout-lex-driver.S" "$runtime/layout-token-cursor.S" \
    "$runtime/value-arena.S" "$runtime/layout-token-buffer.S" "$runtime/layout-lexeme.S" "$runtime/workspace-read.S")
"$cc" -shared -nostdlib -Wl,--no-undefined,-z,max-page-size=16384 "${objects[@]}" -lc -o tree.so
"$llvm/llvm-readelf" -h -lW -d --dyn-syms -W tree.so > elf.txt
grep -q AArch64 elf.txt
grep -qw laxis_reader_layout_tree elf.txt
grep -qw laxis_reader_layout_select elf.txt
mapfile -t libs < <(sed -n 's/.*(NEEDED).*\[\([^]]*\)\].*/\1/p' elf.txt)
test "${#libs[@]}" = 1 && test "${libs[0]}" = libc.so
awk '$1=="LOAD" {found=1; if ($NF!="0x4000") bad=1} END {exit (!found || bad)}' elf.txt
python3 "$proof/emit-studio-model-fixture.py" "$proof/studio-startup-model.json" > studio-startup-model.inc
typed_objects=("${objects[@]}")
for i in "${!typed_objects[@]}"; do if [[ "${typed_objects[i]}" == tree.S ]]; then typed_objects[i]=typed-tree.S; fi; done
"$cc" -I"$work" -Wall -Wextra -Werror -static "${typed_objects[@]}" "$runtime/layout-tree-offline.c" \
    "$proof/bionic-test-tls.S" -o layout-tree-test
(ulimit -s 256; timeout 15 "$qemu" ./layout-tree-test) > actual
cmp expected actual
printf 'PASS: compiled LAXIS layout tree matches %s bytes of the old reader output (compiled token packing)\n' "$(wc -c < actual)"
echo 'PASS: compiled layout envelope and section cardinality checks'
echo 'PASS: compiled integer size boundaries and style validation'
echo 'PASS: native node schema and unconditional editor checks'
echo 'PASS: compiled string escapes, UTF-8 scalar decoding and bounded long-string traversal'
echo 'PASS: native active/draft/embedded layout selection with no writes'
echo 'PASS: compiled first-frame root and resize routing use the selected layout without reloading'
echo 'PASS: compiled Studio JSON text matches the old transport for every byte'
echo 'PASS: compiled typed Studio response handles full signed integers, booleans, proper lists and wire limits'
echo 'PASS: compiled typed transport matches a captured Studio startup response byte for byte'
echo 'PASS: compiled toolbar produces real shipped and custom widget models and exact event names'
echo 'PASS: compiled navigation renders the shipped strip and moves selection across real event names'
echo 'PASS: compiled typed layout projection preserves symbol/text distinctions, radix, Unicode and lists'
