#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn alien-replay /,$d' "$root/lib/alien-git.lxs" >alien-prefix.lxs
test "$("$@" eval '(compile-file "alien-prefix.lxs")')" = '"alien-prefix.lxc"'
cat >contract.lxs <<'LAXIS'
(def state '((alpha (present 1)) (beta (absent))))
(assert-equal '((alpha (present 2))) (alien-state-put 'alpha '(present 2) nil))
(assert-equal '((alpha (present 2)) (beta (absent))) (alien-state-put 'alpha '(present 2) state))
(assert-equal '((alpha (present 1)) (beta (present 2))) (alien-state-put 'beta '(present 2) state))
(assert-equal '((alpha (present 1)) (beta (absent)) (gamma (present 3)))
    (alien-state-put 'gamma '(present 3) state))
(assert-equal '((alpha (present 1)) (beta (absent))) state)
(assert-equal '(((pair key) (present 8)))
    (alien-state-put '(pair key) '(present 8) '(((pair key) (absent)))))
(assert-equal '((alpha (present 2)) (alpha (absent)))
    (alien-state-put 'alpha '(present 2) '((alpha (present 1)) (alpha (absent)))))
LAXIS
"$@" run alien-prefix.lxs contract.lxs
test "$("$@" eval '(do (load "alien-prefix.lxc") (load "contract.lxs"))')" = true
echo 'Native Alien Git state update: 7 exact parity cases passed'
