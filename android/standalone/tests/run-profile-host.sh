#!/usr/bin/env bash
# Pure Java: this validates APK profile routing and state, not Android or ARM64.
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
if [[ -n ${JAVA_HOME:-} ]]; then export PATH="$JAVA_HOME/bin:$PATH"; fi
classes=$(mktemp -d)
trap 'rm -rf -- "$classes"' EXIT
base=org/nativelisp/app
javac --release 8 -d "$classes" "$here/../src/main/java/$base/StandaloneStateStore.java" \
    "$here/../src/main/java/$base/StandaloneProgramAssets.java" "$here/$base/StandaloneProgramAssetsTest.java"
java -classpath "$classes" org.nativelisp.app.StandaloneProgramAssetsTest
