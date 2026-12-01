# LAXIS Studio — historical v0.11 Android application

The Android launcher opens `StudioActivity`, which interprets the bundled `assets/studio.lisp` workspace definition. `MainActivity` is retained as a native graphics bridge; the separate local graphical test activity remains accessible from Termux. See the parent README for the verified host tests, on-device acceptance checks, and limitations.

## Build on the phone

From the extracted v0.11 project, run `bash scripts/build-graphics-apk.sh`. The script reuses the established Termux tools, official SDK cache and signing key from v0.6. Install `~/storage/downloads/native-lisp-studio-v10-debug.apk`. Do not delete the original signing key. The APK includes the Lisp application source in its assets.

## Alternative desktop build

Android Studio / Gradle project, compile SDK 35, NDK 27.2.12479018, CMake 3.22.1, Gradle 8.9, JDK 17. Provide Boost headers via `-PboostDir=/absolute/path/to/boost-release`, containing `boost/multiprecision/cpp_int.hpp`. Run `gradle -p android :app:assembleDebug`. The normal Gradle debug key may differ from the Termux key, so prefer the existing Termux builder to update an installed APK. The desktop and GitHub Actions build routes remain unverified.

The application needs no network service for normal IDE operation. The local graphical test runner uses authenticated loopback HTTP and needs the manifest Internet permission. Run only trusted source. Android rendering, installation and the new UI still require physical-device verification.

The installed v0.11 IDE can export a separately signed app or IDE clone without Termux. See the parent README for the Build panel workflow, signing-key limitations and acceptance tests. The initial bootstrap APK still needs the Termux builder or desktop toolchain.
