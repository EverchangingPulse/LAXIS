#!/usr/bin/env python3
"""Exercise the gated LAXAOT2 source-slice route with the ARM64 candidate."""
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    if len(sys.argv) < 2:
        raise SystemExit("usage: tests-compact-spans.py [emulator ...] path/to/lisp")
    candidate = [str(Path(part).resolve()) if Path(part).is_file() else part
                 for part in sys.argv[1:]]
    with tempfile.TemporaryDirectory(prefix="laxis-compact-spans-") as directory:
        root = Path(directory)

        def evaluate(expression, *, succeeded=True):
            result = subprocess.run(candidate + ["eval", expression], cwd=root,
                                    text=True, capture_output=True, timeout=100)
            assert (result.returncode == 0) == succeeded, (expression, result)
            return result.stdout + result.stderr

        prefix = ("; é" + "x" * 70000 + "\r\n").encode()
        source = root / "late.lxs"
        source.write_bytes(prefix + b"(+ 40 2)\n")
        evaluate('(compile-file "late.lxs")')
        assert evaluate('(load "late.lxc")').strip() == "42"

        source.write_bytes(prefix + b"(+ 40 2)   (error \"expected failure\")\n")
        evaluate('(compile-file "late.lxs")')
        binary = (root / "late.lxc").read_bytes()
        assert binary.startswith(b"LAXAOT2\n") and len(binary) < 4096, len(binary)
        error = evaluate('(load "late.lxc")', succeeded=False)
        assert "expected failure" in error and "late.lxs:2:12" in error, error

        # Exact source survives; moving line breaks in the preceding trivia
        # makes the byte offsets equal but changes the authenticated line.
        source.write_bytes(prefix.replace(b"xx", b"\n;", 1) +
                           b"(+ 40 2)   (error \"expected failure\")\n")
        error = evaluate('(load "late.lxc")', succeeded=False)
        assert "source position differs" in error, error

        source.write_bytes(prefix + b"(+ 40 3)   (error \"expected failure\")\n")
        error = evaluate('(load "late.lxc")', succeeded=False)
        assert "artifact source differs" in error, error

        studio = Path(__file__).resolve().parents[2] / "android/app/src/main/assets/studio.lxs"
        member = next(line for line in studio.read_bytes().splitlines()
                      if line.startswith(b"(defn member? (x xs) "))
        declarations = member + b"\n(def late-value 7)\n(def %wiki-tables nil)\n(+ 40 2)\n"
        source.write_bytes(prefix + declarations)
        evaluate('(compile-file "late.lxs")')
        binary = (root / "late.lxc").read_bytes()
        assert binary.startswith(b"LAXAOT2\n") and len(binary) < 4096, len(binary)
        assert evaluate('(do (load "late.lxc") (list (member? 2 (list 1 2 3)) late-value %wiki-tables))').strip() == "(true 7 ())"
        source.write_bytes(prefix + declarations.replace(b"late-value 7", b"late-value 8"))
        error = evaluate('(load "late.lxc")', succeeded=False)
        assert "pure declaration source differs" in error, error
        source.write_bytes(prefix + declarations.replace(b"(eq? x (car xs))", b"(eq? x (cdr xs))"))
        error = evaluate('(load "late.lxc")', succeeded=False)
        assert "artifact source differs" in error, error
        source.write_bytes(prefix.replace(b"xx", b"\n;", 1) + declarations)
        error = evaluate('(load "late.lxc")', succeeded=False)
        assert "source position differs" in error, error

        source.write_bytes(b"(def late-value 0)\n" + prefix +
                           b"(if true (set late-value 42) (set late-value 9))\n")
        evaluate('(compile-file "late.lxs")')
        assert evaluate('(do (load "late.lxc") late-value)').strip() == "42"

        source.write_bytes(b"(def late-value 7)\n" + prefix +
                           b"(def computed (+ late-value 35))\n")
        evaluate('(compile-file "late.lxs")')
        assert evaluate('(do (load "late.lxc") computed)').strip() == "42"
        source.write_bytes(b"(def late-value 7)\n" + prefix +
                           b"(def computed (+ late-value 36))\n")
        error = evaluate('(load "late.lxc")', succeeded=False)
        assert "definition value differs" in error, error

        source.write_bytes(prefix + b"(compile-time (+ 40 2))\n")
        error = evaluate('(compile-file "late.lxs")', succeeded=False)
        assert "requires an audited compact expression" in error, error

        (root / "ordinary.lxs").write_text("(+ 40 2)\n", encoding="utf-8")
        evaluate('(compile-file "ordinary.lxs")')
        assert (root / "ordinary.lxc").read_bytes().startswith(b"LAXAOT1\n")
        assert evaluate('(load "ordinary.lxc")').strip() == "42"
        print("PASS: compact physical spans, exact source authentication and legacy v1")


if __name__ == "__main__":
    main()
