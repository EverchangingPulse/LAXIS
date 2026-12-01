#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
python3 tests/network_fixture.py "$(realpath "${1:-build/lisp}")"
