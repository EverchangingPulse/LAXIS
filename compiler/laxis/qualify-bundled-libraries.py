"""Build the exact library inventory used by the Studio bundle; no legacy fallback."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--jobs", type=int, default=2)
parser.add_argument("--report", type=Path, required=True)
parser.add_argument("command", nargs=argparse.REMAINDER, help="candidate CLI, optionally prefixed by an emulator")
args = parser.parse_args()
command = args.command[1:] if args.command[:1] == ["--"] else args.command
if not command or args.jobs < 1:
    parser.error("provide a candidate CLI and at least one worker")

repository = Path(__file__).resolve().parents[2]
libraries = sorted((repository / "lib").glob("*.lxs"))


def invoke(root, expression):
    try:
        process = subprocess.run(command + ["eval", expression], cwd=root,
                                 capture_output=True, text=True, timeout=120)
    except subprocess.TimeoutExpired:
        return {"rc": None, "stdout": "", "stderr": "candidate timed out"}
    return {"rc": process.returncode, "stdout": process.stdout, "stderr": process.stderr}


def qualify(library):
    with tempfile.TemporaryDirectory(prefix="laxis-library-") as directory:
        root = Path(directory)
        # Module dependencies resolve in the same project-relative namespace as
        # the Studio source. Copy exact sources; the build never edits its input.
        (root / "src").mkdir()
        shutil.copytree(repository / "lib", root / "src/lib")
        source = f"src/lib/{library.name}"
        artifact = root / Path(source).with_suffix(".lxc")
        built = invoke(root, f"(compile-file {json.dumps(source)})")
        result = {"source": source, "emit": built, "native_load": None, "sha256": None}
        if built["rc"] == 0 and artifact.is_file():
            result["sha256"] = hashlib.sha256(artifact.read_bytes()).hexdigest()
            result["native_load"] = invoke(root, f"(load {json.dumps(artifact.relative_to(root).as_posix())})")
        return result


with ThreadPoolExecutor(max_workers=args.jobs) as executor, args.report.open("w") as report:
    successes = 0
    for result in executor.map(qualify, libraries):
        print(json.dumps(result, ensure_ascii=False), file=report, flush=True)
        status = "emission rejected"
        if result["native_load"] is not None:
            status = "native load rejected" if result["native_load"]["rc"] != 0 else "compiled and loaded"
        successes += status == "compiled and loaded"
        print(f'{result["source"]}: {status}', flush=True)

print(f"{successes}/{len(libraries)} unchanged bundled libraries compiled and loaded.")
raise SystemExit(0 if successes == len(libraries) else 1)
