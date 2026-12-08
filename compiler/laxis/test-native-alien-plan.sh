#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn alien-three-way-lists /,$d' "$root/lib/alien-git.lxs" >alien-prefix.lxs
test "$("$@" eval '(compile-file "alien-prefix.lxs")')" = '"alien-prefix.lxc"'
cat >contract.lxs <<'LAXIS'
(def entries '((E1 alpha nil nil (absent) (present 1))
               (E2 alpha (E1) nil (present 1) (present 2))
               (E3 alpha nil nil (present 1) (present 3))))
(def baseline '((untouched (present 7))))
(assert-equal '(true (E1 E2) ((untouched (present 7)) (alpha (present 2))))
    (alien-plan entries '(E2) baseline))
(assert-equal '(true nil ((untouched (present 7)))) (alien-plan entries nil baseline))
(assert-equal '(false invalid-baseline) (alien-plan entries '(E1) '((alpha invalid))))
(assert-equal '(false invalid-selection) (alien-plan entries '(E1 E1) nil))
(assert-equal '(false invalid-edit-records) (alien-plan '((malformed)) '(E1) nil))
(assert-equal '(false missing-edit E9) (alien-plan entries '(E9) nil))
(assert-equal '(false concurrent-edit alpha E1 E3) (alien-plan entries '(E1 E3) nil))
(assert-equal '(false precondition-conflict alpha E1 (absent) (present 5))
    (alien-plan entries '(E1) '((alpha (present 5)))))
LAXIS
"$@" run alien-prefix.lxs contract.lxs
test "$("$@" eval '(do (load "alien-prefix.lxc") (load "contract.lxs"))')" = true

cat >rebind.lxs <<'LAXIS'
(def touched 0)
(set alien-records? (fn (records callback) (set touched (+ touched 1)) true))
(assert-equal "compiled expression requires a verified native target: alien-records?"
    (try (alien-plan nil nil nil) (catch error c (ex-message c))))
(assert-equal 0 touched)
LAXIS
test "$("$@" eval '(do (load "alien-prefix.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git planning: 8 exact parity cases and verified record validator identity passed'
