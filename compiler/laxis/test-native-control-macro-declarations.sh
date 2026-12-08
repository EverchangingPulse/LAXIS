#!/usr/bin/env bash
# Verify admission of the original Control macros without mistaking it for
# end-to-end coverage of interpreted callbacks passed to verified native code.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
root=$(cd "$(dirname "$0")/../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
cp "$root/lib/control.lxs" .
# Native Control uses these two checked sibling definitions; the rest of the
# bundled Meta and Sequence libraries are not part of this fixture.
sed -n '/^(defn sequence-any? /,+1p' "$root/lib/sequence.lxs" > sequence.lxs
sed -n '/^(defn meta-assoc /,+2p' "$root/lib/meta.lxs" > meta.lxs
printf '(load "sequence.lxs")\n(load "meta.lxs")\n(load "control.lxs")\n' > phase.lxs
test "$("$@" eval '(compile-file "phase.lxs")')" = '"phase.lxc"'
cat > macros.lxs <<'LAXIS'
(assert-equal 'native (car (function-info control-compile)))
(assert-equal 'let (car (macroexpand '(with-control 42))))
(assert-equal 'let (car (macroexpand '(with-effect-handlers nil 42))))
(assert-equal 42 (with-control 42))
(assert-equal 42 (with-effect-handlers nil 42))
'control-macros-pass
LAXIS
test "$("$@" eval '(do (load "phase.lxc") (load "macros.lxs"))')" = 'control-macros-pass'
sed -i "/^(defmacro with-effect-handlers /,\$s/(control-sequence body /(list body /" control.lxs
if "$@" eval '(load "phase.lxc")' > wrong-source.log 2>&1; then
    echo "An altered Control source unexpectedly loaded the original image" >&2
    exit 1
fi
echo 'PASS: native Control declaration admission, expansion, literal expressions, and changed-source rejection'
