#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${JAVA_HOME:=$(dirname "$(dirname "$(realpath "$(command -v javac)")")")}" 
BUILD=${1:-build}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
includes=(-I"$JAVA_HOME/include")
if [[ -d "$JAVA_HOME/include/linux" ]]; then includes+=(-I"$JAVA_HOME/include/linux"); fi
clang++ -std=c++20 -shared -fPIC -Isrc "${includes[@]}" android/app/src/main/cpp/ide_bridge.cpp "$BUILD/liblisp_core.a" -pthread -o "$work/liblisp_studio_ide.so"
javac -d "$work" tests/service-jni/org/nativelisp/studio/LispServices.java tests/ide-jni/org/nativelisp/studio/StudioActivity.java android/app/src/main/java/org/nativelisp/studio/NetworkTransport.java
"$BUILD/lisp" compile-library "$PWD/lib/assistant.lisp" "$work/assistant.nlir"
java -Djava.library.path="$work" -cp "$work" org.nativelisp.studio.LispServices "$PWD/lib/assistant.lisp" "$work/assistant.nlir" "$PWD/android/app/src/main/assets/studio.lisp"
