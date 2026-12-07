#!/usr/bin/env python3
"""Build a native compiler bootstrap with the preserved LAXIS compiler."""
from __future__ import annotations

import argparse
import concurrent.futures
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

PORT = Path(__file__).resolve().parent
LOAD = re.compile(r'^\s*\(load "((?:managed/)[^"/]+\.lxc)"\)\s*$')
NATIVE_MAGIC = (b"LAXC",)


def bootstrap_units() -> list[Path]:
    manifest = PORT / "integrated" / "load-compiler.lxs"
    units: list[Path] = []
    for line in manifest.read_text(encoding="utf-8").splitlines():
        if not line.strip() or line.lstrip().startswith(";"):
            continue
        match = LOAD.fullmatch(line)
        if not match:
            raise ValueError(f"bootstrap manifest must load only literal .lxc units: {line}")
        unit = Path(match.group(1)).with_suffix(".lxs")
        if unit in units:
            raise ValueError(f"duplicate bootstrap unit: {unit}")
        units.append(unit)
    if not units:
        raise ValueError("no compiler bootstrap units")
    return units


def compile_unit(legacy: list[str], unit: Path, tree: Path, direct: bool) -> tuple[Path, bytes | None, str]:
    source = PORT / "integrated" / unit
    if not source.is_file():
        return unit, None, "source file is missing"
    local = tree / unit
    local.parent.mkdir(exist_ok=True, parents=True)
    shutil.copyfile(source, local)
    artifact = local.with_suffix(".lxc")
    try:
        # The driver is one compiler call. No unit is loaded or interpreted.
        cmd = legacy + ([local.as_posix()] if direct else
                        ["eval", f"(compile-file {json.dumps(local.as_posix())})"])
        result = subprocess.run(cmd, text=True, capture_output=True, timeout=90, check=False)
    except (OSError, subprocess.TimeoutExpired) as exc:
        return unit, None, str(exc)
    if result.returncode or not artifact.is_file():
        error = (result.stderr or result.stdout).strip().replace(str(tree) + "/", "")
        return unit, None, error or f"no native artifact (exit {result.returncode})"
    data = artifact.read_bytes()
    if not data.startswith(NATIVE_MAGIC) or len(data) > 1024 * 1024:
        return unit, None, "compiler did not produce a bounded native LAXC artifact"
    return unit, data, ""


def write_header(output: Path, units: list[tuple[Path, bytes | None, str]]) -> None:
    output.parent.mkdir(exist_ok=True, parents=True)
    with tempfile.NamedTemporaryFile(mode="w", encoding="ascii", dir=output.parent, delete=False) as out:
        temporary = Path(out.name)
        try:
            print("#pragma once\n#include <array>\n#include <string_view>\n", file=out)
            print("struct LaxisCompilerUnit { std::string_view origin, bytes; };", file=out)
            for index, (_, data, _) in enumerate(units):
                assert data is not None
                print(f"inline constexpr char laxis_bootstrap_{index}[] =", file=out)
                for pos in range(0, len(data), 40):
                    encoded = "".join(f"\\x{byte:02x}" for byte in data[pos:pos + 40])
                    print(f'    "{encoded}"', file=out)
                print("    ;", file=out)
            print(f"inline constexpr std::array<LaxisCompilerUnit,{len(units)}> laxis_port_compiled_units{{{{", file=out)
            for index, (unit, data, _) in enumerate(units):
                print(f'    {{ "<LAXIS compiler>/{unit.as_posix()}", {{laxis_bootstrap_{index}, {len(data)}}} }},', file=out)
            print("}};", file=out)
            out.flush()
            temporary.replace(output)
        finally:
            temporary.unlink(missing_ok=True)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument("--direct", action="store_true", help="Use the old native-module bootstrap-emit driver")
    parser.add_argument("--legacy", nargs=argparse.REMAINDER, required=True,
                        help="Executable and optional emulator prefix; last argument group")
    args = parser.parse_args()
    if not args.legacy:
        parser.error("--legacy needs the preserved compiler command")
    with tempfile.TemporaryDirectory(prefix="laxis-native-bootstrap-") as work:
        with concurrent.futures.ThreadPoolExecutor(max_workers=max(1,args.jobs)) as pool:
            outcomes = list(pool.map(lambda unit: compile_unit(args.legacy, unit, Path(work), args.direct), bootstrap_units()))
    args.report.parent.mkdir(exist_ok=True, parents=True)
    lines = [("OK    " if data is not None else "FAIL  ") + unit.as_posix() + (": " + why if why else "")
             for unit, data, why in outcomes]
    failed = sum(data is None for _, data, _ in outcomes)
    summary = f"Native bootstrap: {len(outcomes)-failed}/{len(outcomes)} units emitted; {failed} rejected."
    args.report.write_text(summary + "\n" + "\n".join(lines) + "\n", encoding="utf-8")
    print(summary)
    if failed:
        args.output.unlink(missing_ok=True)  # Do not let a stale bundle mask this run.
        return 1
    write_header(args.output,outcomes)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
