#!/usr/bin/env python3
"""Exercise original Wiki data transport without changing the loader algorithm."""
from pathlib import Path
import subprocess
import sys
import tempfile

candidate = [str(Path(part).resolve()) if Path(part).is_file() else part
             for part in sys.argv[1:]]
if not candidate:
    raise SystemExit("usage: tests-compact-wiki-startup.py [emulator ...] path/to/lisp")
with tempfile.TemporaryDirectory(prefix="laxis-wiki-startup-") as directory:
    root = Path(directory)

    def evaluate(expression, *, succeeded=True):
        result = subprocess.run(candidate + ["eval", expression], cwd=root,
                                text=True, capture_output=True, timeout=100)
        assert (result.returncode == 0) == succeeded, (expression, result)
        return result.stdout + result.stderr

    repo = Path(__file__).resolve().parents[2]
    # The exact original data call is tested against a native transport probe;
    # neither this fixture nor the compiler interprets the documents.
    definitions = (b"(defn %wiki-load! (entries index) "
                   b"(let-values (((left right) (values entries index))) (list left right)))\n")
    trivia = b";" + b"x" * 70000 + b"\n"
    studio = repo / "android/app/src/main/assets/studio.lxs"
    caller = next(line for line in studio.read_bytes().splitlines()
                  if line.startswith(b'(%wiki-load! "')) + b"\n"
    source = root / "wiki.lxs"
    source.write_bytes(definitions + trivia + caller)
    interpreted = evaluate('(load "wiki.lxs")')
    compiled = evaluate('(load (compile-file "wiki.lxs"))')
    assert compiled == interpreted and "Constructs a pair" in compiled, compiled
    binary = (root / "wiki.lxc").read_bytes()
    assert binary.startswith(b"LAXAOT2\n") and len(binary) < 256 * 1024

    for start in [0, caller.index(b"(lxd (kind wiki-terms)")]:
        offset = caller.index(b"payload", start)
        corrupt = caller[:offset] + b"x" + caller[offset + 1:]
        source.write_bytes(definitions + trivia + corrupt)
        error = evaluate('(load "wiki.lxc")', succeeded=False)
        assert "source differs from trusted unit" in error, error
    source.write_bytes(definitions + trivia.replace(b"xx", b"\n;", 1) + caller)
    error = evaluate('(load "wiki.lxc")', succeeded=False)
    assert "source position differs" in error, error

    (root / "loader.lxs").write_bytes(definitions)
    source.write_bytes(trivia + caller)
    error = evaluate('(do (load (compile-file "loader.lxs")) (load (compile-file "wiki.lxs")))',
                     succeeded=False)
    assert "same-unit native loader" in error, error
    print("PASS: verified native Wiki caller, exact payload/coordinates, same-unit ownership")

    # Full Studio installs the original loader in a checked declaration
    # group. The later compact initializer must accept that exact same-unit
    # group owner, not a loader from another file (checked above).
    original = studio.read_bytes()
    start = original.index(b"(def %wiki-tables nil)")
    end = original.index(b"(def %g-wiki-current nil)", start)
    (root / "grouped.lxs").write_bytes(original[start:end] + trivia + caller)
    assert '"grouped.lxc"' in evaluate('(compile-file "grouped.lxs")')
    summary = evaluate('(do (load "grouped.lxc") (wiki \'cons))')
    assert "Constructs a pair" in summary, summary
    print("PASS: original same-unit grouped native Wiki loader supports the compact startup")
