#!/usr/bin/env python3
"""Offline inventory of tracked C++ and the configured targets that consume it."""
import argparse
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
import csv
import json
from pathlib import Path
import re
import shlex
import subprocess
import sys

EXT = re.compile(r"\.(?:cpp|cc|cxx|hpp|hh|hxx|ipp|inl)(?:\.in)?$", re.I)
REFERENCE = re.compile(r"[\w.-]+\.(?:cpp|cc|cxx|hpp|hh|hxx|ipp|inl)(?:\.in)?\b")


def command(args, cwd):
    proc = subprocess.run(args, cwd=cwd, text=True, capture_output=True)
    if proc.returncode:
        raise RuntimeError(f"{shlex.join(args)}\n{proc.stdout}{proc.stderr}")
    return proc.stdout


def outputs(argv):
    return argv[argv.index("-o") + 1] if "-o" in argv else None


def preprocessor(entry):
    argv = shlex.split(entry["command"])
    obj = outputs(argv)
    # Copy the configured invocation, replacing only the compile/output mode.
    index = argv.index("-o")
    del argv[index:index + 2]
    argv.remove("-c")
    paths = command(argv + ["-MM", "-MT", "dependencies"], entry["directory"])
    _, _, paths = paths.partition(":")
    if not paths.strip():
        raise RuntimeError(f"No dependency output for {obj}")
    return [Path(entry["directory"], p).resolve() for p in shlex.split(paths.replace("\\\n", " "))]


def classify(build, ninja, targets, jobs):
    entries = json.loads((build / "compile_commands.json").read_text())
    target_objects = defaultdict(set)
    if targets:
        for name, target in targets.items():
            for line in command([ninja, "-t", "commands", target], build).splitlines():
                argv = shlex.split(line)
                if "-c" in argv and (obj := outputs(argv)):
                    target_objects[obj].add(name)
        if set().union(*target_objects.values()) != set(targets):
            raise RuntimeError(f"Missing target dependencies in {build}")
    else:
        for entry in entries:
            obj = outputs(shlex.split(entry["command"]))
            if not (match := re.search(r"CMakeFiles/([^/]+)\.dir/", obj or "")):
                raise RuntimeError(f"Unknown CMake object owner: {obj}")
            target_objects[obj].add(match[1])
    selected = [e for e in entries if outputs(shlex.split(e["command"])) in target_objects]
    if {outputs(shlex.split(e["command"])) for e in selected} != set(target_objects):
        raise RuntimeError(f"Compilation database misses target objects in {build}")
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        for entry, paths in zip(selected, pool.map(preprocessor, selected)):
            obj = outputs(shlex.split(entry["command"]))
            yield target_objects[obj], paths


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--android", type=Path, required=True, help="stock Android CMake output")
    parser.add_argument("--android-aot", type=Path, required=True, help="Android LAXIS_PORT_SOURCE_DIR output")
    parser.add_argument("--host", type=Path, required=True, help="host AOT CMake output")
    parser.add_argument("--ninja", required=True)
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    tracked = command(["git", "ls-files", "-z"], root).strip("\0").split("\0")
    paths = {p for p in tracked if EXT.search(p)}
    cpp = {root / p: p for p in paths}
    templates = {Path(p).name.removesuffix(".in"): p for p in paths if p.endswith(".in")}
    seen = defaultdict(lambda: defaultdict(set))
    targets = {"Studio JNI": "lisp_studio", "bundled CLI": "libnativelisp_cli.so", "exported app": "laxis_app"}
    for mode, build, selection in (("android", args.android, targets), ("android-aot", args.android_aot, targets),
                                    ("host", args.host, None)):
        for labels, uses in classify(build.resolve(), args.ninja, selection, args.jobs):
            for file in uses:
                name = cpp.get(file)
                if not name and file.name in templates and file.is_relative_to(build.resolve()):
                    name = templates[file.name]
                if name:
                    seen[name][mode].update(labels)

    # Report references outside the configure results (manual scripts, docs,
    # includes behind other macros), without treating a mention as execution.
    names = defaultdict(set)
    for p in paths:
        names[Path(p).name].add(p)
    references = defaultdict(set)
    for p in tracked:
        if p in paths or Path(p).suffix in {".cmake", ".sh", ".py", ".yml", ".yaml", ".gradle", ".mk", ".md"} or Path(p).name == "CMakeLists.txt":
            raw = (root / p).read_text(errors="replace")
            for word in set(REFERENCE.findall(raw)):
                for name in names[word] - {p}:
                    references[name].add(p)
    writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
    writer.writerow(("file", "Android stock targets", "Android AOT targets", "Host CMake targets", "other reference files"))
    for name in sorted(paths):
        row = seen[name]
        writer.writerow((name, *((", ".join(sorted(row.get(k, ()))) or "-") for k in ("android", "android-aot", "host")),
                         (", ".join(sorted(references[name])) or "-") if not row else "-"))


if __name__ == "__main__":
    main()
