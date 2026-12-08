#!/usr/bin/env python3
"""Compare original Studio menu expansion with its compiled native projection."""
from pathlib import Path
import subprocess
import sys
import tempfile

command = [str(Path(part).resolve()) if Path(part).is_file() else part
           for part in sys.argv[1:]]
if not command:
    raise SystemExit("usage: tests-compact-menu.py [emulator ...] path/to/lisp")
repo = Path(__file__).resolve().parents[2]
studio = (repo / "android/app/src/main/assets/studio.lxs").read_bytes()
menus = studio[studio.index(b'(define-menu file-menu '):]
# The source contains two contiguous original definitions.
end = menus.index(b'\n(', menus.index(b'\n(define-menu compile-menu ') + 2)
menus = menus[:end] + b"\n"
ui = (repo / "lib/ui.lxs").read_bytes()
template = ui[ui.index(b"(defmacro define-menu "):].split(b"\n(", 1)[0] + b"\n"

with tempfile.TemporaryDirectory(prefix="laxis-compact-menu-") as work:
    root = Path(work)
    (root / "src/lib").mkdir(parents=True)
    (root / "src/lib/ui.lxs").write_bytes(template)

    def evaluate(expression, *, succeeded=True):
        result = subprocess.run(command + ["eval", expression], cwd=root,
                                text=True, capture_output=True, timeout=100)
        assert (result.returncode == 0) == succeeded, (expression, result)
        return result.stdout + result.stderr

    dependency = b'(load "src/lib/ui.lxs")\n'
    probe = (b"(defn choose-action (title event choices) "
             b"(let-values (((a b) (values title event))) (list a b choices)))\n")
    padding = b";" + b"x" * 70000 + b"\n"
    source = root / "menu.lxs"
    source.write_bytes(dependency + probe + padding + menus)
    interpreted = evaluate('(do (load "menu.lxs") (list (file-menu) (compile-menu)))')
    compiled = evaluate('(do (load (compile-file "menu.lxs")) (list (file-menu) (compile-menu)))')
    assert compiled == interpreted and "Save All" in compiled and "Build project" in compiled, compiled
    binary = (root / "menu.lxc").read_bytes()
    assert binary.startswith(b"LAXAOT2\n") and len(binary) < 8192

    first_form = menus.split(b"\n(define-menu compile-menu ", 1)[0]
    word = binary.index(first_form) + len(first_form) + 16
    changed = bytearray(binary)
    changed[word] ^= 1
    (root / "menu.lxc").write_bytes(changed)
    error = evaluate('(load "menu.lxc")', succeeded=False)
    assert "seed code does not match" in error, error
    (root / "menu.lxc").write_bytes(binary)

    source.write_bytes(dependency + probe + padding + menus.replace(b'"save-all"', b'"fake-all"'))
    error = evaluate('(load "menu.lxc")', succeeded=False)
    assert "source differs from trusted unit" in error, error
    source.write_bytes(dependency + probe + padding.replace(b"xx", b"\n;", 1) + menus)
    error = evaluate('(load "menu.lxc")', succeeded=False)
    assert "source position differs" in error, error

    source.write_bytes(probe + padding + menus)
    error = evaluate('(do (load "src/lib/ui.lxs") (load (compile-file "menu.lxs")))',
                     succeeded=False)
    assert "original prepared define-menu template" in error, error
    print("PASS: original menus, exact source and physical coordinates, original native template")
