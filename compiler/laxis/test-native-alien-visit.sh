#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn alien-closure/,$d' "$root/lib/alien-git.lxs" >alien-prefix.lxs
test "$("$@" eval '(compile-file "alien-prefix.lxs")')" = '"alien-prefix.lxc"'
cat >contract.lxs <<'LAXIS'
(def records '((E1 first nil nil (absent) (present 1))
               (E2 second (E1) nil (absent) (present 2))
               (E3 third (E1) (E2) (absent) (present 3))))
(def cycles '((A a nil (B) (absent) (present 1))
              (B b nil (A) (absent) (present 2))))
(assert-equal '(true (E1 E2 E3)) (alien-visit 'E3 records nil nil))
(assert-equal '(true (E1 E2 E3)) (alien-visit-many '(E2 E1 E3) records nil nil))
(assert-equal '(true (E1)) (alien-visit 'E1 records nil '(E1)))
(assert-equal '(true (E1)) (alien-visit-many nil records nil '(E1)))
(assert-equal '(false missing-edit E9) (alien-visit 'E9 records nil nil))
(assert-equal '(false dependency-cycle A) (alien-visit 'A cycles nil nil))
LAXIS
"$@" run alien-prefix.lxs contract.lxs
test "$("$@" eval '(do (load "alien-prefix.lxc") (load "contract.lxs"))')" = true

cat >rebind.lxs <<'LAXIS'
(set alien-member? (fn (value items) true))
(assert-equal "compiled expression requires a verified native target: alien-member?"
    (try (alien-visit 'E1 nil nil nil) (catch error c (ex-message c))))
LAXIS
test "$("$@" eval '(do (load "alien-prefix.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git visit: 6 exact parity cases and verified dependency rejection passed'
