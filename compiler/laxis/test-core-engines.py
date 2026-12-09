#!/usr/bin/env python3
"""Compare the LAXIS-written evaluator and independent AOT compiler case by case."""
from __future__ import annotations

import argparse
from collections import Counter
import concurrent.futures
import csv
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
MARKER = '"__LAXIS_CORE_CHECK_RESULT_V1__"'
NATIVE_MAGIC = (b"LAXAOT1\n", b"LAXAOT2\n")


def fail(status: str, phase: str, detail: str = "") -> dict:
    return {"status": status, "phase": phase, "detail": detail}


def execute(cli: list[str], cwd: Path, timeout: int, expression: str) -> tuple[int, str, str]:
    p = subprocess.run(cli + ["eval", expression], cwd=cwd, text=True,
                       encoding="utf-8", errors="replace", capture_output=True, timeout=timeout)
    return p.returncode, p.stdout, p.stderr


def diagnostic(stderr: str, stdout: str) -> str:
    return (stderr.strip() or stdout.strip() or "Engine returned no diagnostic")[:2400]


def check_output(code: int, stdout: str, stderr: str, fixture: dict, phase: str) -> dict:
    if code:
        detail = diagnostic(stderr, stdout)
        low = detail.lower()
        missing = "unbound symbol" in low or "unbound managed expression symbol" in low
        unsupported = "unsupported" in low or "not implemented" in low
        return fail("missing-binding" if missing else "unsupported" if unsupported else "runtime-error", phase, detail)
    lines = stdout.rstrip("\n").split("\n")
    try:
        index = lines.index(MARKER)
    except ValueError:
        return fail("harness-error", phase, "Engine returned no result marker: " + stdout[:1000])
    observed = "\n".join(lines[index+1:])
    observed_stdout = "\n".join(lines[:index])
    expected_stdout = fixture.get("expected_stdout", "").rstrip("\n")
    if observed != fixture["expected"] or observed_stdout != expected_stdout:
        return fail("wrong-result", phase, f"value expected {fixture['expected']!r}; got {observed!r}; "
                    f"stdout expected {expected_stdout!r}; got {observed_stdout!r}"[:2400])
    return fail("pass", phase)


def guest_environment(fixture: dict) -> str:
    allowed = fixture.get("guest_files", [])
    if not allowed:
        return "(laxis-interpreter-environment)"
    # The fixtures run in temporary directories, but restrict every grant to
    # exact fixture paths. Never give these cases ambient filesystem access.
    providers = {
        "read-text-file": '(fn (p) (if (= p "fixture.txt") (read-text-file p) (error "fixture path not allowed")))',
        "load-image": '(fn (p) (if (if (= p "fixture.ppm") true (= p "saved.ppm")) (load-image p) (error "fixture path not allowed")))',
        "save-image": '(fn (c p) (if (= p "saved.ppm") (save-image c p) (error "fixture path not allowed")))',
    }
    if not isinstance(allowed, list) or not all(isinstance(name, str) and name in providers for name in allowed):
        raise ValueError("Invalid fixture file capability")
    grants = " ".join(providers[name] if name in allowed else "nil" for name in providers)
    return f"(laxis-interpreter-environment-with-files {grants})"


def run_case(backend: str, fixture: dict, guest: Path, cli: list[str], timeout: int) -> dict:
    phase = "guest-eval" if backend == "interpreter" else "compile"
    try:
        with tempfile.TemporaryDirectory(prefix="laxis-core-check-") as directory:
            cwd = Path(directory)
            # Known fixtures are owned by this case and cannot mutate the repo.
            (cwd / "fixture.txt").write_bytes(b"LAXIS fixture\n")
            (cwd / "fixture.ppm").write_bytes(b"P6\n1 1\n255\n\x00\x00\x2a")
            if backend == "interpreter":
                shutil.copyfile(guest, cwd / "laxis-guest.lxs")
                quoted = json.dumps("(do\n" + fixture["source"] + "\n)", ensure_ascii=False)
                # Stock eval only launches the evaluator; fixture source is passed
                # as text into the separately loaded LAXIS-written evaluator.
                expression = f'''(do (load "laxis-guest.lxs")
                    (let ((answer (laxis-interpreter-read-eval {quoted} {guest_environment(fixture)})))
                        (print {MARKER}) answer))'''
            else:
                (cwd / "case.lxs").write_text(fixture["source"] + "\n", encoding="utf-8")
                code, stdout, stderr = execute(cli, cwd, timeout, '(compile-file "case.lxs")')
                if code:
                    detail = diagnostic(stderr, stdout)
                    low = detail.lower()
                    missing = "unbound symbol" in low or "unbound managed expression symbol" in low
                    rejected = "unsupported" in low or "not implemented" in low
                    return fail("missing-binding" if missing else "unsupported" if rejected else "compile-rejected",
                                phase, detail)
                artifact = cwd / "case.lxc"
                if not artifact.is_file() or not artifact.read_bytes().startswith(NATIVE_MAGIC):
                    return fail("non-native-artifact", phase, "No authenticated AOT artifact was emitted.")
                phase = "native-load-run"
                # Never evaluate case.lxs in the stock interpreter on this route.
                expression = f'(let ((answer (load "case.lxc"))) (print {MARKER}) answer)'
            return check_output(*execute(cli, cwd, timeout, expression), fixture, phase)
    except subprocess.TimeoutExpired:
        return fail("timeout", phase, f"Exceeded {timeout}s in this phase.")
    except (OSError, ValueError) as e:
        return fail("harness-error", phase, str(e))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cases", type=Path, default=ROOT / "tests/core-engine-cases.json")
    parser.add_argument("--inventory", type=Path, default=ROOT / "tests/core-engine-inventory.json")
    parser.add_argument("--guest", type=Path, default=ROOT / "interpreter/laxis-interpreter.lxs")
    parser.add_argument("--report", type=Path, required=True, help="CSV results, one row per case and engine")
    parser.add_argument("--backend", choices=("both", "interpreter", "compiler"), default="both")
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--timeout", type=int, default=90, help="Per case and per phase")
    parser.add_argument("--only", action="append", default=[], metavar="NAME", help="Repeat to select specific cases")
    parser.add_argument("cli", nargs=argparse.REMAINDER, help="After --, command and optional emulator prefix")
    args = parser.parse_args()
    cli = args.cli[1:] if args.cli[:1] == ["--"] else args.cli
    if not cli or not 1 <= args.jobs <= 16 or not 1 <= args.timeout <= 600:
        parser.error("Provide a CLI after --, jobs in [1,16], and timeout in [1,600].")
    cli = [str(Path(value).resolve()) if ("/" in value and Path(value).is_file()) else value for value in cli]
    guest = args.guest.resolve()
    cases = json.loads(args.cases.read_text(encoding="utf-8"))
    inventory = json.loads(args.inventory.read_text(encoding="utf-8"))
    selected = args.only or sorted(set(cases) | set(inventory))
    if args.only and any(name not in cases and name not in inventory for name in selected):
        parser.error("--only must identify a known fixture or inventory name.")
    backends = ("interpreter", "compiler") if args.backend == "both" else (args.backend,)
    if "interpreter" in backends and not guest.is_file():
        parser.error("The LAXIS-written evaluator file is required for interpreter checks.")
    jobs = [(name, backend) for name in selected for backend in backends]
    totals: dict[str, Counter] = {backend: Counter() for backend in backends}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    fields = ("name", "kind", "engine", "status", "phase", "detail")
    with args.report.open("w", newline="", encoding="utf-8") as file, \
         concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
        writer = csv.DictWriter(file, fieldnames=fields)
        writer.writeheader()
        futures = {pool.submit(run_case, backend, cases[name], guest, cli, args.timeout): (name, backend)
                   for name, backend in jobs if name in cases}
        for name, backend in jobs:
            if name in cases:
                continue
            meta = inventory.get(name)
            note = meta.get("fixture_note", "") if isinstance(meta, dict) else ""
            kind = meta.get("kind", "") if isinstance(meta, dict) else meta or ""
            writer.writerow(dict(name=name, kind=kind, engine=backend,
                                 **fail("not-tested", "inventory", note or "No deterministic fixture registered.")))
            totals[backend]["not-tested"] += 1
        file.flush()
        for future in concurrent.futures.as_completed(futures):
            name, backend = futures[future]
            meta = inventory.get(name)
            kind = meta.get("kind", "") if isinstance(meta, dict) else meta or ""
            result = future.result()
            writer.writerow(dict(name=name, kind=kind, engine=backend, **result))
            file.flush()
            totals[backend][result["status"]] += 1
    for backend, counts in totals.items():
        print(backend + ": " + ", ".join(f"{key}={value}" for key, value in sorted(counts.items())))
    print(f"Case-level report: {args.report}")
    if any(key != "pass" for count in totals.values() for key in count):
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
