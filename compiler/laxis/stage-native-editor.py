"""Compile the Studio text editor service into the native APK asset stage."""
import argparse
from pathlib import Path
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("destination", type=Path, help="existing APK compiled asset directory")
parser.add_argument("command", nargs=argparse.REMAINDER, help="candidate CLI, optionally prefixed by an emulator")
args = parser.parse_args()
command = args.command[1:] if args.command[:1] == ["--"] else args.command
destination = args.destination.resolve()
output = destination / "editor-delimiters.lxc"
if not command or not destination.is_dir() or output.exists():
    parser.error("provide the native candidate CLI and a staging directory without editor-delimiters.lxc")
repo = Path(__file__).resolve().parents[2]
source = repo / "android/app/src/main/assets/docs/editor-delimiters.lxs"
with tempfile.TemporaryDirectory(prefix="laxis-native-editor-", dir=destination) as directory:
    work = Path(directory)
    (work / source.name).write_bytes(source.read_bytes())
    subprocess.run(command + ["eval", '(compile-file "editor-delimiters.lxs")'], cwd=work, check=True)
    artifact = work / output.name
    with artifact.open("rb") as stream:
        magic = stream.read(8)
    if magic not in (b"LAXAOT1\n", b"LAXAOT2\n") or artifact.stat().st_size > 4 * 1024 * 1024:
        raise SystemExit("Studio editor service requires a bounded native artifact")
    artifact.rename(output)
print(f"Native editor service staged at {output}")
