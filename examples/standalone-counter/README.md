# Standalone LAXIS Counter

A minimal app with its own Android launcher, not a copy of LAXIS Studio.
The app requests no Android permissions. The model and view are LAXIS in
`src/counter.lxs`; `src/project-entry.lxs` is a comment-only entry, so the
same model is available to Studio's configured tests before startup.

The app host calls `(dispatch event argument state)` and passes back the
last committed state. The initial state is `nil`; this app stores one
nonnegative integer, and a tap sends the `"increment"` event. Returning
`(list next-state node)` keeps durable storage and Android rendering in the
host, with no files, network, or Android calls in the project source.

## Export two builds

1. Use a disposable workspace. Open this named project in Studio from the
   workspace's `projects/standalone-counter/` directory, with all files in
   their existing relative locations. Run its configured tests if desired.
2. With the included `app.lxd`, choose **File → Build standalone APK**.
   Export or sign the result as `counter-v1-signed.apk`. Its identifier is
   `org.example.laxiscounter`, version code `1`, version name `1.0.0`.
3. In the project's `app.lxd`, change only the payload's version fields to
   `(version "1.0.1")` and `(version-code 2)`. Keep the same app name and
   identifier. Export `counter-v2-signed.apk` using the **same signing
   key**. Do not uninstall v1 to install v2.

The example's checked-in descriptor is v1. Make these v2 changes in a
disposable copy, not a shared project.

## Check the builds without Android

```bash
lisp run examples/standalone-counter/src/counter.lxs \
  examples/standalone-counter/tests/counter-tests.lxs

export ANDROID_SDK_ROOT=/path/to/android/sdk
bash examples/standalone-counter/accept-android.sh --verify-only \
  ./counter-v1-signed.apk ./counter-v2-signed.apk
```

The source checks cover exact model/dispatch behavior. The APK check verifies
identity, version and certificate, the standalone activity and payload, and
the absence of inherited Studio permissions or components. Neither check
establishes that the app installs or keeps its state on Android.

The same acceptance script also recognizes the repository's separately signed
host smoke pair from `scripts/test-standalone-counter-apk.sh`: package
`org.example.laxiscountersmoke`, v1 `1.0.0`, and v2 `2.0.0`. Keep that
pair separate from this example's APKs; the package and key must match
within each pair.

## Check install, touch, restart and update

Use an **unlocked disposable local emulator or USB-connected test device**.
The script does not use or enable wireless debugging. It refuses to overwrite
an existing Counter install to establish a clean baseline.

```bash
bash examples/standalone-counter/accept-android.sh --disposable SERIAL \
  ./counter-v1-signed.apk ./counter-v2-signed.apk
```

It verifies that the exact v1 artifact is installed, taps the visible button
twice, and checks `Count: 0 → 1 → 2`. It force-stops and relaunches the
app, expecting `Count: 2`, then upgrades in place and rechecks the exact
installed v2 bytes. The updated app must still show `Count: 2`, increment to
`Count: 3`, and retain `3` after another force-stop and relaunch.
No apps or app data are removed.

For the same check by hand, install v1 from Android's file manager, tap
**Increment** twice, use **App info → Force stop**, and reopen. Then install
v2 over it, reopen, tap once, and repeat **Force stop**. Do not use
**Clear storage** or uninstall between builds.
