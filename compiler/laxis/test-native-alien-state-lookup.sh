#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn alien-state-put /,$d' "$root/lib/alien-git.lxs" >alien-prefix.lxs
test "$("$@" eval '(compile-file "alien-prefix.lxs")')" = '"alien-prefix.lxc"'
cat >contract.lxs <<'LAXIS'
(def entries '((E1 alpha nil nil (absent) (present 1))
               (E2 beta nil nil (absent) (present 2))
               (E3 alpha (E1) nil (present 1) (present 3))))
(def state '((alpha (present 3)) (beta (absent)) ((pair key) (present 9))))
(assert-equal '((E1 alpha nil nil (absent) (present 1))
                (E3 alpha (E1) nil (present 1) (present 3)))
    (alien-history 'alpha entries))
(assert-equal nil (alien-history 'missing entries))
(assert-equal nil (alien-history 'alpha nil))
(assert-equal '(present 3) (alien-state-get 'alpha state))
(assert-equal '(absent) (alien-state-get 'beta state))
(assert-equal '(absent) (alien-state-get 'missing state))
(assert-equal '(absent) (alien-state-get 'alpha nil))
(assert-equal '(present 9) (alien-state-get '(pair key) state))
LAXIS
"$@" run alien-prefix.lxs contract.lxs
test "$("$@" eval '(do (load "alien-prefix.lxc") (load "contract.lxs"))')" = true

cat >rebind.lxs <<'LAXIS'
(def visits 0)
(set alien-find (fn (entity state) (set visits (+ visits 1)) nil))
(assert-equal "compiled expression requires a verified native target: alien-find"
  (try (alien-state-get 'alpha nil) (catch error c (ex-message c))))
(assert-equal 0 visits)
LAXIS
test "$("$@" eval '(do (load "alien-prefix.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git history and state lookup: 8 exact parity cases and verified finder identity passed'
