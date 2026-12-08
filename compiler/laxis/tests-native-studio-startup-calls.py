"""Verify compact Studio startup order and exact same-unit native targets."""
from pathlib import Path
import subprocess
import sys
import tempfile

command = sys.argv[1:]
if not command:
    raise SystemExit("Pass the candidate CLI command, optionally prefixed by an emulator.")
with tempfile.TemporaryDirectory(prefix="laxis-studio-startup-calls-") as directory:
    root = Path(directory)
    source = root / "startup.lxs"
    declarations = b"""(def startup-value 0)
(defn ps-migrate () (set startup-value 1))
(defn chat-load-access () (set startup-value (+ (* startup-value 10) 2)))
(defn layout-start () (set startup-value (+ (* startup-value 10) 3)))
"""
    prefix = b";" + b"x" * 70000 + b"\n"
    calls = b"(ps-migrate)\n(chat-load-access)\n(layout-start)\n"

    def evaluate(expression, *, succeeded=True):
        result = subprocess.run(command + ["eval", expression], cwd=root,
                                capture_output=True, text=True, timeout=100)
        assert (result.returncode == 0) == succeeded, (expression, result)
        return (result.stdout + result.stderr).strip()

    source.write_bytes(declarations + prefix + calls)
    evaluate('(compile-file "startup.lxs")')
    expected = evaluate('(do (load "startup.lxs") startup-value)')
    assert expected == "123"
    assert evaluate('(do (load "startup.lxc") startup-value)') == expected
    source.write_bytes(declarations + prefix.replace(b"xx", b"\n;", 1) + calls)
    assert "source position differs" in evaluate('(load "startup.lxc")', succeeded=False)

    dependencies = root / "src/lib"
    dependencies.mkdir(parents=True)
    (dependencies / "editor.lxs").write_bytes(declarations)
    source.write_bytes(b'(load "src/lib/editor.lxs")\n' + prefix + calls)
    evaluate('(compile-file "startup.lxs")')
    assert "earlier same-unit native binding" in evaluate('(load "startup.lxc")', succeeded=False)

print("Native Studio startup calls: exact order, positions and same-unit binding passed")
