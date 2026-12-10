#!/usr/bin/env bash

native_build_signature() (
    set -Eeuo pipefail
    local project=$1 build_dir=$2
    cd "$project" || return 1
    printf '%s\n' 'native-build-cache-v2' &&
    command -v clang++ &&
    clang++ --version &&
    cmake --version &&
    sha256sum "$build_dir/CMakeCache.txt" &&
    find CMakeLists.txt src lib android/app/src/main/cpp compiler/laxis/standalone-runtime -type f -print0 | LC_ALL=C sort -z | xargs -0 sha256sum
)

build_native_targets() {
    local project=$1 build_dir=$2 jobs=$3
    local signature stamp="$build_dir/.native-inputs.sha256"
    local -a clean=()
    signature=$(native_build_signature "$project" "$build_dir" | sha256sum) || return 1
    signature=${signature%% *}
    if [[ ! -f "$stamp" ]] || [[ $(cat "$stamp") != "$signature" ]]; then
        echo 'Native build inputs changed or have not been verified; forcing a clean native rebuild.'
        clean=(--clean-first)
        rm -f -- "$stamp"
    else
        echo 'Native build input fingerprint unchanged; reusing valid native objects.'
    fi
    cmake --build "$build_dir" "${clean[@]}" --target lisp_studio laxis_editor lisp --parallel "$jobs" || return $?
    printf '%s\n' "$signature" > "$stamp.tmp"
    mv -f -- "$stamp.tmp" "$stamp"
}
