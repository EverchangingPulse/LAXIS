# Native Lisp v0.14.2 — Automated shared-storage and live assistant diagnostics

This update preserves v0.14.1's Android shared-storage permission handling. It adds a sequential acceptance test for the actual IDE terminal executor and the live authenticated ChatGPT Responses tool-call path. The menu and event dispatch remain Native Lisp; filesystem and HTTP operations use the existing Java platform adapter.

## Build and test

In Termux:

```sh
cd ~
unzip ~/storage/downloads/native-lisp-v14.2.zip
cd native-lisp-v14.2
bash scripts/build-graphics-apk.sh --device-test
```

The builder runs the host/Termux filesystem and authentication-helper regression tests before compiling. It fails on a pre-build test failure. It then builds and signs the APK using the original debug key. `--device-test` enables a post-install report gate; the APK is already produced when the gate begins. Keep the v0.6 directory containing the signing key.

Install `native-lisp-studio-v14.2-debug.apk` from Downloads over the existing Studio application (version code 18). Do not uninstall. Open Studio, connect to ChatGPT, choose a model, and grant All Files Access via **Access… > Android shared storage…**. Select **Access… > Test terminal + ChatGPT API**. No prompt text needs to be entered. The explicit test command authorizes only the predetermined disposable filesystem operation, regardless of the normal assistant access mode. It does not enable unrestricted shell access.

The build gate waits for a new v0.14.2 diagnostic report in Downloads (default maximum 600 seconds, configurable through `IDE_DEVICE_TEST_TIMEOUT`). An older report is ignored. Exit code 0 requires all three pass markers, 1 indicates a fresh failing report, and 2 means no fresh report was received. This report is an acceptance-test record, not a cryptographic attestation. If storage is denied, the IDE displays the failure, but may be unable to save its report; the gate then times out rather than declaring success.

Without `--device-test`, the builder still runs the pre-build checks but does not wait for a live test. Run `bash scripts/test-ide-device.sh` separately before starting a new diagnostic if desired. A complete inherited language regression can be run with `bash scripts/test-android.sh`.

## Test sequence

1. Run the same shell executor used by the IDE Terminal, under the IDE's UID, with no network request. In the actual Android public Downloads directory, create a unique directory, verify it exists, create `test.txt`, write a random UUID string, read it, verify the exact bytes with `cmp`, display metadata, delete the file, verify deletion, remove the directory and verify deletion. Require all eleven ordered markers, an exact read-back, exit code zero and absence of the directory as independently checked by Java. Stop if this fails.
2. Use the already-connected account and selected model to submit a real streaming Responses API request. It must return exactly one `run_terminal` call with the prescribed command. Reject altered commands or extra calls; execute through the same normal tool dispatch as the assistant. Repeat the lifecycle in a second fresh directory. Send the actual tool output plus a fresh, locally generated receipt to the remote model. Require a completed response containing the read-back value and receipt. No model assertion alone can produce a passing result.
3. Display and save the report (`native-lisp-diagnostic-*.txt`) in Downloads. The two test directories are removed; the intentionally retained report is separate. Cleanup on ordinary shell failure is best effort, limited to the created test file and directory; there is no recursive deletion. A forced termination can leave a test directory, which must be reviewed manually. No existing files should be modified. The test sends only its generated command, random test values and diagnostic output to OpenAI, not project contents.

## Verification boundaries

Host Linux runs the real shared shell executor in temporary Downloads-like directories. It does not run under Android's application UID or validate Android scoped storage. The host checks exercise the terminal and tool-executor lifecycle, command validation, response receipt validation, failure detection, cleanup, report writing and the Lisp menu. Authentication helpers are tested offline. No live OpenAI credentials or Android app session are available on the host. Live authentication, actual API round trip, SDK compilation and device storage tests are pending until the APK is installed. See the accompanying host report for the exact results. Historical documentation is in README-v14.1.md and README-v14.md.
