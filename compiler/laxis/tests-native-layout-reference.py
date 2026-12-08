"""Verify the exact Studio layout source alias without evaluating saved source."""
from pathlib import Path
import subprocess
import sys
import tempfile

command = sys.argv[1:]
if not command:
    raise SystemExit("Pass the candidate CLI command, optionally prefixed by an emulator.")
studio = Path(__file__).resolve().parents[2] / "android/app/src/main/assets/studio.lxs"
lines = studio.read_bytes().splitlines()
definition = next(line for line in lines if line.startswith(b"(def layout-default-source "))
alias = b"(def layout-embedded-source layout-default-source)"
assert alias in lines
with tempfile.TemporaryDirectory(prefix="laxis-layout-reference-") as directory:
    root = Path(directory)
    source = root / "layout-case.lxs"
    image = root / "layout-case.lxc"
    prefix = b";" + b"x" * 70000 + b"\n"
    source.write_bytes(prefix + definition + b"\n" + alias + b"\n")

    def evaluate(expression, *, succeeded=True):
        result = subprocess.run(command + ["eval", expression], cwd=root,
                                capture_output=True, text=True, timeout=100)
        assert (result.returncode == 0) == succeeded, (expression, result)
        return (result.stdout + result.stderr).strip()

    evaluate('(compile-file "layout-case.lxs")')
    check = '(list (eq? layout-embedded-source layout-default-source) (text-length layout-embedded-source))'
    expected = evaluate(f'(do (load "layout-case.lxs") {check})')
    assert expected.startswith("(true ") and evaluate(f'(do (load "layout-case.lxc") {check})') == expected
    good = image.read_bytes()
    target = b"layout-default-source"
    offset = good.rindex(target)
    image.write_bytes(good[:offset] + b"layout-default-sourcx" + good[offset + len(target):])
    assert "AOT binding reference does not match the source" in evaluate('(load "layout-case.lxc")', succeeded=False)

    source.write_bytes(prefix + alias + b"\n" + definition + b"\n")
    assert "requires a preceding layout text in the same unit" in evaluate('(compile-file "layout-case.lxs")', succeeded=False)

print("Native Studio layout alias: exact binding semantics and tamper gates passed")
