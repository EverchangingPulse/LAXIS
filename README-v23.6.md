# Native Lisp Studio 0.23.6 — live IDE reload

Apply this cumulative source recovery over the installed v0.23.5 recovery baseline. Build and install the v0.23.6 APK once. Later Lisp IDE edits can be applied without a new APK, within the same running Activity.

## Edit and activate

The IDE creates `workspace/ide/studio-live.lisp` on first initialization. Open it using the **Open live IDE source** command. Save changes, then use **Apply live IDE source**. **Rollback live IDE** restores the previously activated source. The draft is not overwritten by rollback.

Optional additional Lisp files go under `ide/modules/`. Register their paths, including the `ide/` prefix, in `ide/live-modules.lisp`, e.g. `("ide/modules/editor-tools.lisp")`. The files are evaluated in manifest order after the main source. Apply again after saving changes. The activated combined snapshot, rather than a mutable draft or module list, is loaded at subsequent IDE startup and by headless IDE tasks. Checkpoints `ide/studio-active-v236.lisp` and `ide/studio-previous-v236.lisp` are managed by the reload mechanism; do not edit them directly. The candidate combined source limit is 1 MiB.

## Agent changes

Connect and select a model. Authorize the development/shell access mode before requesting an IDE edit. The agent can use `list_ide_files`, `read_ide_file`, `replace_ide_text`, `write_ide_file`, and `reload_ide` with operation `apply` or `rollback`. Tool scope is the IDE source folder, independent of the selected project. After a reload, the same request receives the actual activation result and can continue its tool loop. No reconnect, new chat, Activity restart, or sign-in is performed by reload.

The IDE and agent execution runtimes are distinct. The native host stages a fresh IDE runtime and swaps it only after candidate source evaluation, state restoration, a chat-delta smoke check, and initial view validation succeed. The Lisp layer owns the source manifest, snapshot schema, activation, previous-source checkpoint and rollback. Unsaved editor text, project, tabs, chat transcript, partial streamed reply, chat model/access, and existing user REPL/debug runtimes are preserved. The Android bridge queues the reload on its existing IDE worker and returns the result to the waiting agent worker after rendering. The existing connection object, authentication, and conversation context stay in memory. The existing bounded history policy remains unchanged. This is not a promise of recovery after Android kills the process or an unrelated network failure. The assistant service's currently running code is not replaced mid-request.

## Boundaries

A complete fresh Lisp IDE environment is loaded; this release does not implement a dependency-aware incremental hot compiler or automatic state-schema migration. Interpreted functions are defined again, and Lisp can invoke the existing compilation facilities for bytecode as required. C++ primitives, native compiler changes, Java/JNI bridge changes, permissions and APK resources still require a rebuild. The state contract must remain compatible. The isolated candidate check has a finite evaluation budget and blocks selected side effects; it is not a security sandbox or a guarantee against native crashes, memory exhaustion, all invalid platform views, or later logic errors. If candidate validation fails, the old IDE remains active. A valid but defective subsequent implementation may require rollback or restoring the previous checkpoint externally. Keep a backup of custom IDE files. The bundled source is the startup fallback when persisted source fails staging. The existing chat retention and Android lifecycle behavior are unchanged.

## Verification

The APK builder runs the native reload regression before the existing IDE integration tests. Host validation includes the separate JNI agent request test with mocked transport; no actual ChatGPT request or Android APK installation was performed in the host environment.
