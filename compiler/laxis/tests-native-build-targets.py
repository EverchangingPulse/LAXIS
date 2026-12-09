"""Run the same build-target catalogue checks via source and verified native code."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
cli = sys.argv[1:]
if not cli:
    raise SystemExit("Pass the candidate CLI, optionally prefixed by an emulator.")
with tempfile.TemporaryDirectory(prefix="laxis-build-targets-") as work:
    cwd = Path(work)
    (cwd / "lib").mkdir()
    shutil.copyfile(root / "lib/build-targets.lxs", cwd / "lib/build-targets.lxs")
    checks = (root / "tests/build-targets.lxs").read_text(encoding="utf-8")
    source_load = '(load "lib/build-targets.lxs")'
    if not checks.startswith(source_load + "\n"):
        raise SystemExit("The fixture must load the checked catalogue first.")
    def call(*args: str) -> str:
        return subprocess.check_output(cli + list(args), cwd=cwd, text=True, timeout=180)
    (cwd / "check.lxs").write_text(checks, encoding="utf-8")
    interpreted = call("run", "check.lxs")
    call("eval", '(compile-file "lib/build-targets.lxs")')
    if not (cwd / "lib/build-targets.lxc").read_bytes().startswith((b"LAXAOT1\n", b"LAXAOT2\n")):
        raise SystemExit("The build-target catalogue did not produce executable native code.")
    native_load = '(load "lib/build-targets.lxc")'
    (cwd / "check.lxs").write_text(native_load + checks[len(source_load):], encoding="utf-8")
    native = call("run", "check.lxs")
    if native != interpreted or "47 build-target assertions passed" not in native:
        raise SystemExit(f"Build-target parity failed: {interpreted!r} != {native!r}")
    print("PASS: 47 build-target checks match in the interpreter and verified native code.")
