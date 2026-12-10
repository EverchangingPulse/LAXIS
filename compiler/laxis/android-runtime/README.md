# ARM64 Android runtime boundary

The Android Gradle/CMake entry point no longer enters the historical
`lisp_core` build. The separate Termux builder is disconnected too. The
historical sources remain available to offline and desktop reference work.
An Android build deliberately fails until this directory supplies a
complete native target definition. Neither an empty library nor the old
C++ runtime is a substitute.

The replacement target file will expose:

- `lisp_studio` → `liblisp_studio.so`: JNI transport, compiled Studio
  image authentication/activation, runtime, events, and graphics.
- `lisp` → `libnativelisp_cli.so`: executable for Terminal, build, update
  and other CLI consumers.
- `laxis_app` → `liblaxis_app.so`: exported application runtime, not
  the legacy standalone launcher.

Keep C++ inputs and runtimes out of these targets, including transitive
static inputs. Generated LAXIS machine code and small ABI or system-call
adapters are the native components. Java only launches the core, calls
Android APIs, and transports data. Each target must be supplied by the
replacement; changing a library name is not a cutover.

Wire the components before the first full APK build. Final acceptance must
inspect source inputs, link maps and the packaged native files, then
exercise cold startup, an edit/event, CLI operations and an exported app
with the old runtime unavailable.

`components.cmake` defines the first linkable replacement component.
`laxis_android_collect_image_spans` projects verified binary framing into
a bounded caller-owned record buffer, without C++ or platform I/O. It
does not authenticate the image against source or start the runtime.
