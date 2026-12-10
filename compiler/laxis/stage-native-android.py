"""Stage offline Android compiler proof assets; never a release input producer."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

NATIVE_MAGIC = (b"LAXAOT1\n", b"LAXAOT2\n")
ANDROID_IMAGE_LIMIT = 1024 * 1024
REPOSITORY = Path(__file__).resolve().parents[2]


def checked_image(image):
    if not image.is_file():
        raise ValueError(f"{image.name}: compiler did not produce the native image")
    with image.open("rb") as stream:
        magic = stream.read(8)
        if magic not in NATIVE_MAGIC:
            raise ValueError(f"{image.name}: expected an independent native compiler artifact")
    # Match the runtime loader and APK packager: only the compact format
    # has the larger aggregate bound.
    limit = ANDROID_IMAGE_LIMIT * (4 if magic == b"LAXAOT2\n" else 1)
    if image.stat().st_size > limit:
        raise ValueError(f"{image.name}: exceeds the Android loader bound")


def compile_library(command, work, source):
    relative = source.relative_to(work).as_posix()
    result = subprocess.run(
        [*command, "eval", f'(compile-file "{relative}")'],
        cwd=work, capture_output=True, text=True,
    )
    if result.returncode:
        return f"{source.name}: {result.stderr.strip() or result.stdout.strip()}"
    try:
        checked_image(source.with_suffix(".lxc"))
    except ValueError as error:
        return str(error)
    return None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--offline-proof", action="store_true", help="acknowledge that this output is not release-verified")
    parser.add_argument("--jobs", type=int, default=3, choices=range(1, 4))
    parser.add_argument("destination", type=Path, help="new directory for native Android assets")
    parser.add_argument("command", nargs=argparse.REMAINDER, help="candidate CLI, optionally prefixed by an emulator")
    args = parser.parse_args()
    if not args.offline_proof:
        parser.error("release staging is unavailable; this tool is only for explicit offline proof work (--offline-proof)")
    command = args.command[1:] if args.command[:1] == ["--"] else args.command
    destination = args.destination.resolve()
    if not command or not destination.parent.is_dir() or destination.exists():
        parser.error("provide the candidate CLI and a new destination in an existing directory")
    sources = REPOSITORY / "lib"
    assistant_document = REPOSITORY / "android/app/src/main/assets/docs/assistant.lxs"
    if assistant_document.read_bytes() != (sources / "assistant.lxs").read_bytes():
        raise SystemExit("Packaged Assistant source differs from the native compiler input.")

    with tempfile.TemporaryDirectory(prefix="laxis-native-android-", dir=destination.parent) as temp:
        work = Path(temp)
        staged = work / "staged"
        staged.mkdir()
        library_tree = work / "src/lib"
        library_tree.mkdir(parents=True)
        for source in sorted(sources.glob("*.lxs")):
            shutil.copyfile(source, library_tree / source.name)

        libraries = sorted(library_tree.glob("*.lxs"))
        studio_command = [
            sys.executable, str(Path(__file__).with_name("stage-native-studio.py")),
            "--offline-proof", str(staged / "native-startup"), "--", *command,
        ]
        with ThreadPoolExecutor(max_workers=args.jobs) as executor:
            studio = executor.submit(subprocess.run, studio_command,
                                     capture_output=True, text=True)
            failures = [error for error in executor.map(
                lambda source: compile_library(command, work, source), libraries
            ) if error is not None]
            startup = studio.result()
        if startup.returncode:
            failures.insert(0, f"Studio startup: {startup.stderr.strip() or startup.stdout.strip()}")
        if failures:
            raise SystemExit("Native Studio or library compilation failed; no Android assets were staged.\n"
                             + "\n".join(failures))

        compiled = staged / "compiled"
        compiled.mkdir()
        for source in libraries:
            native = source.with_suffix(".lxc")
            native.rename(compiled / native.name)
        staged.rename(destination)
    print(f"Staged native Studio startup and {len(libraries)} native libraries at {destination}.")
    print("Offline proof output only. No release verifier stamp was issued.")


if __name__ == "__main__":
    main()
