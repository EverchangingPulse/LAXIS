#!/usr/bin/env python3
"""Offline serializer for build-owned Studio inputs, never a verifier."""
import argparse
import os
from pathlib import Path
import re
import tempfile


def quoted(path):
    # This string is consumed by GNU/Clang assembly, not by a shell.
    if any(ord(c) < 32 or ord(c) > 126 for c in path):
        raise ValueError("Unsupported character in startup build input path")
    return '"' + path.replace("\\", "\\\\").replace('"', '\\"') + '"'


def emit(out, entry, image, companions):
    if len(companions) > 128:
        raise ValueError("Too many Studio startup companion sources")
    records = [(1, "studio.lxs", entry), (2, "native-startup/studio.lxc", image)]
    seen = set()
    for item in companions:
        name, sep, path = item.partition("=")
        if not sep or not re.fullmatch(r"src/lib/[A-Za-z0-9_-]{1,228}\.lxs", name) or name in seen:
            raise ValueError(f"Invalid or duplicate startup companion: {name}")
        seen.add(name)
        records.append((3, name, path))
    records[2:] = sorted(records[2:], key=lambda row: row[1])
    payload = ['.section .rodata.laxis_startup,"a",%progbits']
    rows = []
    remaining = 1048576
    for i, (kind, name, path) in enumerate(records):
        file = Path(path).resolve(strict=True)
        if not file.is_file():
            raise ValueError(f"Not a regular build input: {path}")
        size = file.stat().st_size
        if not 0 < size <= (4194304 if kind == 2 else remaining):
            raise ValueError(f"Startup bundle size limit exceeded: {name}")
        if kind != 2:
            remaining -= size
        payload.extend([f'.Lpath{i}: .ascii "{name}"', f'.Ldata{i}: .incbin {quoted(str(file))}',
                        f'.Lend{i}:', f'.if .Lend{i}-.Ldata{i} != {size}',
                        '.error "Startup build input changed size during assembly"', '.endif'])
        rows.append(f".quad {kind}, .Lpath{i}, {len(name)}, .Ldata{i}, .Lend{i}-.Ldata{i}")
    asm = payload + [
        '.p2align 3', '.global laxis_owned_startup_count', '.hidden laxis_owned_startup_count',
        '.type laxis_owned_startup_count,%object', f'laxis_owned_startup_count: .quad {len(rows)}',
        '.size laxis_owned_startup_count,8',
        '.section .data.rel.ro.laxis_startup,"aw",%progbits', '.p2align 3',
        '.global laxis_owned_startup_rows', '.hidden laxis_owned_startup_rows',
        '.type laxis_owned_startup_rows,%object', 'laxis_owned_startup_rows:',
        *rows, '.size laxis_owned_startup_rows,.-laxis_owned_startup_rows',
        '.section .note.GNU-stack,"",%progbits',
    ]
    destination = Path(out)
    with tempfile.NamedTemporaryFile(mode="w", encoding="ascii", dir=destination.parent, delete=False) as handle:
        temp = handle.name
        try:
            handle.write("\n".join(asm) + "\n")
            handle.close()
            os.replace(temp, destination)
        finally:
            Path(temp).unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", required=True)
    parser.add_argument("--entry", required=True)
    parser.add_argument("--image", required=True)
    parser.add_argument("--companion", action="append", default=[])
    args = parser.parse_args()
    try:
        emit(args.out, args.entry, args.image, args.companion)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
