#!/usr/bin/env python3
"""Prove transport and dispatch of Studio's unchanged late layout edit group."""
from pathlib import Path
import subprocess
import sys
import tempfile

candidate = [str(Path(part).resolve()) if Path(part).is_file() else part
             for part in sys.argv[1:]]
if not candidate:
    raise SystemExit("usage: tests-compact-layout-edit.py [emulator ...] path/to/lisp")
repo = Path(__file__).resolve().parents[2]
studio = (repo / "android/app/src/main/assets/studio.lxs").read_bytes()
group = studio[studio.index(b"(defclass LayoutEdit () ())"):studio.index(b"(defn ld-indent ")]
with tempfile.TemporaryDirectory(prefix="laxis-layout-edit-") as work:
    root = Path(work)

    def evaluate(expression, *, succeeded=True):
        result = subprocess.run(candidate + ["eval", expression], cwd=root,
                                text=True, capture_output=True, timeout=100)
        assert (result.returncode == 0) == succeeded, (expression, result)
        return result.stdout + result.stderr

    source = root / "edit.lxs"
    padding = b";" + b"x" * 70000 + b"\n"
    source.write_bytes(padding + group)
    call = """(list
        (ld-transform-node (new LayoutResize '(root) -22) '(row -48) '(root))
        (ld-transform-child (new LayoutResize '(root) -41) '(when flag (row -48)) '(root))
        (ld-transform-child (new LayoutMove '(root 2) '(root 3) 'after '(row -48))
            '(row -48) '(root 2)))"""
    interpreted = evaluate('(do (load "edit.lxs") ' + call + ')')
    compiled = evaluate('(do (load (compile-file "edit.lxs")) ' + call + ')')
    assert compiled == interpreted == '((row -22) ((when flag (row -41))) ())\n', compiled
    binary = (root / "edit.lxc").read_bytes()
    assert binary.startswith(b"LAXAOT2\n") and len(binary) < 32768

    source.write_bytes(padding + group.replace(b"Invalid layout paths", b"Changed layout paths"))
    evaluate('(load "edit.lxc")', succeeded=False)
    source.write_bytes(padding.replace(b"xx", b"\n;", 1) + group)
    error = evaluate('(load "edit.lxc")', succeeded=False)
    assert "source position differs" in error, error
    print("PASS: verified late classes, inheritance, method dispatch and exact physical source")
