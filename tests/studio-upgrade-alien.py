#!/usr/bin/env python3
"""Exercise the actual upgrade adapter with a private Git fixture."""
from pathlib import Path
import subprocess as sp
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
argv = sys.argv[1:]
if not argv:
    raise SystemExit("usage: studio-upgrade-alien.py [emulator] path/to/laxis")
with tempfile.TemporaryDirectory() as work:
    p = Path(work)
    (p / "alien.lxs").write_bytes((root / "lib/alien-git.lxs").read_bytes() + b"\n" +
                                 (root / "ide/alien-git-scoped-merge.lxs").read_bytes())
    adapter = root / "android/app/src/main/assets/docs/studio-upgrade-alien.lxs"
    repo = p / "private"
    repo.mkdir()
    def git(*args):
        return sp.check_output(["git", "-C", str(repo), *args], text=True).strip()
    def task(name, *args):
        return sp.run(argv + ["call-task", str(adapter), name, *args], cwd=p, capture_output=True, text=True)
    git("init", "--initial-branch=dev", "-q")
    git("config", "user.name", "Fixture")
    git("config", "user.email", "fixture@laxis.invalid")
    git("commit", "-q", "--allow-empty", "-m", "Base")
    base = git("rev-parse", "HEAD")
    git("checkout", "-qb", "older")
    (repo / "older.lxs").write_text("(def older 1)\n")
    git("add", "older.lxs")
    git("commit", "-qm", "Older implementation")
    older = git("rev-parse", "HEAD")
    git("checkout", "-qb", "newer", base)
    (repo / "newer.lxs").write_text("(def newer 2)\n")
    (repo / ".gitdep").write_text('(depends "older")\n')
    git("add", "newer.lxs", ".gitdep")
    git("commit", "-qm", "Newer implementation depends on older")
    newer = git("rev-parse", "HEAD")
    deps = task("upgrade-alien-deps", '(depends "older")')
    assert (deps.returncode, deps.stdout.strip()) == (0, "older"), deps
    assert task("upgrade-alien-deps", "(depends) (error \"must not execute\")").returncode != 0
    graph = f'(("dev" () "{base}" 99) ("older" () "{older}" 200) ("newer" ("older") "{newer}" 100))'
    preview = task("upgrade-alien-preview", '("dev" "newer")', graph)
    assert (preview.returncode, preview.stdout.split()) == (0, ["dev", "older", "newer"]), preview
    assert not git("for-each-ref", "refs/alien"), "preview changed refs"
    cyclic = f'(("dev" () "{base}" 99) ("older" ("newer") "{older}" 200) ("newer" ("older") "{newer}" 100))'
    assert task("upgrade-alien-preview", '("dev" "newer")', cyclic).returncode != 0
    unsorted = f'(("dev" () "{base}" 99) ("older" () "{older}" 200) ("newer" () "{newer}" 100))'
    assert task("upgrade-alien-preview", '("dev" "older" "newer")', unsorted).stdout.split() == ["dev", "newer", "older"]
    command = task("upgrade-alien-compose", base, '("dev" "older" "newer")', graph)
    assert command.returncode == 0, command
    sp.run(["sh", "-c", command.stdout], cwd=repo, check=True, capture_output=True)
    ref = "refs/alien/workspaces/studio-upgrade/current"
    assert git("ls-tree", "--name-only", ref).splitlines() == ["newer.lxs", "older.lxs"]
    assert git("rev-parse", "HEAD") == newer
    assert git("rev-parse", "refs/heads/dev") == base
    assert git("rev-parse", "refs/heads/older") == older
print("Alien upgrade preview, chronological order, dependency closure and private composition passed")
