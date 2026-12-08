#!/usr/bin/env bash
# Accept a command prefix such as qemu-aarch64 followed by the candidate CLI.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
python3 - <<'PY'
from pathlib import Path
forms = ['; UTF-8 before the first compact form: é\n']
forms += [f'  (+ {n} 2)\n' for n in range(149)]
forms += ['  (+ 40 2)\n']
Path('many.lxs').write_text(''.join(forms), encoding='utf-8')
Path('too-many.lxs').write_text('(+ 1 2)\n' * 2049, encoding='utf-8')
padded = [f'(defn bounded-{n} () (+ {n} 2)) ; ' + 'x' * 135 + '\n' for n in range(149)]
Path('many-named.lxs').write_text(''.join(padded) + '(+ 40 2)\n', encoding='utf-8')
noncompact = [f'(quote bounded-{n}) ; ' + 'x' * 135 + '\n' for n in range(149)]
Path('too-padded.lxs').write_text(''.join(noncompact) + '(+ 40 2)\n', encoding='utf-8')
Path("src/lib").mkdir(parents=True)
dep = [f"(defn dependency-{n} () (+ {n} 3)) ; " + "x" * 230 + "\n" for n in range(110)]
Path("src/lib/editor.lxs").write_text("".join(dep), encoding="utf-8")
Path("dense-dependency.lxs").write_text('(load "src/lib/editor.lxs")\n' +
    "(+ 1 2)\n" * 128, encoding="utf-8")
Path('short.lxs').write_text('(+ 40 2)\n', encoding='utf-8')
PY

test "$("$@" eval '(compile-file "many.lxs")')" = '"many.lxc"'
test "$("$@" eval '(load "many.lxc")')" = '42'
test "$("$@" eval '(compile-file "many-named.lxs")')" = '"many-named.lxc"'
test "$("$@" eval '(do (load "many-named.lxc") (bounded-148))')" = '150'
test "$("$@" eval '(compile-file "dense-dependency.lxs")')" = '"dense-dependency.lxc"'
test "$("$@" eval '(do (load "dense-dependency.lxc") (dependency-109))')" = '112'
test "$("$@" eval '(compile-file "short.lxs")')" = '"short.lxc"'
test "$("$@" eval '(load "short.lxc")')" = '42'
python3 - <<'PY'
from pathlib import Path
import struct
assert Path('short.lxc').read_bytes()[:8] == b'LAXAOT1\n'
source = Path('many.lxs').read_bytes()
image = Path('many.lxc').read_bytes()
assert image[:8] == b'LAXAOT2\n' and len(image) <= (1 << 20)
def number(offset):
    return struct.unpack_from('<I', image, offset)[0]
assert number(8) == 1
count_offset = 16 + number(12)
assert number(count_offset) == 150
first = count_offset + 4
assert number(first) == 3
assert struct.unpack_from('<4I', image, first + 8) == (
    source.index(b'(+'), source.index(b')') + 1, 2, 3)
for name, offset, field in [
    ('old-count', 0, b'LAXAOT1\n'),
    ('bad-count', count_offset, struct.pack('<I', 2049)),
    ('bad-column', first + 8 + 12, struct.pack('<I', 4)),
]:
    Path(name + '.lxs').write_bytes(source)
    Path(name + '.lxc').write_bytes(image[:offset] + field + image[offset + len(field):])
PY
reject() {
    local expression=$1 diagnostic=$2
    shift 2
    if "$@" eval "$expression" >failure.log 2>&1 || ! grep -Fq "$diagnostic" failure.log; then
        cat failure.log >&2
        echo "Expected '$diagnostic' for $expression" >&2
        exit 1
    fi
}
reject '(load "old-count.lxc")' 'invalid AOT count' "$@"
reject '(load "bad-count.lxc")' 'invalid AOT count' "$@"
reject '(load "bad-column.lxc")' 'compact AOT source position differs from trusted unit' "$@"
reject '(compile-file "too-many.lxs")' 'AOT unit exceeds the action limit' "$@"
reject '(compile-file "too-padded.lxs")' 'extended AOT fragment budget exceeded' "$@"
test ! -e too-many.lxc && test ! -e too-padded.lxc
