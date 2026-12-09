#!/usr/bin/env python3
"""Run the exact installed LAXIS script in interpreter and native modes."""
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
src = root / "android/app/src/main/assets/docs/studio-upgrade.lxs"
command = sys.argv[1:]
if not command:
    raise SystemExit("usage: studio-upgrade-policy.py [emulator] path/to/laxis")
cases = [
    ("start", "a", "a", "no", True, "fetch"),
    ("fetch", "a", "a", "yes", True, "compile"),
    ("fetch", "a", "a", "no", False, "This checkout has the same Studio source and layout as the installed APK."),
    ("fetch", "a", "b", "yes", False, "This revision changes protected files. It needs a full Android build; the installed APK was not changed."),
    ("compile", "a", "a", "yes", True, "boot"),
    ("boot", "a", "a", "yes", True, "package"),
    ("package", "a", "a", "yes", True, "ready"),
    ("bogus", "a", "a", "yes", False, "Unknown Studio upgrade stage."),
]
with tempfile.TemporaryDirectory() as work:
    shutil.copyfile(src, Path(work) / "upgrade.lxs")
    subprocess.run(command + ["eval", '(compile-file "upgrade.lxs")'], cwd=work, check=True)
    assert (Path(work) / "upgrade.lxc").read_bytes()[:8] in (b"LAXAOT1\n", b"LAXAOT2\n")
    calls = []
    for *arguments, ok, expected in cases:
        read = subprocess.run(command + ["call-task", "upgrade.lxs", "studio-upgrade-plan", *arguments],
                              cwd=work, capture_output=True, text=True)
        assert (read.returncode, read.stdout.strip()) == (0 if ok else 1, expected), (arguments, read)
        calls.append("(studio-upgrade-plan " + " ".join(map(json.dumps, arguments)) + ")")
    compiled = subprocess.check_output(command + ["eval", '(do (load "upgrade.lxc") (list ' + " ".join(calls) + "))"],
                                       cwd=work, text=True).strip()
    exact = "(" + " ".join("(" + ("true" if ok else "false") + " " + json.dumps(out) + ")" for *_, ok, out in cases) + ")"
    assert compiled == exact, compiled
print("8 Studio upgrade cases match in the interpreter and native compiler")
