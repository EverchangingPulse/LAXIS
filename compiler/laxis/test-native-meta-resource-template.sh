#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-property /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-around)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-resource (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(def events nil)
(defn record (value) (set events (cons value events)) value)
(defn acquire-value () (record 'acquire) 42)
(defn acquire-failure () (record 'failed-acquire) (error "acquire failed"))
(defn release-value (value) (record (list 'release value)) nil)
(defn release-failure (value) (record (list 'failed-release value)) (error "cleanup failed"))
(list (macro? 'with-resource)
      (macroexpand-1 '(with-resource (resource (acquire-value) release-value) (record 'one) resource))
      (with-resource (resource (acquire-value) release-value) (record 'one) (record 'two) resource)
      (try (with-resource (resource (acquire-value) release-value)
               (record 'body-that-fails) (error "body failed"))
           (catch error c (ex-message c)))
      (try (with-resource (resource (acquire-failure) release-value) (record 'not-reached))
           (catch error c (ex-message c)))
      (try (with-resource (resource (acquire-value) release-failure)
               (record 'both-fail) (error "body failed"))
           (catch error c (ex-message c)))
      (reverse events)
      (bad-resource '(with-resource)))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (let ((resource (acquire-value))) (unwind-protect (do (record (quote one)) resource) (funcall release-value resource))) 42 \"body failed\" \"acquire failed\" \"cleanup failed\" (acquire one two (release 42) acquire body-that-fails (release 42) failed-acquire acquire both-fail (failed-release 42)) "*) ;;
    *) printf 'Unexpected resource execution: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro with-resource /,$s/unwind-protect/try/' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked resource transformer' >&2
    exit 1
fi
echo 'PASS: original Meta resource macro preserves expansion, cleanup order, error precedence, and arity rejection'
