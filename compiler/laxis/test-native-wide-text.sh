#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
cat >wide.lxs <<'LAXIS'
(defn wide-nine (value)
    (let ((x value)) (text+ x ":" 7 false nil "α" x 'end ":")))
(defn wide-order ()
    (let ((n 0))
        (text+ (do (set n (+ n 1)) n) (do (set n (+ n 1)) n)
               (do (set n (+ n 1)) n) (do (set n (+ n 1)) n)
               (do (set n (+ n 1)) n) (do (set n (+ n 1)) n)
               (do (set n (+ n 1)) n) (do (set n (+ n 1)) n)
               (do (set n (+ n 1)) n))))
(defn wide-guard (value)
    (text+ (do (print 'touched) value) value value value value value value value value))
(defn wide-error ()
    (text+ (do (print 'first) "x") "2" "3" "4" (error "first failure")
           "6" "7" "8" (do (print 'late) "9")))
LAXIS
{
    printf '(defn wide-limit (value) (text+'
    printf ' value%.0s' {1..32}
    printf '))\n'
} >>wide.lxs
test "$("$@" eval '(compile-file "wide.lxs")')" = '"wide.lxc"'

cat >contract.lxs <<'LAXIS'
(assert-equal "v:7false()αvend:" (wide-nine "v"))
(assert-equal "123456789" (wide-order))
(assert-equal "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx" (wide-limit "x"))
(try (wide-error) (catch error c (print (ex-message c))))
true
LAXIS
interpreter=$("$@" run wide.lxs contract.lxs)
native=$("$@" eval '(do (load "wide.lxc") (load "contract.lxs"))')
test "$interpreter" = $'first\n"first failure"'
test "$native" = "$interpreter"$'\ntrue'
cat >rebind.lxs <<'LAXIS'
(set text+ (fn (x) "never run"))
(try (wide-guard "x") (catch error c (print (ex-message c))))
true
LAXIS
rebind=$("$@" eval '(do (load "wide.lxc") (load "rebind.lxs"))')
test "$rebind" = $'"compiled operation requires its original text+ binding"\ntrue'
{
    printf '(defn wide-over-limit (value) (text+'
    printf ' value%.0s' {1..33}
    printf '))\n'
} >oversized.lxs
if "$@" eval '(compile-file "oversized.lxs")' >rejection.txt 2>&1; then
    echo 'Expected compile-time rejection for a 33-operand join' >&2
    exit 1
fi
grep -Fq 'Unsupported native scoped operator: text+' rejection.txt
! test -e oversized.lxc
echo 'Wide native text+: 9/32 operands, ordered evaluation, first error, rebinding, and 33 rejection passed'
