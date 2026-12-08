#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn alien-ancestor-step?/,$d' "$root/lib/alien-git.lxs" >alien-prefix.lxs
test "$("$@" eval '(compile-file "alien-prefix.lxs")')" = '"alien-prefix.lxc"'
cat >contract.lxs <<'LAXIS'
(def records '((E1 first nil nil (absent) (present 1))
               (E2 second (E1) nil (absent) (present 2))
               (E3 third (E1) (E2) (absent) (present 3))))
(def cycles '((A a nil (B) (absent) (present 1))
              (B b nil (A) (absent) (present 2))))
(assert-equal '(true (E1 E2 E3)) (alien-closure records '(E3)))
(assert-equal '(true nil) (alien-closure records nil))
(assert-equal '(false invalid-selection) (alien-closure records '(E3 E3)))
(assert-equal '(false invalid-edit-records) (alien-closure '((E1 malformed)) '(E1)))
(assert-equal '(false missing-edit E9) (alien-closure records '(E9)))
(assert-equal '(false dependency-cycle A) (alien-closure cycles '(A)))
LAXIS
"$@" run alien-prefix.lxs contract.lxs
test "$("$@" eval '(do (load "alien-prefix.lxc") (load "contract.lxs"))')" = true

cat >rebind.lxs <<'LAXIS'
(def touched 0)
(set alien-records? (fn (records callback) (set touched (+ touched 1)) true))
(assert-equal "compiled expression requires a verified native target: alien-records?"
    (try (alien-closure nil nil) (catch error c (ex-message c))))
(assert-equal 0 touched)
LAXIS
test "$("$@" eval '(do (load "alien-prefix.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git closure: 6 exact parity cases and verified record validator identity passed'
