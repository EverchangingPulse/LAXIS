#!/usr/bin/env python3
"""Check all original UI module declarations load and run as native code."""
from pathlib import Path
import subprocess
import sys
import tempfile

candidate = [str(Path(part).resolve()) if Path(part).is_file() else part
             for part in sys.argv[1:]]
if not candidate:
    raise SystemExit("usage: tests-native-ui.py [emulator ...] path/to/lisp")
source = (Path(__file__).resolve().parents[2] / "lib/ui.lxs").read_bytes()
with tempfile.TemporaryDirectory(prefix="laxis-native-ui-") as directory:
    root = Path(directory)
    companion = root / "ui.lxs"
    companion.write_bytes(source)

    def evaluate(expression, *, succeeded=True):
        result = subprocess.run(candidate + ["eval", expression], cwd=root,
                                text=True, capture_output=True, timeout=100)
        assert (result.returncode == 0) == succeeded, (expression, result)
        return result.stdout + result.stderr

    invocation = """(list
      (col 1 (list (label -24 "muted" "Hello")))
      (row 2 (list (field -28 "Type here" "typing")))
      (scroll 1 (list (hscroll 2 (list (button -24 "panel" "Go" "open" "home")))))
      (ui-choice "Choose" "take" '(yes no))
      (ui-prompt "Prompt" "Hint" "event" "initial")
      (ui-selection-button -20 "Accent" "act" "arg" true)
      (ui-selection-button -20 "Accent" "act" "arg" false))"""
    reference = evaluate('(do (load "ui.lxs") ' + invocation + ')')
    result = evaluate('(do (load (compile-file "ui.lxs")) ' + invocation + ')')
    assert result == reference and all(token in result for token in
        ('"choose" "Choose" "take"', '"prompt" "Prompt" "Hint"', '"button" -20 "selected"',
         '"button" -20 "panel"')), result

    artifact = (root / "ui.lxc").read_bytes()
    assert artifact.startswith(b"LAXAOT1\n") and len(artifact) < 32768
    companion.write_bytes(source.replace(b'(list "prompt"', b'(list "tamper"'))
    evaluate('(load "ui.lxc")', succeeded=False)
    print("PASS: original UI module, container expansions, classes, methods and selection parity")
