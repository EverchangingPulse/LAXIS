# Native Lisp Studio 0.23.9-preview (41)

Cumulative upgrade from 0.23.8: native device capability discovery and Android
hardware/platform operations. Earlier Unicode, attachments, model routing,
agent graph, personalized commands, task budgets and live IDE reload are retained.

## Use

Settings > Device capabilities / permissions > Grant / revoke device permissions.
All hardware access categories start disabled. Only enable categories for scripts
that you trust; Android runtime permission and per-session/device consent remain
required where applicable. Access is app-wide for the interactive Studio Lisp
runtime, not per-agent or per-project. No hardware access is automatically provided
to ChatGPT or uploaded. The standalone CLI exposes only the native clock.

```lisp
(device-capabilities)
(load "src/lib/device.lisp")
(device-capability-status "accelerometer")
(if (device-available? "accelerometer") (device-accelerometer) nil)
```

See `android/app/src/main/assets/docs/device-guide.txt` (also accessible through
the agent documentation catalog) for all operations, exact parameters, results,
permissions, units, limits and current restrictions. `lib/device.lisp` provides
higher-level convenience functions; the native runtime only registers discovery
and dispatch and the generic clock. Device access is blocked during isolated
execution, macro expansion and live-reload validation. The Android bridge checks
both user-enabled capabilities and OS permissions before invoking system APIs.

Two Android-specific classes are required: DevicePlatform for Android system
services, hardware and permission dialogs; ScreenCaptureService for the mandatory
foreground MediaProjection recording lifecycle. No model or IDE application logic
is moved out of Lisp. The device menu and wrappers are Lisp, the portable runtime
foundation is C++, and the Android classes provide the system-specific bridge.

Scope: sensors, cached/fresh GPS/network fixes, front/back camera snapshots, torch,
Studio screenshots, Wi-Fi state/cached scans, paired classic Bluetooth RFCOMM,
USB host bulk/control/interrupt, vibration, notifications, clock/time zone,
battery/thermal severity, audio/video playback, consent-based video-only screen
recording, Android casting settings, and preview-local synthetic events. Full-device
still screenshots, global input injection, BLE GATT, arbitrary Wi-Fi configuration,
custom casting protocol, USB isochronous/accessory mode, continuous subscriptions
and raw CPU temperature are not implemented. Hardware varies by device.

## Build and migration

Extract the cumulative archive over the existing project source directory, then
verify `sha256sum -c release-v239.sha256` and run `bash scripts/build-graphics-apk.sh`.
The script verifies source fingerprints to invalidate stale native build objects.
It checks all Java application sources against the Android SDK before native
compilation, runs native device primitive tests and the prior IDE regression gates.
Expected APK: `native-lisp-studio-v239-debug.apk`, version 0.23.9-preview (41).
Install over the existing app. Do not clear application data. Previous editable live IDE source is preserved as
`ide/studio-live-before-v239.lisp` (or a numbered backup if it already exists),
and customizations may need manual merging. Exact previous stock layouts are
upgraded; custom layouts are preserved. User projects and chat data are not
included in this release archive.

Host verification is not a substitute for Android compilation or hardware testing.
See `host-test-report-v23.9.txt` for the actual test results and exclusions.
