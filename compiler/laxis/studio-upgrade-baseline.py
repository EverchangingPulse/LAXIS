"""Fingerprint protected tracked files for the first self-upgrade-capable Studio APK."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys

UPDATABLE = {b"android/app/src/main/assets/studio.lxs",
             b"android/app/src/main/assets/layout.lxd", b"ide/layout.lxd"}


def baseline(tree):
    assert tree.endswith(b"\0")
    selected = set()
    digest = hashlib.sha256()
    for record in tree[:-1].split(b"\0"):
        meta, name = record.split(b"\t", 1)
        if name == b".gitdep":
            continue
        if name in UPDATABLE:
            if not meta.startswith(b"100644 blob "):
                raise ValueError("Invalid updatable Studio file mode")
            selected.add(name)
        else:
            digest.update(record + b"\0")
    if selected != UPDATABLE:
        raise ValueError("Missing protected Studio entry/layout inputs")
    return digest.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("checkout", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    root_tree = subprocess.check_output(["git", "-C", str(args.checkout), "rev-parse", "HEAD^{tree}"], text=True).strip()
    tree = subprocess.check_output(["git", "-C", str(args.checkout), "ls-tree", "-rz", "--full-tree", "HEAD"])
    if subprocess.check_output(["git", "-C", str(args.checkout), "diff", "--name-only", "HEAD"]).strip():
        sys.exit("Commit the exact Studio build inputs before generating upgrade provenance.")
    with args.output.open("x", encoding="ascii") as output:
        output.write("LAXIS-UPGRADE-1\n" + baseline(tree) + "\n" + root_tree + "\n")


if __name__ == "__main__":
    main()
