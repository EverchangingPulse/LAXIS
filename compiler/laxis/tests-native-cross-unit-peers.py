"""Checked direct literal-load peers. Pass the CLI, optionally with an emulator."""
from pathlib import Path
import subprocess
import sys
import tempfile

cli = sys.argv[1:]
if not cli:
    raise SystemExit("Pass the candidate CLI, optionally prefixed by an emulator.")

with tempfile.TemporaryDirectory(prefix="laxis-direct-peer-") as work:
    cwd = Path(work)

    def put(path: str, text: str) -> None:
        (cwd / path).write_text(text, encoding="utf-8")

    def evaluate(form: str, rejects: str | None = None) -> str:
        run = subprocess.run(cli + ["eval", form], cwd=cwd, capture_output=True,
                             text=True, timeout=180, check=False)
        if rejects is None:
            if run.returncode:
                raise AssertionError(f"{form!r} failed: {run.stderr}")
            return run.stdout.strip()
        if not run.returncode or rejects not in run.stdout + run.stderr:
            raise AssertionError(f"{form!r} did not fail as expected: {run.stdout}{run.stderr}")
        return run.stderr

    dependency = "(defn twice (x) (+ x x))\n"
    caller = "(defn greeting (x) (twice x))\n"
    load = '(load "dependency.lxs")\n'
    put("dependency.lxs", dependency)
    put("project.lxs", load + caller)
    assert evaluate('(compile-file "project.lxs")') == '"project.lxc"'
    assert (cwd / "project.lxc").read_bytes().startswith(b"LAXAOT2\n")
    assert evaluate('(do (load "project.lxs") (greeting 21))') == "42"
    assert evaluate('(do (load "project.lxc") (list (car (function-info greeting)) (greeting 21)))') == "(native 42)"

    evaluate('(do (defn twice (x) 99) (load "project.lxc"))',
             "existing binding would hide direct AOT import: twice")
    put("dependency.lxs", "(defn twice (x) (* x 3))\n")
    evaluate('(load "project.lxc")', "source differs from trusted unit")
    assert evaluate('(compile-file "project.lxs")') == '"project.lxc"'
    assert evaluate('(do (load "project.lxc") (greeting 21))') == "63"
    put("dependency.lxs", dependency)

    put("forward.lxs", caller + load)
    evaluate('(compile-file "forward.lxs")', "Unsupported managed operator: twice")
    put("other.lxs", dependency)
    put("ambiguous.lxs", load + '(load "other.lxs")\n' + caller)
    evaluate('(compile-file "ambiguous.lxs")', "Unsupported managed operator: twice")
    put("effect.lxs", load + '(set twice (fn (x) 1))\n' + caller)
    evaluate('(compile-file "effect.lxs")', "error:")
    put("nested.lxs", load + "(defn greeting (x) (let ((n (+ x 1))) (twice n)))\n")
    evaluate('(compile-file "nested.lxs")', "Unsupported managed operator: twice")

print("PASS: verified direct peers, source changes, stale refusal, forward and duplicate rejection")
