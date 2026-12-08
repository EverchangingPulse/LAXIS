"""Check Studio's unchanged initial data bindings on the native candidate."""
from pathlib import Path
import subprocess
import sys
import tempfile

cli = sys.argv[1:]
if not cli:
    raise SystemExit("usage: tests-root-definitions.py [emulator] candidate-cli")
asset = Path(__file__).resolve().parents[2] / "android/app/src/main/assets/studio.lxs"
source = asset.read_text(encoding="utf-8").split("(defn member?", 1)[0]
assert '(def tabs (list active))' in source
with tempfile.TemporaryDirectory() as work:
    root = Path(work)
    (root / "studio-root.lxs").write_text(source, encoding="utf-8")

    def run(expr):
        return subprocess.run(cli + ["eval", expr], cwd=root, text=True, capture_output=True)

    built = run('(compile-file "studio-root.lxs")')
    assert built.returncode == 0, built.stderr
    loaded = run('(do (load "studio-root.lxc") (list dark tabs project output build-entry))')
    assert loaded.returncode == 0, loaded.stderr
    interpreted = run('(do (load "studio-root.lxs") (list dark tabs project output build-entry))')
    assert interpreted.returncode == 0 and loaded.stdout == interpreted.stdout, loaded
    assert '("src/main.lxs")' in loaded.stdout
    print("Studio root data: compiled and interpreted outputs match")
