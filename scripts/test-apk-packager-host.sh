#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
keytool -genkeypair -alias test -keyalg RSA -keysize 2048 -validity 365 -dname 'CN=Local APK Test' -storetype PKCS12 -keystore "$work/test.p12" -storepass testpass -keypass testpass >/dev/null 2>&1
javac -d "$work" android/app/src/main/java/org/nativelisp/studio/ApkPackager.java tests/apk-packager/org/nativelisp/studio/ApkPackagerTest.java
java -cp "$work" org.nativelisp.studio.ApkPackagerTest "$work"
python3 tests/apk-packager/verify_signature.py "$work/export.apk"
