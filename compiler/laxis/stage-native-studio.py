"""Stage a Studio image for offline proof; this does not authenticate a release."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--offline-proof", action="store_true", help="acknowledge that this output is not release-verified")
parser.add_argument("destination", type=Path, help="new native-startup assets directory")
parser.add_argument("command", nargs=argparse.REMAINDER, help="candidate CLI, optionally prefixed by an emulator")
args = parser.parse_args()
if not args.offline_proof:
    parser.error("release staging is unavailable; this tool is only for explicit offline proof work (--offline-proof)")
command = args.command[1:] if args.command[:1] == ["--"] else args.command
if not command:
    parser.error("provide the native candidate CLI")
destination = args.destination.resolve()
if destination.name != "native-startup" or not destination.parent.is_dir() or destination.exists():
    parser.error("destination must be a new native-startup directory inside the APK asset staging folder")

repository = Path(__file__).resolve().parents[2]
entry = repository / "android/app/src/main/assets/studio.lxs"
# Exact literal load dependencies of the Studio entry. The compiler must
# authenticate that closure independently; an unlisted load fails the build.
dependencies = ("alien-git", "math", "sequence", "editor", "ui", "bytecode")
with tempfile.TemporaryDirectory(prefix="laxis-native-studio-", dir=destination.parent) as work:
    root = Path(work)
    shutil.copyfile(entry, root / "studio.lxs")
    staged = root / "native-startup"
    sources = root / "src/lib"
    sources.mkdir(parents=True)
    for name in dependencies:
        filename = f"{name}.lxs"
        shutil.copyfile(repository / "lib" / filename, sources / filename)
    # Keep one authenticated compilation unit for Studio's Alien Git
    # helpers so the verified peer calls resolve within that unit. The
    # ordinary project library remains independently staged.
    with (sources / "alien-git.lxs").open("ab") as companion:
        companion.write(b"\n")
        companion.write((repository / "ide/alien-git-scoped-merge.lxs").read_bytes())
    built = subprocess.run(command + ["eval", '(compile-file "studio.lxs")'], cwd=root)
    if built.returncode != 0:
        raise SystemExit("Studio native emission failed; no startup assets were staged.")
    output = root / "studio.lxc"
    with output.open("rb") as artifact:
        magic = artifact.read(8)
        if magic not in (b"LAXAOT1\n", b"LAXAOT2\n"):
            raise SystemExit("Studio startup needs an independent native compiler artifact")
    if output.stat().st_size > (4 if magic == b"LAXAOT2\n" else 1) * 1024 * 1024:
        raise SystemExit("Studio startup artifact exceeds the Android loader bound")
    (staged / "src").mkdir(parents=True)
    (staged / ".offline-proof-only").write_text("Not release-verified.\n", encoding="ascii")
    sources.rename(staged / "src/lib")
    output.rename(staged / "studio.lxc")
    staged.rename(destination)

print(f"Offline Studio proof assets staged at {destination}; no release verifier stamp was issued.")
