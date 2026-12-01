#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${JAVA_HOME:?Set JAVA_HOME to your Linux JDK directory}"
cmake -S . -B build-mobile-host -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++ -DLISP_MOBILE_WINDOW=ON -DLISP_ENABLE_PNG=OFF
cmake --build build-mobile-host
ctest --test-dir build-mobile-host --output-on-failure
clang++ -std=c++20 -shared -fPIC -Isrc -I"$JAVA_HOME/include" -I"$JAVA_HOME/include/linux" android/app/src/main/cpp/bridge.cpp build-mobile-host/liblisp_core.a -pthread -o build-mobile-host/liblisp_studio.so
javac -d build-mobile-host tests/jni/org/nativelisp/studio/MainActivity.java
java -Djava.library.path=build-mobile-host -cp build-mobile-host org.nativelisp.studio.MainActivity
