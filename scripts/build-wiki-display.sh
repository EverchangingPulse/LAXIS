#!/usr/bin/env bash
# Build the view data using the same LAXIS resolver and learning graph as g-wiki.
set -euo pipefail
test "$#" -eq 1 || { echo "Usage: $0 /path/to/host/lisp" >&2; exit 2; }
lisp=$(realpath "$1")
cd "$(dirname "$0")/.."
tmp=$(mktemp)
trap 'rm -f -- "$tmp"' EXIT
"$lisp" run lib/sequence.lxs lib/ui.lxs lib/wiki.lxs ide/wiki-ui.lxs scripts/export-wiki-display.lxs >"$tmp"
python3 - "$tmp" <<'PY'
import hashlib, json, pathlib, sys
inputs = ("lib/wiki.lxs", "lib/wiki-entries.lxd", "lib/wiki-terms.lxd",
          "lib/wiki-learning.lxd", "ide/wiki-ui.lxs", "scripts/export-wiki-display.lxs")
compiled = json.loads(json.loads(pathlib.Path(sys.argv[1]).read_text()))
compiled["sourceSha256"] = {name: hashlib.sha256(pathlib.Path(name).read_bytes()).hexdigest() for name in inputs}
pathlib.Path("android/app/src/main/assets/docs/wiki-display.json").write_text(
    json.dumps(compiled, ensure_ascii=False, sort_keys=True, separators=(",", ":")) + "\n")
PY
