#!/usr/bin/env python3
"""Exercise the unchanged prefix of the console's native bytecode facilities."""
from pathlib import Path
import subprocess
import sys
import tempfile

candidate = [str(Path(part).resolve()) if Path(part).is_file() else part
             for part in sys.argv[1:]]
if not candidate:
    raise SystemExit("usage: tests-native-bytecode-lookup.py [emulator ...] path/to/lisp")
source = (Path(__file__).resolve().parents[2] / "lib/bytecode.lxs").read_bytes()
prefix = source.split(b"(defn bc-parameter-list? ", 1)[0]
with tempfile.TemporaryDirectory(prefix="laxis-native-bytecode-") as directory:
    root = Path(directory)
    companion = root / "bytecode-lookup.lxs"
    companion.write_bytes(prefix)

    def evaluate(expression, *, succeeded=True):
        result = subprocess.run(candidate + ["eval", expression], cwd=root,
                                text=True, capture_output=True, timeout=100)
        assert (result.returncode == 0) == succeeded, (expression, result)
        return result.stdout + result.stderr

    invocation = """(list
      (bc-fail "invalid")
      (bc-type? ':i64) (bc-type? ':bool) (bc-type? ':text)
      (bc-find 'a '((a :i64) (b :bool)) 0)
      (bc-find 'b '((a :i64) (b :bool)) 5)
      (bc-find 'missing '((a :i64) (b :bool)) 0)
      (bc-find 'missing nil 0))"""
    reference = evaluate('(do (load "bytecode-lookup.lxs") ' + invocation + ')')
    result = evaluate('(do (load (compile-file "bytecode-lookup.lxs")) ' + invocation + ')')
    assert result == reference == '((false "invalid") true true false (:i64 0) (:bool 6) () ())\n', result
    assert (root / "bytecode-lookup.lxc").read_bytes().startswith(b"LAXAOT1\n")

    companion.write_bytes(prefix.replace(b"(+ index 1)", b"(+ index 2)"))
    error = evaluate('(load "bytecode-lookup.lxc")', succeeded=False)
    assert "artifact source differs from trusted unit" in error, error
    sequence = Path(__file__).resolve().parents[2] / "lib/sequence.lxs"
    dependency = root / "src/lib/sequence.lxs"
    dependency.parent.mkdir(parents=True)
    dependency.write_bytes(sequence.read_bytes().split(b"(defn sequence-all? ", 1)[0])
    companion.write_bytes(b'(load "src/lib/sequence.lxs")\n' +
                          source.split(b"(defn hybrid-form ", 1)[0])
    checks = """(list
      (bc-op? '*) (bc-op? 'eval)
      (bc-parameter-list? '((x :i64) (flag :bool)) nil)
      (bc-parameter-list? '((x :i64) (x :bool)) nil)
      (bc-parameter-list? '((+ :i64)) nil)
      (bc-parameter-list? '((x :text)) nil))"""
    reference = evaluate('(do (load "bytecode-lookup.lxs") ' + checks + ')')
    result = evaluate('(do (load (compile-file "bytecode-lookup.lxs")) ' + checks + ')')
    assert result == reference == '(true false true false false false)\n', result
    print("PASS: verified native console lookup, validation and companion integrity")
