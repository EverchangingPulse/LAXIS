#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${JAVA_HOME:=$(dirname "$(dirname "$(realpath "$(command -v javac)")")")}" 
BUILD=${1:-build-mobile-host}
[[ -f "$BUILD/liblisp_core.a" ]] || { echo 'Build the mobile CMake target first.'; exit 2; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
clang++ -std=c++20 -shared -fPIC -Isrc -I"$JAVA_HOME/include" -I"$JAVA_HOME/include/linux" android/app/src/main/cpp/ide_bridge.cpp "$BUILD/liblisp_core.a" -pthread -o "$work/liblisp_studio_ide.so"
javac -d "$work" tests/ide-jni/org/nativelisp/studio/StudioActivity.java android/app/src/main/java/org/nativelisp/studio/NetworkTransport.java
java -Djava.library.path="$work" -cp "$work" org.nativelisp.studio.StudioActivity "$PWD/android/app/src/main/assets/studio.lisp"
