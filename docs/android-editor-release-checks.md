# Android editor release checks

A build, JNI/ARM64 test or JVM gesture test cannot prove that Android opens a keyboard, keeps a floating selection toolbar alive, delivers multi-touch events, or keeps buttons out of the system navigation bar. Check the actual **signed candidate**. Record its build identifier and SHA-256, Android/API version, device model, navigation mode, orientation, keyboard, and a separate **PASS / FAIL / NOT RUN** for each case.

## Phone check, without debugging

Install the signed candidate over Studio with the original signing key. Do not uninstall or clear data. Use a disposable project or scratch file, never a file you need. On a portrait handset, test both a normal `.lxs` file and an editable descriptor `.lxd` (the earlier loss of selection and keyboard focus occurred in a descriptor). Use this first line in each:

```text
; tapmarker selectiontarget afterword
```

| Check | Action | Pass condition |
| --- | --- | --- |
| Keyboard and editing | Start with the keyboard hidden. Tap inside `tapmarker`, type one letter using the visible keyboard, wait a second, then dismiss the keyboard. | The Android keyboard opens from the tap. The caret remains active and the letter is inserted at that caret once. Without typing elsewhere, the source retains the change after keyboard dismissal. |
| Selection toolbar | Long-press `selectiontarget`, first with the keyboard hidden and then with it visible. Wait two seconds without touching the screen each time. Try Copy from Android's floating toolbar, including **More** if needed, and confirm the copied word in another scratch location. | Highlight, handles and toolbar stay until you act. Copy produces exactly the selected word. On a project `.lxs`, Studio actions may appear in **More**; a descriptor keeps its normal Android actions and doesn't need source refactors. |
| Two-finger zoom | With the keyboard closed, spread two fingers inside the code area, then pinch them together. Afterwards, tap to type and long-press again. | Text clearly grows then shrinks; nothing is inserted or removed. Single-finger tap and long-press still work. |
| Bottom row and system navigation | Use **3-button navigation** first, then **Gesture navigation** (Android Settings). With the keyboard closed and Studio in its compact portrait layout, inspect the bottom row, then tap **Tools** and return through **Editor**. | The whole row and text are visible above the OS buttons or gesture area. Both targets open their actual Studio screen; neither triggers an Android navigation action. Repeat immediately after hiding the keyboard. |

Repeat with a real vendor keyboard on the phone that exhibited the bug. On modern releases, include an Android 15/API 35 or newer phone to exercise edge-to-edge. If possible, also check an Android 12–14 device and landscape; wider layouts can show a side rail instead of a bottom row, so do not mark the portrait row passed from that layout. For a failure, note the first differing step and save a brief recording of the scratch file only, with the system navigation area visible.

## Repeatable instrumentation on a disposable Android instance

Use an **ARM64-capable**, API 30+ emulator or a dedicated **USB-connected** test handset with a compact portrait display. For the edge-to-edge regression, run at least one API 35+ row. No wireless debugging, no production workspace, and no user credentials needed.

The separate instrumentation APK uses Android input dispatch for the tap, long press, and two-pointer gestures. It verifies real IME window insets and presses the visible key of a disposable Android Input Method Service. That key goes through Android's actual `InputConnection`; the harness does not call `setText` or invoke Studio's keyboard-opening method. It checks the floating Copy action through Android accessibility, actual editor glyph size, navigation-inset geometry, and successful taps on **Tools** and **Editor**. Reflection is only used to open a uniquely named fixture and observe the installed candidate's view. The probe does not modify the shipping APK, add a backdoor, or require extra production permissions.

1. Choose a disposable device or emulator and manually set its initial navigation mode under system Settings. Disable emulator hardware-keyboard suppression if it keeps the software keyboard hidden. Use a clean Studio configuration with the default compact layout.
2. Build the harness using Android Platform 35, Build Tools 35.0.0, JDK, and Python 3:

   ```bash
   export ANDROID_SDK_ROOT=/path/to/android/sdk
   tests/android-release/build.sh editor-release-harness-unsigned.apk
   "$ANDROID_SDK_ROOT/build-tools/35.0.0/apksigner" sign \
     --ks /path/to/disposable-test-signing-key.jks \
     --out editor-release-harness-signed.apk editor-release-harness-unsigned.apk
   ```

   The candidate and probe must be signed with the **same certificate** so Android can instrument the candidate. A temporary signing key is fine on a clean disposable instance; sign a copy of the exact candidate with it. Never send anyone a private signing key. Do not substitute an instrumented or otherwise rebuilt app for the release artifact.
3. Install the exact signed candidate on that disposable instance, then run the test for the navigation mode actually selected:

   ```bash
   "$ANDROID_SDK_ROOT/platform-tools/adb" -s "$SERIAL" install -r candidate-signed.apk
   tests/android-release/run.sh --disposable "$SERIAL" three-button \
     candidate-signed.apk editor-release-harness-signed.apk lxs
   tests/android-release/run.sh --disposable "$SERIAL" three-button \
     candidate-signed.apk editor-release-harness-signed.apk lxd
   ```

   Change Android Settings to **Gesture navigation**, then repeat both commands with `gesture`. The runner checks the signed bytes installed on the device, stages only the harness, changes the default keyboard temporarily, and restores the original on exit. A vendor system that does not expose its navigation mode or floating toolbar to Android instrumentation still needs the manual check above. The probe is not a substitute for checking the vendor keyboard; it tests Android's connection and Studio's behavior with a known IME.

### No-device qualification

`tests/android-release/test-runner.sh` exercises the runner's fail-closed checks using stubs; it does not pretend to be Android. If only those tests or harness compilation succeeded, record them as such and mark the Android gesture/IME/selection/insets rows **NOT RUN**.
