# Native Lisp v0.9 — APK export and self-hosting foundations

The installed Native Lisp Studio APK can request a new, separately named and signed APK containing a Lisp application or a modified copy of the IDE. App source, IDE state and layouts, build policy, debug controls, profiler presentation and the bootstrap compiler are Native Lisp. The C++ runtime, parser, optimizing legacy compiler, and Java Android widget adapter, binary APK rewriting, ZIP handling and signing are not yet rewritten in Lisp. The exported app embeds the interpreter and uses the existing Android runtime template; this is not full AOT APK compilation or a self-hosted rebuild of the runtime.

## Build and install the v0.9 bootstrap APK

Keep the original `~/native-lisp-v06` signing key and SDK cache. With the existing Termux toolchain, Boost headers and Python installed:

```sh
cd ~
unzip ~/storage/downloads/native-lisp-v09.zip
cd native-lisp-v09
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v09-debug.apk
```

Install the update. The APK builder reuses the established signing key. If the Android SDK 35 resource table is incompatible with Termux AAPT2, it falls back to SDK 34. No prebuilt APK is provided; this build and the exported APK installation must be verified on your device. The tested host packager produces a valid v2 signing block for synthetic APK fixtures; that is not proof that Android accepts an exported application.

## Export a Lisp app entirely from the installed IDE

1. Open Native Lisp Studio from the Android launcher. The first launch seeds `apps/counter.lisp` and `ide/studio.lisp` in the workspace, preserving previously saved files.
2. Tap **Build** in the top navigation. The default entry is `apps/counter.lisp` and default package suffix is `myapp1`. To change the suffix, enter six lowercase letters/digits starting with a letter, then tap the field's submit arrow. The suffix `studio` is reserved for the original IDE.
3. Tap **Export APK**. A file picker appears after successful packaging. Save `myapp1.apk` in Downloads. The app creates and retains a signing key using Android Keystore. It never needs Termux, Gradle, a network connection or root for this export operation.
4. Open the saved file in Android Files and allow installation from that source if prompted. Launch **Native Lisp myapp1**. Test Increment and Reset: count changes from 0 to 1 and back to 0. No REPL is required.
5. For a structural/signature check using the already installed Termux tools, optionally run `bash scripts/verify-exported-apk.sh ~/storage/downloads/myapp1.apk` from the v0.9 project. Install/launch is the final acceptance test.

An application entry must define a `dispatch(event argument edited)` function returning `(list dark? root-widget)` (optionally with a third platform-action list). Widget descriptors have seven fields `(kind weight role text event argument children)`. The default counter demonstrates the contract. The build request performs reader validation and checks for a top-level `defn dispatch`; it does not prove that the entire entry will execute correctly. `src/` Lisp files are bundled alongside an app entry and restored into private app storage on first launch, where `(load "src/file.lisp")` accesses them. No automatic dependency discovery or arbitrary binary assets are supported yet.

## Export a modified IDE

Open `ide/studio.lisp` in the file explorer, edit the Lisp UI or application logic and save. In Build, tap **Build IDE clone**, choose a new six-character suffix such as `ide001`, then **Export APK**. Save and install `ide001.apk`. A clone includes all workspace Lisp files and the edited entry. The clone has a distinct package and its own private workspace. This rebuilds the Lisp application layer, not the C++ interpreter, Java adapter or native shared library.

Export updates from the same originating IDE installation to retain the same signing identity. Uninstalling or clearing the originating app may destroy its Keystore key; an APK created by a different installation will not be signed with that key. Do not lose the original Termux debug keystore either: it is separate from the new export key. The current package name cannot be overwritten by its own exporter. Export relies on a single installed ARM64 APK template, not an Android App Bundle or split APK. Exported APKs retain the existing graphics test activities and platform permissions from the template.

## Debugger and profiler

The Debug panel provides Start, Step, Continue, Stop, toggle breakpoint by 1-based top-level form number and toggle a variable-name watch. Start snapshots the current source, creates an isolated interpreter session and pauses before the first top-level expression. Continue runs until a breakpoint, completion or error; pressing it again resumes past the current breakpoint. Step evaluates one entire top-level expression. Watches read only a named global binding; arbitrary watch expressions are rejected. The Profile panel reports elapsed microseconds per evaluated form, including its runtime work and result formatting. This is not a sampling profiler. Stop prevents later stepping; it cannot interrupt a currently executing expression. There is no function-level stepping, local scope inspection, call stack, native debugging or asynchronous cancellation yet.

Try this program:

```lisp
(def watched 10)
(set watched (+ watched 5))
(+ watched 27)
```

Start, set breakpoint 2 and watch `watched`. Continue should pause before form 2 with value 10. Continue again should finish with value 15 and final result 42. Profile should report three form timings.

## Bootstrap compiler written in Native Lisp

`bootstrap-compile` and its lowering and assembly emission functions are authored in `android/app/src/main/assets/studio.lisp`, so they are also editable in `ide/studio.lisp`. Use **Lisp ASM** to compile one selected expression or one typed nonrecursive `defn`. Supported types are `i64` and `bool`; supported operators are `+`, `-`, `*`, `<`, `>`, `=` and `if`. It emits valid AArch64 assembly, accepts up to eight typed parameters, validates operand and return types, and handles all signed 64-bit constants. It emits a simple stack-based implementation rather than the optimized register allocation of the legacy compiler. No function calls, tail recursion, objects, lists or floating-point native compilation in this bootstrap backend. Use the existing **ASM** command for the previous optimized compiler, which remains in C++. Neither currently links arbitrary native APK code inside the IDE. `scripts/test-bootstrap-compiler.sh` extracts the actual Lisp compiler from the application source and compares its native results to interpreter results on ARM64, or cross-assembles on other architectures. It also checks invalid forms. This is the first compiler component authored in the language itself, not full self-hosting.

## Existing functionality and limitations

The v0.8 workspace remains: editor, line numbers, tabs, source persistence, basic highlighting/completion, file search, diagnostics, test discovery, local REPL, ARM64 output, preview, light/dark themes. Real shell terminal, Git client, full debugger, multiple projects, GPU rendering, full native compiler, asynchronous scheduler, generational GC and self-hosted runtime remain pending. The app uses private storage and runs without a server; only trusted source should be evaluated. Android sandbox isolation is not a per-program Lisp sandbox.

The independent graphical test activity remains accessible from Termux:

```sh
bash scripts/test-graphics-apk.sh
```

The five existing PixelCopy/synthetic-View-touch test cases are retained. The APK export and new IDE UI require on-device acceptance checks in addition to those regression tests.

## Host verification

Use `scripts/test-apk-packager-host.sh` (JDK, Python with `cryptography`) to test the Java APK primitive and independently verify RSA signature, v2 chunked digest, ZIP contents/alignment and tamper rejection with a synthetic fixture. `scripts/test-ide-jni-host.sh` and `scripts/test-graphics-fixtures-host.sh` exercise the JNI bridge on Linux. The accompanying host report records actual results. AndroidKeyStore signing, real binary manifest export, installation and the new UI are not host-verified.

## Runtime inherited from v0.7

## Language changes

- Proper and dotted lists use immutable shared cons cells, including read syntax, quoted code, `list`, and multiple values. `cons`, `car`, `cdr` are O(1); `eq?` tests pair identity, `=` compares structure. `list?`, `length`, `at` are linear in list length. Mutable destructive pair operations are not provided. `Value` is a tagged C++ variant (24 bytes on the tested host, not a fully packed tagged word). Pure immutable lists are shared between parallel branches; lists containing runtime objects are cloned.
- Cycle collector traces functions, lexical environments, object slots, generic methods and managed cons cells. External C++ references and live timer callbacks preserve reachable objects. Ordinary acyclic data is reference counted. The collector breaks unreachable mutable cycles. It is synchronous, not generational or concurrent, and cannot guarantee bounded pauses. The usual long list tail is destroyed iteratively; arbitrarily deeply nested head structures remain a stack-depth concern. `collect` still reports reclaimed scopes; `heap-objects` reports live object instances.
- Single inheritance with named slots and identity; generic functions dispatch across multiple arguments in left-to-right specificity order. Unspecified specializers match any value. Replacing a method with the same specializer tuple is supported. Slots are initialized positionally in inherited-first order, or to `unit` if no initializers are supplied. No multiple inheritance, CLOS method combination, `call-next-method`, class redefinition protocol or metaobject protocol yet. Parallel branches clone mutable objects and methods; returning mutable objects or functions across branches is rejected.
- Timers: `(after-ms delay callback)`, `(every-ms interval callback)`, `(cancel-timer handle)`, `(clock-ms)`, `(advance-time-ms duration)` and `(run-for-ms duration)`. Callbacks receive the scheduled logical time in milliseconds. Ties follow registration order. Virtual time is deterministic; wall-clock mode waits against a monotonic clock and catches up overdue callbacks. Callbacks run sequentially on the runtime owner thread, not in background, and return values are discarded. Advancement returns the count of callbacks. Nested advancement and timer operations inside isolated parallel branches are rejected. This is a soft-real-time foundation, not a deadline-guaranteed or frame-driven scheduler. Avoid long blocking wall-clock runs in the Android UI thread.
- Events: `(on-event 'name callback)`, `(emit-event 'name payload)`, `(off-event handle)`. Synchronous dispatch in registration order, returns list of callback values. Subscriptions added during emission run on subsequent emissions. Removed subscriptions are skipped. These are language events, not direct system input bindings; the graphical fixture bridges `window-poll` to an event.
- AArch64: typed constant folding including wraparound, constant conditional elimination, identity simplifications, immediate integer operations, reduced spills for small tail-call argument lists. The backend still supports only its previous typed arithmetic, comparison, conditional, and direct tail-call subset. General object and list compilation is pending.
- Graphical regression case `05-timed-object`: class, generic movement method, fixed virtual timestep, touch-triggered velocity reversal, and before/after pixel checks. It is not a continuous animation performance test. Existing four Android display cases are retained. Software rendering remains the primitive backend; no GPU-native primitive pipeline or complete IDE has been added in this release.

```lisp
(defclass Entity () (x))
(defclass Player (Entity) (velocity))
(defgeneric update (entity))
(defmethod update ((p Player))
    (set-slot p 'x (+ (slot p 'x) (slot p 'velocity))))
(def p (new Player 0 5))
(def timer (every-ms 10 (fn (t) (update p))))
(advance-time-ms 100)
(slot p 'x)
```

Expected final value: `50`. `cancel-timer` unregisters the timer. `examples/object-timers.lisp` provides a complete runnable example.

## Runtime verification boundaries

Host builds and tests validate the native implementation. ARM64 cross-assembly alone does not establish native execution. Rebuild and install the APK on the physical Android device to validate PixelCopy and View events. The graphics runner uses authenticated loopback communication and synthetic View touch, not system-level input injection. Android is not a hard-real-time OS. Big integers still require the `n` suffix or `bigint`; `i64` wraps.
