# Native Lisp v0.17 — reusable Lisp assistant services

This is an incremental self-hosting refactor of v0.16.1. It is not yet a fully Lisp-authored authentication or Android toolchain.

## What moved to Lisp

`lib/assistant.lisp` owns the ordinary assistant request builder, JSON object/array construction (string escaping is a supplied platform operation), tool schemas and permissions advertised to the model, development instructions, multi-round tool-call loop, tool call limits, result and diff event routing, and bounded conversational history. The same file is embedded as a trusted APK asset (`assets/docs/assistant.lisp`) and seeded as `src/lib/assistant.lisp` in the workspace so it can be read and reused. The trusted service uses its embedded copy, not a mutable project copy; otherwise editing the project could silently change the code executing privileged services.

`LispServices.java` and its JNI entry point in `ide_bridge.cpp` provide a generic callback bridge. A host runs a Lisp service function in an independent runtime and supplies a capability gateway. Arguments and results are data, not evaluated code. The bridge can also host non-chat services. Ordinary project programs do not inherit access to the IDE account, its shell, Git credentials or the privileged gateway.

### Reusable service interface

```
(load "src/lib/assistant.lisp")
(assistant-develop gateway model context history question shell-allowed storage-allowed)
```

`gateway` is a first-class function supplied by a service host. Its arguments are `(operation value)`. Return the following data:

| Operation | Input | Result |
| --- | --- | --- |
| `json-string` | text | JSON-escaped string including double quotes |
| `check` | empty string | true, or throw if cancelled |
| `response` | JSON request body | list of response rows |
| `tool` | list of name and JSON arguments | result text |
| `event` | list of event name and text | true |

A response row contains six text fields: raw JSON item, item type, message text, tool name, JSON tool arguments, tool call ID. The raw item is carried back to the API unmodified. `assistant-run` accepts a caller-defined developer policy and tool-schema JSON array; `assistant-develop` uses the standard development policy and schemas. Each returns a bounded list of JSON message strings for subsequent calls. See `tests/assistant.lisp` for a working mock gateway example.

The IDE passes its existing authenticated transport and authorized project tool implementations as the gateway. The model never receives OAuth credentials through this interface. The live account connection is not a generally available primitive of the ordinary project runtime in this release.

## Remaining platform code

`ChatGptConnection.java` is still required: OAuth registration, browser callback, PKCE/identity validation, Android Keystore credential storage, token refresh, model catalog, HTTPS/SSE transport, cancellation, local tool dispatch, and the separate live API diagnostic remain there. Its normal response/tool orchestration and schemas were removed and replaced with the Lisp service. It no longer depends on the concrete StudioActivity subclass: Git is injected as an operation. This also fixes the v0.16.1 `gitTask` Java compile error without a downcast.

`LispServices.java` is generic, but some Java tool adapters are still IDE-specific. Complete migration requires a generic authenticated HTTP/SSE capability, secure-storage/browser/crypto primitives, provider-specific OAuth logic in Lisp, and exposing the appropriate authorized service handles to new Lisp applications. The old connection class can only be removed once those pieces replace all its functions. Do not remove it from this version.

## Source and compiled library images

All eight reusable libraries have original editable `.lisp` source in `lib/` and portable pre-parsed `.nlir` images in `compiled/`. NLIR1 is a versioned, little-endian serialization of parsed Lisp forms, not machine code, JVM classes, or the typed stack bytecode used by mixed execution. The runtime still evaluates these forms. No performance gain has been measured. The APK builder regenerates images from source and puts them in `assets/compiled/`; the trusted assistant service consumes its matching image and falls back to original source if absent, stale or structurally invalid. The fingerprint detects source changes; it is not an authenticity check. Only trusted APK assets are used for privileged assistant execution. The other seven images are included for explicit CLI use; the ordinary interpreter and IDE do not automatically load them.

```
lisp compile-library lib/assistant.lisp compiled/assistant.nlir
lisp run-compiled lib/assistant.lisp compiled/assistant.nlir tests/assistant.lisp
bash scripts/compile-libraries.sh build/lisp
```

The original Lisp sources remain in the package, APK documentation assets and IDE workspace. Editing the workspace copy does not alter the privileged service used by the currently running IDE. The existing clone workflow does not rebuild the native runtime or replace its trusted assistant asset.

## Build and verification

```
cd ~/native-lisp-v17
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v17-debug.apk
```

The builder now type-checks Java against the actual Android SDK before compiling native targets, so a Java type error is reported early. Keep the original signing key and install as an update. The existing Git dependency requirements remain unchanged (see README-v16.1.md).

The new offline tests exercise the real Lisp assistant loop and the native JNI callback bridge with a mock model transport. They do not prove live account compatibility. After installing, run the existing terminal + live API diagnostic in the ChatGPT access menu, then a normal assistant request that edits a disposable project and runs its tests. The diagnostic remains separate from the new ordinary assistant loop.

See README-v16.1.md and the preceding release documentation for existing language, Git, IDE, layout and APK export features.
