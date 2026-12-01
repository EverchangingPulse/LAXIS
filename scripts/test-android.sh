#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
report="$PWD/android-test-report.txt"
exec > >(tee "$report") 2>&1
trap 'status=$?; printf "\nTest runner exit status: %s\n" "$status"' EXIT
printf 'Native Lisp v0.23.4 test report\n'
date -u
uname -m
if command -v getprop >/dev/null; then
    printf 'Android version: '; getprop ro.build.version.release
    printf 'Android ABI: '; getprop ro.product.cpu.abi
fi
if ! command -v clang++ >/dev/null || ! command -v cmake >/dev/null || ! command -v ninja >/dev/null; then
    printf 'Missing build tools. In Termux run: pkg install clang cmake ninja\n'
    exit 2
fi
if [[ -n ${PREFIX:-} && ! -f "$PREFIX/include/boost/multiprecision/cpp_int.hpp" ]]; then
    echo "Missing Boost headers. Run: pkg install boost-headers"; exit 2
fi
clang++ --version
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++ -DLISP_MOBILE_WINDOW=ON -DLISP_ENABLE_PNG=OFF
cmake --build build
bash scripts/test-stdlib-seeds.sh ./build/lisp
./build/lisp run lib/assistant.lisp tests/assistant.lisp
bash scripts/test-meta.sh build/lisp
bash scripts/test-meta-extended.sh build/lisp
bash scripts/test-meta-advanced.sh build/lisp
if command -v javac >/dev/null && command -v java >/dev/null; then bash scripts/test-service-jni-host.sh build; bash scripts/test-adaptive-ui-host.sh; fi
if command -v javac >/dev/null && command -v java >/dev/null; then bash scripts/test-chat-auth-host.sh; bash scripts/test-chat-tools-host.sh "$PWD/build/lisp"; fi
if command -v git >/dev/null && command -v javac >/dev/null; then bash scripts/test-git-host.sh "$PWD/build/lisp"; fi
ctest --test-dir build --output-on-failure
./build/lisp_tests
./build/lisp_mobile_tests
./build/lisp_ide_tests android/app/src/main/assets/studio.lisp
./build/lisp run lib/math.lisp lib/sequence.lisp lib/linalg.lisp tests/stdlib.lisp
./build/lisp run lib/sequence.lisp lib/bytecode.lisp tests/bytecode.lisp
bash scripts/test-numeric-rejections.sh build/lisp
bash scripts/test-network.sh build/lisp
./build/lisp run examples/demo.lisp
./build/lisp run tests/memory-regression.lisp
./build/lisp run examples/object-timers.lisp
bash scripts/test-native.sh build/lisp
bash scripts/test-bootstrap-compiler.sh build/lisp
./build/lisp_benchmarks
if [[ ${1:-} == --graphics ]]; then bash scripts/test-graphics-apk.sh; fi
printf '\nReport saved to %s\n' "$report"
