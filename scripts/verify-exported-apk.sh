#!/usr/bin/env bash
set -euo pipefail
[[ $# == 1 ]] || { echo "Usage: $0 /path/to/exported.apk"; exit 2; }
file=$1
apksigner verify --verbose --print-certs "$file"
unzip -tq "$file"
aapt2 dump badging "$file"
unzip -Z1 "$file" | grep -Fx 'assets/studio.lisp'
unzip -Z1 "$file" | grep -Fx 'lib/arm64-v8a/liblisp_studio.so'
printf 'Exported APK structural checks passed. Install it to verify execution.\n'
