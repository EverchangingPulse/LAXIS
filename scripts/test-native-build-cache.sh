#!/usr/bin/env bash
set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/native-build-cache.sh"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
project="$work/project"
build="$work/build"
mkdir -p "$project/src" "$project/lib" "$project/android/app/src/main/cpp"
cat > "$project/CMakeLists.txt" <<'CMAKE'
cmake_minimum_required(VERSION 3.16)
project(native_cache_fixture LANGUAGES CXX)
add_library(lisp_studio STATIC src/value.cpp)
add_executable(lisp src/main.cpp)
target_link_libraries(lisp PRIVATE lisp_studio)
CMAKE
printf 'int value() { return 1; }\n' > "$project/src/value.cpp"
printf 'int value(); int main() { return value(); }\n' > "$project/src/main.cpp"
cmake -S "$project" -B "$build" -G Ninja -DCMAKE_CXX_COMPILER=clang++ >/dev/null
build_native_targets "$project" "$build" 2 > "$work/first"
grep -Fq 'forcing a clean native rebuild' "$work/first"
status=0; "$build/lisp" || status=$?
[[ $status == 1 ]]
printf 'PASS initial clean build\n'
build_native_targets "$project" "$build" 2 > "$work/reuse"
grep -Fq 'fingerprint unchanged' "$work/reuse"
grep -Fq 'no work to do' "$work/reuse"
printf 'PASS unchanged source reuses objects\n'
printf 'int value() { return 2; }\n' > "$project/src/value.cpp"
touch -t 200001010000 "$project/src/value.cpp"
cmake --build "$build" --target lisp_studio lisp > "$work/stale"
status=0; "$build/lisp" || status=$?
[[ $status == 1 ]]
printf 'PASS ordinary Ninja reuses stale object with older source timestamp\n'
build_native_targets "$project" "$build" 2 > "$work/changed"
grep -Fq 'forcing a clean native rebuild' "$work/changed"
status=0; "$build/lisp" || status=$?
[[ $status == 2 ]]
printf 'PASS changed source with old timestamp forces recompile\n'
printf 'invalid C++\n' > "$project/src/value.cpp"
if build_native_targets "$project" "$build" 2 > "$work/failed" 2>&1; then
    printf 'FAIL invalid source unexpectedly built\n' >&2
    exit 1
fi
[[ ! -e "$build/.native-inputs.sha256" ]]
printf 'PASS failed clean build does not publish cache stamp\n'
printf 'int value() { return 3; }\n' > "$project/src/value.cpp"
build_native_targets "$project" "$build" 2 > "$work/repaired"
grep -Fq 'forcing a clean native rebuild' "$work/repaired"
status=0; "$build/lisp" || status=$?
[[ $status == 3 ]]
printf 'PASS repair after failed build\n'
