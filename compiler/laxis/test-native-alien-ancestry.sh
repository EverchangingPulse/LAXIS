#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn alien-history /,$d' "$root/lib/alien-git.lxs" >alien-prefix.lxs
test "$("$@" eval '(compile-file "alien-prefix.lxs")')" = '"alien-prefix.lxc"'
cat >contract.lxs <<'LAXIS'
(def records '((E1 first nil nil (absent) (present 1))
               (E2 second (E1) nil (absent) (present 2))
               (E3 third (E2) nil (absent) (present 3))
               (E4 fourth nil (E1) (absent) (present 4))
               (E5 fifth (E4 E3) nil (absent) (present 5))))
(def cycles '((A a (B) nil (absent) (present 1))
              (B b (A) nil (absent) (present 2))))
(assert-equal true (alien-ancestor? 'E1 'E2 records))
(assert-equal true (alien-ancestor? 'E1 'E3 records))
(assert-equal true (alien-ancestor? 'E1 'E5 records))
(assert-equal false (alien-ancestor? 'E1 'E4 records))
(assert-equal false (alien-ancestor? 'E3 'E1 records))
(assert-equal false (alien-ancestor? 'E1 'E1 records))
(assert-equal false (alien-ancestor? 'E1 'ABSENT records))
(assert-equal false (alien-ancestor? 'MISSING 'A cycles))
LAXIS
"$@" run alien-prefix.lxs contract.lxs
test "$("$@" eval '(do (load "alien-prefix.lxc") (load "contract.lxs"))')" = true
echo 'Native Alien Git ancestry: 8 exact parity cases passed'
