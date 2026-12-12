#!/usr/bin/env bash
# Verify private names in the compile-only worker's build-owned root table.
set -euo pipefail
if (( $# != 1 )); then echo "Usage: $0 LAXIS_BOOTSTRAP" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
        standalone-reader-backend closed-source-units closed-callbacks closed-startup closed-boxed-startup; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    cat <<'LXS'
(defn check (mode)
    (let ((capability '("%studio-workspace-capability" 12))
          (private '("%li-frame-class" 11)))
        (let ((roots (cond
                  ((eq? mode "absent") (list capability))
                  ((eq? mode "uncommitted") (list capability '("%li-frame-class" 1)))
                  ((eq? mode "no-capability") (list private))
                  (else (list capability private)))))
            (list true (arm64-boxed-linked-entry-with-state
                '(defn phase-private-root () %li-frame-class) 0 nil roots)))))
LXS
} > compiler.lxs
"$bootstrap" call-task "$w/compiler.lxs" check allowed > linked.S
grep -Fq 'bl laxis_native_committed_read' linked.S
for mode in absent uncommitted no-capability; do
    if "$bootstrap" call-task "$w/compiler.lxs" check "$mode" > rejected 2>&1; then
        echo "Unexpected acceptance of a private name: $mode" >&2
        exit 1
    fi
    grep -Fq 'Invalid boxed startup binding name: %li-frame-class' rejected
done
echo 'PASS: native phase root read requires an exact committed binding and Studio capability'
