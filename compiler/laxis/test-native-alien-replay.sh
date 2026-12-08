#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn alien-plan /,$d' "$root/lib/alien-git.lxs" >alien-prefix.lxs
test "$("$@" eval '(compile-file "alien-prefix.lxs")')" = '"alien-prefix.lxc"'
cat >contract.lxs <<'LAXIS'
(def entries '((E1 alpha nil nil (absent) (present 1))
               (E2 alpha (E1) nil (present 1) (present 2))
               (E3 alpha nil nil (present 1) (present 3))
               (E4 beta nil nil (absent) (present 4))))
(def initial '((alpha (present 1))))
(assert-equal '(true nil) (alien-replay nil entries nil nil))
(assert-equal '(true ((alpha (present 2)))) (alien-replay '(E1 E2) entries nil nil))
(assert-equal '(true ((alpha (present 1)))) (alien-replay '(E1) entries initial nil))
(assert-equal '(true ((alpha (present 2)))) (alien-replay '(E2) entries initial '((alpha E1))))
(assert-equal '(true ((alpha (present 1)) (beta (present 4)))) (alien-replay '(E1 E4) entries nil nil))
(assert-equal '(false concurrent-edit alpha E1 E3) (alien-replay '(E1 E3) entries nil nil))
(assert-equal '(false precondition-conflict alpha E2 (present 1) (absent))
    (alien-replay '(E2) entries nil nil))
(assert-equal '((alpha (present 1))) initial)
LAXIS
"$@" run alien-prefix.lxs contract.lxs
test "$("$@" eval '(do (load "alien-prefix.lxc") (load "contract.lxs"))')" = true
echo 'Native Alien Git replay: 8 exact parity cases passed'
