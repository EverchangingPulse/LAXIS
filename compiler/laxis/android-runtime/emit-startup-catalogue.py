#!/usr/bin/env python3
"""Offline serializer for build-owned Studio inputs, never a verifier."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import tempfile


def unique_keys(pairs):
    values = {}
    for key, value in pairs:
        if key in values:
            raise ValueError(f"Duplicate startup verification key: {key}")
        values[key] = value
    return values


def read_verification(path):
    with open(path, "rb") as handle:
        raw = handle.read(65537)
    if len(raw) > 65536:
        raise ValueError("Startup verification stamp is too large")
    result = json.loads(raw, object_pairs_hook=unique_keys)
    if not isinstance(result, dict) or set(result) != {"version", "sha256"} or type(result["version"]) is not int or result["version"] != 1:
        raise ValueError("Invalid startup verification stamp")
    hashes = result["sha256"]
    if not isinstance(hashes, dict) or any(
        not isinstance(value, str) or not re.fullmatch(r"[a-f0-9]{64}", value)
        for value in hashes.values()
    ):
        raise ValueError("Invalid startup verification digests")
    return hashes


def emit(out, entry, image, companions, verification):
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
    hashes = read_verification(verification)
    if set(hashes) != {name for _, name, _ in records}:
        raise ValueError("Startup verification stamp names do not match the bundle")
    payload = ['.section .rodata.laxis_startup,"a",%progbits']
    rows = []
    remaining = 1048576
    for i, (kind, name, path) in enumerate(records):
        file = Path(path).resolve(strict=True)
        if not file.is_file():
            raise ValueError(f"Not a regular build input: {path}")
        limit = 4194304 if kind == 2 else remaining
        with file.open("rb") as handle:
            data = handle.read(limit + 1)
        if not 0 < len(data) <= limit:
            raise ValueError(f"Startup bundle size limit exceeded: {name}")
        if hashlib.sha256(data).hexdigest() != hashes[name]:
            raise ValueError(f"Startup input does not match verification stamp: {name}")
        if kind != 2:
            remaining -= len(data)
        # Embed the actual verified bytes. Do not reopen an input via incbin.
        payload.extend([f'.Lpath{i}: .ascii "{name}"', f'.Ldata{i}:'])
        for offset in range(0, len(data), 32):
            payload.append(".byte " + ",".join(str(byte) for byte in data[offset:offset+32]))
        payload.append(f".Lend{i}:")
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
    parser.add_argument("--verification", required=True)
    parser.add_argument("--companion", action="append", default=[])
    args = parser.parse_args()
    try:
        emit(args.out, args.entry, args.image, args.companion, args.verification)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
