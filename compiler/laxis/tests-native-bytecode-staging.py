#!/usr/bin/env python3
"""Exercise the unchanged checked native console staging and IR conversion."""
from pathlib import Path
import subprocess
import sys
import tempfile

candidate = [str(Path(part).resolve()) if Path(part).is_file() else part
             for part in sys.argv[1:]]
if not candidate:
    raise SystemExit("usage: tests-native-bytecode-staging.py [emulator ...] path/to/lisp")
repo = Path(__file__).resolve().parents[2]
source = (repo / "lib/bytecode.lxs").read_bytes().split(b"(defn bytecode-vm-link ", 1)[0]
sequence = (repo / "lib/sequence.lxs").read_bytes().split(b"(defn sequence-all? ", 1)[0]
with tempfile.TemporaryDirectory(prefix="laxis-native-staging-") as directory:
    root = Path(directory)
    companion = root / "staging.lxs"
    dependency = root / "src/lib/sequence.lxs"
    dependency.parent.mkdir(parents=True)
    dependency.write_bytes(sequence)
    companion.write_bytes(b'(load "src/lib/sequence.lxs")\n' + source)

    def evaluate(expression, *, succeeded=True):
        result = subprocess.run(candidate + ["eval", expression], cwd=root,
                                text=True, capture_output=True, timeout=100)
        assert (result.returncode == 0) == succeeded, (expression, result)
        return result.stdout + result.stderr

    invocation = """(list
      (hybrid-form 7)
      (bc-ir-code '(constant :bool 1 ()))
      (bc-ir-code '(if :i64 () ((constant :bool 0 ()) (constant :i64 4 ()) (argument :i64 2 ()))))
      (bc-ir-code '(+ :i64 () ((argument :i64 0 ()) (constant :i64 9 ())))))"""
    reference = evaluate('(do (load "staging.lxs") ' + invocation + ')')
    result = evaluate('(do (load (compile-file "staging.lxs")) ' + invocation + ')')
    assert result == reference, (reference, result)
    assert '((push false) (branch ((push 4)) ((argument 2))))' in result, result
    assert '((argument 0) (push 9) (binary +))' in result, result

    # Without a prepared native IR entry the checked path explicitly refuses
    # dynamic staging. It must not silently call the interpreter or old compiler.
    error = evaluate('(do (load "staging.lxc") (bytecode-compile-via-ir 7))')
    assert error.strip() == '(false "Compact VM unsupported: compiled stage has no prepared LAXIS route for native-ir")', error
    shadow = evaluate("""(do (load "staging.lxc")
        (defmacro if (condition yes no) no)
        (hybrid-form 7))""", succeeded=False)
    assert "compiled console staging requires unshadowed if syntax" in shadow, shadow
    print("PASS: original protected staging, IR conversion and fail-closed native scope")
