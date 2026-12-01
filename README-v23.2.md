# Native Lisp Studio 0.23.2 — agent reliability update

Apply this incremental update to the existing v0.23.1 source directory. Build with `bash scripts/build-graphics-apk.sh`, then install `~/storage/downloads/native-lisp-studio-v232-debug.apk` with the original signing key. Package org.nativelisp.studio is unchanged; APK version code 34. Do not uninstall or clear app data.

## Changes

- Allow a full 60 tool calls, including a final model response after the 60th call, rather than failing before the 25th response.
- Distinguish Lisp agent errors and tool/context limits from network, TLS and socket timeouts.
- Retain an in-memory, bounded, project/access-scoped record of tool arguments and returned outcomes when an inference fails. A subsequent user request includes the checkpoint. A started call with unknown outcome is explicitly marked. No automatic replay of requests or file edits.
- Publish the terminal chat event after releasing the running flag, avoiding an early re-send race.
- A user-started request attempts to promote a same-process Android dataSync foreground service, with a low-priority notification and a bounded (one-hour) partial wake lock. The service ends with the request or on Activity destruction. Android 15+ dataSync time limits are handled. Socket idle read timeout increases to five minutes. These measures are not a guarantee of uninterrupted networking.
- The service protects the existing worker while the Activity is stopped but alive. It does not move the agent into a lifecycle-independent service. Force-stop, task removal, process death, Activity destruction, Android/OEM limits and genuine network interruption can still end a request. The checkpoint is in memory only, not a durable restart journal. The user must explicitly continue after a failure.
- No changes to the adaptive layout definitions or the installed workspace. The v0.23.1 layout migration marker is retained.

## Validation

Host C++ CLI rebuilt. Assistant tests passed in source and compiled-library modes, including 24 and 60 tool calls. Seven Java checkpoint checks passed. Manifest declarations and shell syntax checked. Actual Android SDK compilation, foreground service promotion, notification behavior, APK signing/installation and live API behavior have not been tested here. A full Android build will compile the changed Java against the Android SDK and run the included regression tests.
