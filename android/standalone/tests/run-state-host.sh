#!/usr/bin/env bash
# Runs only the plain-Java state transaction tests, not Android rendering/JNI.
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
if [[ -n ${JAVA_HOME:-} ]]; then export PATH="$JAVA_HOME/bin:$PATH"; fi
classes=$(mktemp -d)
trap 'rm -rf -- "$classes"' EXIT
base=org/nativelisp/app
javac --release 8 -d "$classes" "$here/../src/main/java/$base/StandaloneStateStore.java" \
    "$here/$base/StandaloneStateStoreTest.java"
java -classpath "$classes" org.nativelisp.app.StandaloneStateStoreTest
