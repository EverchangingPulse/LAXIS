#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
keytool -genkeypair -alias fixture -keyalg RSA -keysize 2048 -validity 365 -dname 'CN=127.0.0.1' -ext 'SAN=IP:127.0.0.1' -storetype PKCS12 -keystore "$work/server.p12" -storepass testpass -keypass testpass >/dev/null 2>&1
javac -d "$work" android/app/src/main/java/org/nativelisp/studio/NetworkTransport.java tests/network-java/org/nativelisp/studio/NetworkTest.java
java -cp "$work" org.nativelisp.studio.NetworkTest "$work/server.p12"
