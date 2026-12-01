# Native Lisp v0.15 — Persistent terminal, native CLI and focus-aware panels

## Build and install

In Termux, extract the full archive, then run:

```sh
cd ~
unzip ~/storage/downloads/native-lisp-v15.zip
cd native-lisp-v15
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v15-debug.apk
```

Install as an update (version code 19) using the existing signing key. Keep the v0.6 directory containing the original key. The APK includes the Native Lisp CLI in its ARM64 native-library directory as an executable named `libnativelisp_cli.so`, not a JNI library. The builder compiles and tests it, packages its native dependencies, and signs the result. Physical Android loading and execution of this executable remain unverified on the host. A `lisp` shell function invokes the extracted executable without copying it into the writable app home. Its standard-library source is already seeded in the workspace.

## Terminal

Open Terminal from the output tabs or More > Terminal panel. A persistent shell is retained for each session for the lifetime of the IDE activity. The working directory, variables, exported environment and functions survive separate commands. `New`, `Next`, `History`, `Stop` and `More` manage the sessions; More offers Refresh, Reset, Close and Clear. A project may have its own selected session. The assistant's `run_terminal` tool uses the same selected persistent shell and transcript when shell access is enabled. Commands are serialized per session; simultaneous calls return busy. A timeout, explicit exit, Stop or Reset restarts the shell and loses its environment and current directory. Child processes may survive Stop. History and transcripts are in memory, not persisted across app restarts. Output is bounded; commands have a maximum 30-second execution window. Interactive stdin, PTY, terminal escape rendering, full-screen programs, job control, package manager, tab completion and signal-based Ctrl+C remain pending.

Examples (each line may be entered separately):

```sh
pwd
cd ..
pwd
ls -la
export EXAMPLE=hello
printf '%s\n' "$EXAMPLE"
lisp eval '(+ 20 22)'
lisp run /absolute/path/to/main.lisp
```

Use `command -v python3`, `command -v node` or `command -v clang` to see whether other runtimes are accessible to the IDE. Android's system shell is available; Python, Node and Termux packages are not bundled. Scripts must have an accessible interpreter. Android storage and executable-file restrictions still apply. The native CLI is a separate process, not the IDE's graphical or JNI HTTP runtime; it can execute ordinary Lisp scripts and emit ARM64 assembly, but graphical windows and Android-specific HTTP primitives are not exposed through it. The CLI shell function is local to the persistent shell (not inherited by arbitrary child shells).

## Focus and layout

Selecting Terminal expands its existing vertical weighted panel to at least approximately 70% of remaining weighted vertical space, without changing the saved layout descriptor. The editor remains visible. Tapping outside the panel restores the configured weight and dispatches the original tap to the target control; tapping the terminal again expands it. The terminal draft is kept while observer updates refresh the model, and the adapter attempts to restore the focused editor or input. This behavior applies to layouts with a shared vertical weighted terminal container; separately positioned or fixed-size controls retain their explicit layout. Android touch and keyboard behavior needs physical-device validation.

## Live device acceptance

The optional `bash scripts/build-graphics-apk.sh --device-test` gate retains the sequential v0.14.2 filesystem and live API diagnostics. In the installed app, connect to ChatGPT, select a model, grant All Files Access and select Access > Test terminal + ChatGPT API. The new report must additionally include `PERSISTENT SHELL PASS` and `LISP CLI PASS`. This tests separate directory/environment commands and the actual APK CLI before the two filesystem lifecycle tests and authenticated API round trip. It does not test the physical focus layout. Manual layout acceptance: select Terminal, verify it grows; type an unsent command, tap the editor, verify it contracts and the editor receives focus; tap Terminal again, verify the draft is retained; switch output tabs and back.

## Host verification and limitations

See the accompanying host report. The host ran actual persistent shell and CLI tests and Lisp model tests. Java syntax was parsed, but Android SDK type checking, native executable packaging on Android, physical focus gestures and the live account API diagnostic remain unverified. No APK is supplied in this source archive; build it on the Android device with the script above. Historical documentation is retained in README-v14.2.md and earlier files.
