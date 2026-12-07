#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
cli=$(realpath "${1:-build/lisp}")
studio="$PWD/android/app/src/main/assets/studio.lxs"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
project="$work/projects/LAXIS"
mkdir -p "$project/src" "$project/lib" "$project/tests"
sed -e 's|src/main.lisp|src/main.lxs|g' \
    -e 's|lib/collections.lisp|lib/collections.lxs|g' \
    -e 's|lib/alien-git.lisp|lib/alien-git.lxs|g' \
    -e 's|tests/laxis-project.lisp|tests/laxis-project.lxs|g' \
    -e 's|tests/unicode.lisp|tests/unicode.lxs|g' \
    -e 's|tests/alien-git.lisp|tests/alien-git.lxs|g' LAXIS.lxp > "$project/LAXIS.lxp"
cp src/main.lxs "$project/src/"
cp lib/collections.lxs lib/alien-git.lxs "$project/lib/"
cp tests/laxis-project.lxs tests/unicode.lxs tests/alien-git.lxs "$project/tests/"
# A compile-time macro provider needs no native artifact; its consumer does.
macro_work="$work/macro-work"
macro_project="$macro_work/projects/Macro"
mkdir -p "$macro_project/src/lib" "$macro_project/modules/provider" "$macro_project/modules/consumer"
cat > "$macro_project/Macro.lxp" <<'LISP'
(project (name "Macro") (version "1.0.0") (entry "") (sources ()) (dependencies ()) (modules ("provider" "consumer")) (exports ()) (profiles ((Debug mixed) (Release mixed))) (tests ()))
LISP
cat > "$macro_project/modules/provider/provider.lxd" <<'LISP'
(lxd (kind module) (name "provider") (payload (module (name "provider") (version "1.0.0") (entry "") (sources ("src/lib/provider.lxs")) (dependencies ()) (exports ()) (profiles ((Debug mixed) (Release mixed))) (tests ()))))
LISP
cat > "$macro_project/modules/consumer/consumer.lxd" <<'LISP'
(lxd (kind module) (name "consumer") (payload (module (name "consumer") (version "1.0.0") (entry "") (sources ("src/lib/consumer.lxs")) (dependencies (("projects/Macro/modules/provider/provider.lxd" "1.0.0"))) (exports ()) (profiles ((Debug mixed) (Release mixed))) (tests ()))))
LISP
mkdir -p "$macro_project/modules/retained"
printf '%s\n' '(module user-metadata)' > "$macro_project/modules/retained/module.lisp"
printf '%s\n' '(defn retained () 1)' > "$macro_project/src/lib/retained.lxs"
printf '%s\n' '(defmacro add-value (x) `(+ ,x 2))' > "$macro_project/src/lib/provider.lxs"
printf '%s\n' '(defn sample ((x :i64)) :i64 (add-value x))' > "$macro_project/src/lib/consumer.lxs"
"$cli" ide-task "$macro_work" "$studio" Macro build modules/consumer/consumer.lxd Debug > "$work/macro-build.log"
[[ $(cat "$macro_project/modules/retained/module.lisp") == '(module user-metadata)' ]]
[[ ! -e "$macro_project/modules/retained/retained.lxd" ]]
macro_artifact="$macro_work/build-asm/projects/Macro/src/lib/consumer.lxs/form-1.lxc"
[[ -s "$macro_artifact" ]]
grep -F 'lisp_entry:' "$macro_artifact" >/dev/null
[[ ! -e "$macro_work/build-asm/projects/Macro/src/lib/provider.lxs/form-1.lxc" ]]
printf '%s\n' '(defn sample ((x :i64)) :i64 (/ x 2))' > "$macro_project/src/lib/consumer.lxs"
if "$cli" ide-task "$macro_work" "$studio" Macro build modules/consumer/consumer.lxd Debug > "$work/macro-reject.log" 2>&1; then
    printf '%s\n' 'FAIL: unsupported runtime form accepted as native' >&2; exit 1
fi
build_expect_diagnostic "$work/macro-reject.log" 'Native unsupported'
[[ ! -e "$macro_artifact" ]]
printf '%s\n' '(defmacro add-value (x) (error "provider expansion error"))' > "$macro_project/src/lib/provider.lxs"
printf '%s\n' '(defn sample ((x :i64)) :i64 (add-value x))' > "$macro_project/src/lib/consumer.lxs"
if "$cli" ide-task "$macro_work" "$studio" Macro build modules/consumer/consumer.lxd Debug > "$work/macro-error.log" 2>&1; then
    printf '%s\n' 'FAIL: macro expansion error was ignored' >&2; exit 1
fi
build_expect_diagnostic "$work/macro-error.log" 'provider expansion error'
printf '%s\n' 'PASS: compile-time macro provider, expansion errors and unsupported runtime rejection'
for profile in Debug Release; do
    build_step "LAXIS $profile build" "$cli" ide-task "$work" "$studio" LAXIS build '' "$profile"
    build_step "LAXIS $profile tests" "$cli" ide-task "$work" "$studio" LAXIS test '' "$profile"
done
# Exercise the profile selected by the project manifest with identical source.
cat > "$project/src/typed-fixture.lxs" <<'LISP'
(defn fixture-scale ((x :i64)) :i64 (if (< x 0) (- 0 x) (* x 2)))
(defn fixture-call (x) (fixture-scale x))
(defn fixture-loop ((n :i64)) :i64
    (let ((sum 0))
        (loop (> n 0) (set sum (+ sum n)) (set n (- n 1)))
        sum))
LISP
cat > "$project/tests/profile.lxs" <<'LISP'
(load "src/typed-fixture.lxs")
(assert-equal 42 (fixture-call 21))
(assert-equal 3 (fixture-call -3))
(assert-equal 0 (fixture-loop 0))
(assert-equal 500500 (fixture-loop 1000))
(assert-equal true (try (bytecode-vm-compile nil) (catch :unbound-symbol c true)))
(assert-equal true (try (bytecode-vm-run nil nil) (catch :unbound-symbol c true)))
(print "profile parity passed")
LISP
for profile in Debug Release; do
    log="$work/profile-$profile.log"
    build_step "$profile typed project fixture" "$cli" ide-task "$work" "$studio" LAXIS test-file tests/profile.lxs "$profile" >"$log"
    build_expect_diagnostic "$log" 'profile parity passed'
    if grep -Fq 'Mixed bytecode' "$log"; then
        build_fail "$profile project test unexpectedly selected mixed execution"
    fi
done
cat > "$work/compact.lxs" <<'LISP'
(def fixture-program (bytecode-compile-via-ir '(defn compact-scale ((x :i64)) :i64 (* x 2))))
(assert-equal true (car fixture-program))
(assert-equal false (car (bytecode-compile-via-ir '(defn unsupported-div ((x :i64)) :i64 (/ x 2)))))
(assert-equal false (car (bytecode-compile-via-ir '(defn unsupported-rem ((x :i64)) :i64 (% x 2)))))
(assert-equal 3 (/ 9 3))
(assert-equal 1 (% 10 3))
(def compact-scale (bytecode-vm-link fixture-program))
(assert-equal 42 (compact-scale 21))
(assert-equal -6 (compact-scale -3))
(def countdown (bytecode-vm-link
    '(true ((n :i64)) :i64
        ((while ((argument 0) (push 0) (binary >))
                ((argument 0) (push 1) (binary -) (store-argument 0)))
         (argument 0)))))
(assert-equal 0 (countdown 1000))
(print "explicit compact VM passed")
LISP
"$(dirname "$cli")/lisp_compact_vm_tests" lib/sequence.lxs lib/bytecode.lxs "$work/compact.lxs" >"$work/compact.log"
build_expect_diagnostic "$work/compact.log" 'explicit compact VM passed'
cat > "$project/tests/trace-failure.lxs" <<'LISP'
(defn project-trace-leaf () (/ 1 0))
(defn project-trace-parent () (project-trace-leaf))
(project-trace-parent)
LISP
status=0
"$cli" ide-task "$work" "$studio" LAXIS test-file tests/trace-failure.lxs Debug >"$work/trace.log" 2>&1 || status=$?
if [[ "$status" != 1 ]]; then
    printf 'FAIL: intentional source failure returned exit %s instead of 1\n' "$status" >&2
    cat "$work/trace.log" >&2
    exit 1
fi
build_expect_diagnostic "$work/trace.log" ':division-by-zero: division by zero'
build_expect_diagnostic "$work/trace.log" 'projects/LAXIS/tests/trace-failure.lxs:1:'
build_expect_diagnostic "$work/trace.log" 'at project-trace-parent'
rm "$project/tests/trace-failure.lxs"
printf '%s\n' 'PASS: project task preserves the failing source file and Lisp call trace'
mv "$project/LAXIS.lxp" "$project/project.saved"
if "$cli" ide-task "$work" "$studio" LAXIS build '' Debug >"$work/rejection.log" 2>&1; then
    printf '%s\n' 'FAIL: missing project manifest accepted' >&2
    exit 1
fi
if ! grep -Eq 'project does not exist|Manifest not found|Missing manifest' "$work/rejection.log"; then
    printf '%s\n' 'FAIL: missing project manifest rejected for an unexpected reason' >&2
    cat "$work/rejection.log" >&2
    exit 1
fi
printf '%s\n' 'PASS: project without a manifest correctly rejected'
mv "$project/project.saved" "$project/LAXIS.lxp"
printf '%s\n' 'PASS: mandatory LAXIS project manifest and both build/test profiles'
