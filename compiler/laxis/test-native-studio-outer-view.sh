#!/usr/bin/env bash
# Check exact artifact emission. Full startup exercises the view's runtime links.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
grep '^[(]defn view ' "$source_root/android/app/src/main/assets/studio.lxs" > view.lxs
test "$("$@" eval '(compile-file "view.lxs")')" = '"view.lxc"'
case "$(head -c 8 view.lxc)" in
    LAXAOT1|LAXAOT2) ;;
    *) echo 'Expected an authenticated native artifact' >&2; exit 1 ;;
esac
sed 's/layout-accessory-enabled))$/layout-accessory-enabled false))/' view.lxs > altered.lxs
if "$@" eval '(compile-file "altered.lxs")' >altered.log 2>&1; then
    echo 'Expected the changed outer view to fail the exact source gate' >&2; exit 1
fi
test ! -e altered.lxc
echo 'PASS: original eleven-field Studio view emits; changed source is not admitted'
