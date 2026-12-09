"""Compile the Studio text editor service into the native APK asset stage."""
import argparse
from pathlib import Path
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
routes=parser.add_mutually_exclusive_group()
routes.add_argument("--voice-code", action="store_true", help="stage the dictation policy")
routes.add_argument("--test-explorer", action="store_true", help="stage the Test Explorer policy")
routes.add_argument("--refactor", action="store_true", help="stage the Extract Function service instead")
for route in ("method","class","move","symbols"):
    routes.add_argument("--refactor-"+route, action="store_true", help=f"stage the {route} refactoring service")
parser.add_argument("destination", type=Path, help="existing APK compiled asset directory")
parser.add_argument("command", nargs=argparse.REMAINDER, help="candidate CLI, optionally prefixed by an emulator")
args = parser.parse_args()
command = args.command[1:] if args.command[:1] == ["--"] else args.command
destination = args.destination.resolve()
module = "editor-refactor-native" if args.refactor else "editor-delimiters"
for route in ("method","class","move","symbols"):
    if getattr(args,"refactor_"+route):
        module=f"editor-refactor-{route}-native"
        if route=="symbols": module="editor-symbol-native"
if args.test_explorer:
    module="editor-test-explorer-native"
if args.voice_code:
    module="editor-voice-code-native"
output = destination / f"{module}.lxc"
if not command or not destination.is_dir() or output.exists():
    parser.error(f"provide the native candidate CLI and a staging directory without {module}.lxc")
repo = Path(__file__).resolve().parents[2]
source = repo / f"android/app/src/main/assets/docs/{module}.lxs"
with tempfile.TemporaryDirectory(prefix="laxis-native-editor-", dir=destination) as directory:
    work = Path(directory)
    (work / source.name).write_bytes(source.read_bytes())
    subprocess.run(command + ["eval", f'(compile-file "{module}.lxs")'], cwd=work, check=True)
    artifact = work / output.name
    with artifact.open("rb") as stream:
        magic = stream.read(8)
    if magic not in (b"LAXAOT1\n", b"LAXAOT2\n") or artifact.stat().st_size > 4 * 1024 * 1024:
        raise SystemExit("Studio editor service requires a bounded native artifact")
    artifact.rename(output)
print(f"Native editor service staged at {output}")
