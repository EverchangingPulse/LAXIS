# C++ and Java boundaries in LAXIS Studio

## Verify the linked Android Studio library

Android's CMake project can link the actual Studio JNI library before the
remaining release targets are ready. The host bootstrap runs the LAXIS
compiler during the build; it is not linked into Studio.

```sh
cmake -S android/app/src/main/cpp -B /tmp/laxis-studio-jni -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 \
  -DLAXIS_VERIFY_STUDIO_JNI=ON -DLAXIS_STUDIO_BOOTSTRAP="/absolute/path/to/host-bootstrap"
cmake --build /tmp/laxis-studio-jni --target lisp_studio
```

This checks the ARM64 shared-library link, not APK installation or a real
Android activity. Verification mode does not provide the release executable
or standalone app launcher, and the normal configuration still requires
both. The inventory and milestones below are historical.

The [per-file inventory](android-cpp-usage.tsv) covers 322 C++ sources, headers
and generated-header templates at baseline 288e7c8. It follows Ninja target
dependencies and runs the compiler preprocessor with the configured flags,
rather than treating a reference as a runtime call.

| Configured Android target | Stock | AOT enabled | Use |
|---|---:|---:|---|
| Studio JNI | 63 | 96 | Studio Activity; default Gradle native target |
| Bundled CLI | 61 | 74 | Termux APK script packages this executable as a shared library |
| Exported app | 64 | 77 | Library supplied to the standalone APK template builder |
| Unique across these targets | 68 | 98 | Translation units, transitive headers and header templates |

Of the 224 files outside both Android graphs, 39 have observed host CMake
targets. Nine more have references in other scanned build files or docs
without a confirmed target. The remaining 176 are outside these observations,
mostly test fixtures. Lack of evidence is not proof of dead code. Configured
dependencies include code the linker can strip. No APK was built for this audit.

## Replacement order

1. **Studio JNI and IDE host:** Replace startup, widget-model generation,
   request/response encoding and event handlers in compiled LAXIS, keeping
   existing views and event names. Test startup, rendering and actual input
   before changing the default route.
2. **Language and runtime:** Replace the active capabilities of lisp_core
   (evaluation, native activation, conditions, bytecode, heap, objects and
   more). Verify Console, interpreted and compiled execution, debugging,
   editor tools, Git and project builds. A compiled image calling into C++
   is not a replacement.
3. **CLI and standalone exports:** Replace active launchers and their runtime
   without dropping create/run/build/export/sign behavior. Verify standalone
   apps separately.
4. **Packaging:** Inspect native imports of the actual package and verify
   functional paths on Android. Do not ship the old build as the replacement.
   Leave test-only, offline bootstrap and unused C++ files alone.

Current replacement evidence: the standalone compiled LAXIS reader, layout
selector, viewport routing and JSON **string** encoder pass ARM64/Bionic
fixtures. The encoder matches the existing escaping for every byte and fails
on insufficient capacity. The current Android app still uses C++ for the
complete response, startup and event path. No C++-free Android cold launch,
first render or tap has been verified.

## Java boundary

Keep Java for Android lifecycle/component entry points, manifest integration,
drawing platform widgets from LAXIS data, permissions, file pickers and
forwarding platform input/results. Do not shift IDE or runtime policy into it.

Existing Java areas to split include StudioUpgrade workflow,
StandaloneApkPackager assembly and validation, GitRuntime command validation,
and policy in RefactorFileTransaction and LocalHistoryStore. Keep Android,
crypto-provider, OS and UI operations as adapters; move their workflow and
validation rules to compiled LAXIS. These are migration targets, not claims
that those classes can already be removed.

## Reproduce

Configure Android twice with Ninja and CMAKE_EXPORT_COMPILE_COMMANDS=ON;
use the ARM64 Android toolchain, and set LAXIS_PORT_SOURCE_DIR to compiler/laxis
only for the AOT build. Configure a third build at the repository root for
the host with AOT enabled. Set BOOST_INCLUDE_DIR to the Boost header directory.
Run:

    python3 scripts/audit-cpp-usage.py --android STOCK_BUILD \
      --android-aot AOT_BUILD --host HOST_BUILD --ninja /path/to/ninja

For source-unit accounting, the configured stock Studio JNI target compiles
27 C++ sources and the AOT Studio JNI target compiles 29. The union across
both modes and all three Android targets is 31 C++ translation units plus 67
included headers/templates. These counts describe the existing build graph,
not a promise of one replacement LAXIS module per file. A replacement counts
only once its active route stops using the C++ implementation.

## First Android route cut over: delimiter coloring and auto-indent

Android EditorAnalysis now calls the standalone compiled LAXIS editor
service, built into liblaxis_editor.so, for bracket depth and indentation.
The C++ editor JNI entry and its scanner include are disconnected from
the Android route. The replacement uses UTF-16 indices, the platform's
native editor coordinates; malformed requests and exhausted buffers are
rejected rather than sent down a C++ fallback. The generated assembly is
reproducible from editor-delimiter-service.lxs with the offline compiler.
Its only native dependency is Android libc. The Android Java adapter only
moves data and applies the returned result.

Both Android build definitions include the service. ARM64/Bionic tests use
the actual JNI entry with mock direct buffers, test delimiter/Unicode/caret
behavior and buffer limits, and check the rebuilt ELF. Android Java sources
compile against SDK 35. This is not a physical device or complete APK test.
The C++ scanner header remains available to the separate desktop analyzer
and historical offline tests; no complete C++ translation unit in the
29-unit Studio baseline has been removed by this route.

## Second Android route cut over: inline suggestions

Android inline suggestions now call the compiled LAXIS editor library. The
old Studio JNI entry and its C++ include are disconnected; the C++ reference
remains in offline checks. The new route retains the existing AOT Studio
visibility gate and editor UI. The service validates UTF-8 byte positions,
offers only unambiguous in-scope names, and returns all five existing
scaffolds with their selection ranges. No evaluator or C++ fallback is called.

The ARM64/Bionic checks cover generated-assembly reproducibility, exact
responses, name conflicts and exhaustion, malformed input, and the same JNI
direct-buffer entry used by Android. The Android SDK Java compile and ARM64
library build pass. This does not verify launch on Android or remove an
entire Studio C++ translation unit.

## Startup dependency: saved override upgrade policy

ARM64 AOT Studio now reconciles stored IDE overrides without the old C++
policy or file callbacks. Compiled LAXIS names each file, computes the
compatible revision marker, and keeps the backup-before-active and
marker-last order. The platform adapter uses system libc with a directory
descriptor rooted in the workspace.

Bionic tests use real directories, inject write/publish failures, and check
that symbolic or nonregular paths fail safely. The old host still
authenticates and loads the image before handing off reconciliation; full
startup and event dispatch remain on that host. No whole C++ source file was
removed by this cutover.

## Android UI reply encoding

Android ARM64 AOT Studio now serializes UI replies in compiled LAXIS,
including startup and normal event responses. The legacy host borrows its
model's values through a typed cursor and supplies a bounded byte sink.
There is no Android fallback to the old C++ encoder. No fixed-size arena
duplicates the model, and the existing JNI signed-length ceiling applies.
Startup only publishes the candidate host once its reply was created;
live-reload preflight still validates the model before publishing it.

The ARM64/Bionic reply proof runs the shipped Studio source and a real
Search navigation event and compares their output to the reference
serializer byte-for-byte. It also checks large replies, Unicode and
control bytes, integer boundaries, nesting and unsupported values. The
probe uses the target's AOT ABI for the C++ host object and returns normally.
It does not activate a packaged image or test Android lifecycle or an APK. Model generation and
event dispatch remain on the old host.

## Android layout validation reader

The Android AOT build routes validation of saved layouts and drafts through
the compiled LAXIS layout reader. The typed bridge converts its events into
runtime values without a second parse. It accepts 32 KiB of input and uses
a separate arena limit that cannot overlap its delimiter tokens. The general
`host-layout-read` binding used by Git, chat and viewport handling stays
unchanged.

The ARM64/Bionic integration fixture starts the authenticated Studio image
and proves that validation reaches the compiled reader. Stock startup,
32 KiB Unicode/bracket preview and apply, malformed draft rejection,
restart and a wide legacy layout produce byte-identical replies to the
reference route. The test exited successfully after a Scudo allocator
warning; it does not verify Android lifecycle, APK installation, or device
memory behavior. The old host still loads the image and dispatches events.
No whole C++ translation unit was removed.

## Android device policy: first complete C++ source disconnected

The ARM64 Android AOT build no longer compiles or links `src/device.cpp`.
Compiled LAXIS selects discovery, time, external platform access, or an
error, including all arity and isolated/compile-time checks. The existing
runtime only marshals values, reads the clock, calls the Android provider
when directed, and reports LAXIS conditions. There is no Android fallback to
the old policy. The original source remains for non-Android and reference
builds. This removes one file from the 29-source Android AOT baseline; the
legacy value runtime and Android bridge are not yet disconnected.

## Android mobile-window event policy

ARM64 Android AOT no longer builds `src/mobile_window.cpp`. Compiled LAXIS
decides rectangle hit tests, pointer and key event transitions, queue
limits, and poll/wait behavior. The remaining graphics adapter keeps the
legacy value objects and owns the window and queue storage; drawing and
the JNI graphics bridge still use the old runtime. Both removed object
files were absent from the Android archive. The focused ARM64/Bionic
graphics fixture passed 23 checks; this does not verify a packaged APK.

## Android compact AOT record verification

Compiled LAXIS checks all four compact source coordinates against the
trusted form on ARM64 Android. It also compares compact seed machine words
against the independently verified words; execution uses the verified
buffer, not image storage. The existing host still identifies trusted forms
and constructs and activates the authenticated plan. This does not bypass
those checks or remove another source file.

## Android native library CLI

ARM64 Android AOT no longer builds `src/library_image.cpp`. The built-in
Terminal's `lbuild image source.lxs destination.lxc` command now writes the
same verified native artifact format as `compile-file`. The bundled CLI's
`run-compiled source.lxs destination.lxc` authenticates and activates that
artifact rather than interpreting an NLIR2 syntax tree. Trailing explicitly
provided test sources still run after activation. Old NLIR2 images must be
rebuilt from source for this target; there is no silent fallback.

Native APK staging already uses native `compile-file` for its libraries
and prohibits NLIR2 payloads. The separate historical non-AOT build route
retains its legacy codec. This change does not replace the rest of the
C++ CLI/runtime or create an APK.

The newer C++-disconnected Studio CLI has a narrower, separate route:
`lisp compile-native source.lxs destination.lxc` compiles a closed source
with the same native compiler as Studio's Compile Selection. It publishes
the verified LAXAOT2/LAXBOX2 image only if the destination does not exist.
`lisp run-compiled source.lxs destination.lxc` verifies that image against
fresh compilation, then activates only the owned compiler output. It does
not accept additional input files. Neither command interprets the program.
Scratch compilation requires an absolute, trusted temporary directory
(`TMPDIR`, or `/tmp` when available), distinct from the invocation directory.
The packaged Studio CLI also supports
`lisp compile-library SOURCE.lxs IMAGE.lxc [DEPENDENCY.lxs ...]` for the
closed typed-library subset below. The root is listed first; the rest of the
files can appear in any order. Supply every dependency explicitly. The
command opens regular source files through directory descriptors, refuses
symlink components, and never resolves or evaluates a path supplied by source
code. It requires a new output basename in a directory owned by the caller
that is not writable by other users. File stems in this profile contain
lowercase ASCII letters, digits or underscores and at most 68 characters.
Nothing here builds a release APK.

The offline compiler has a separate `--closed-library ENTRY.lxs` assembly
profile for build-owned, typed function units. Pass all required source
files explicitly, in any order. Literal `(load "dependency.lxs")` forms at
the start of each file determine the link graph. Each file exposes only its
own declarations to direct dependents; imports are not implicitly
re-exported. The compiler rejects missing, unrelated and cyclic units.
The matching `--closed-library-words` profile emits the canonical ARM64
words and dependency-first export table (name, i64 arity and byte offset)
from those same source units, without calling an external assembler.
The versioned LAXLIB1 multi-file `.lxc` codec stores the exact UTF-8 source
bytes, names, dependency ordinals, exports and compiled ARM64 words. The
native verifier checks the bounded dependency graph and compares every byte
against an independently regenerated envelope. A successful comparison
does not activate the file. A separate owner-only adapter can invoke a
root export by exact name and i64 arity. It copies only independently
generated text into a new mapping, seals it read-executable, calls it once
and unmaps it. Imports, dependency-only names, and arbitrary code pointers
are not exposed. `run-compiled` remains reserved for closed expression
artifacts. To execute a rooted LAXLIB1 export, use
`lisp run-library SOURCE.lxs IMAGE.lxc EXPORT [DEPENDENCY.lxs ...] [-- I64 ...]`.
This snapshots the explicit dependencies and independently recompiles the
source before comparing the saved artifact byte-for-byte. The child calls
only the exact root export name and accepts up to eight signed decimal i64
arguments. It closes inherited descriptors, keeps a private result pipe,
and requires a Linux syscall filter that permits only writing that pipe and
exiting. The parent uses a two-second monotonic execution deadline and
kills and reaps a worker that exceeds it. If the environment cannot set
the required restrictions, it refuses execution. The library compiler
owner reads independent source snapshots with Studio's
compiled datum reader, rejects dynamic or late loads, and prepares a
dependency-first plan in a bare worker arena. A bounded next stage lowers
typed i64 literals, parameters, arithmetic, comparisons, conditionals,
self-tail calls and checked same-unit/direct-import calls to ARM64 words
inside that owner. It returns typed export ordinals, names and offsets; it
rejects unsupported syntax, over-budget code and duplicate global names.
This stage does not yet support lexical `let` or all separate-scope name
reuse. The native owner can now encode the entire bounded LAXLIB1
artifact from independent source snapshots and publish it via an explicit
private directory descriptor with atomic no-clobber semantics. Its ARM64
probe compares both independent outputs with the offline reference, invokes
an exact verified export, and checks that competing writers publish one
complete file. The packaged command's production-seed ARM64 gate also
compares its saved output with the independent offline image and verifies
that unsafe source/destination paths and unsupported graphs are rejected.
ARM64 user-mode QEMU in the verification environment cannot install guest
seccomp. Tests prove that the unmodified executable refuses execution there,
use a separate test-only relink for ARM64 process/timeout checks, and test
the same allowlist against the host Linux kernel. Success with the real
Android kernel remains a distinct device gate.

## Android binary PPM codec

The ARM64 Android AOT build without PNG excludes `src/image.cpp`. Compiled
LAXIS parses P6 headers, validates dimensions and the separator, writes
headers, and converts the binary RGB payload to and from canvas pixels.
The old graphics runtime still owns streams, buffers, and Canvas objects.
The non-Android and PNG-enabled builds keep the historical codec.
The ARM64/Bionic archive passed 17 PPM-specific and 23 focused mobile
graphics checks, with no `image.cpp` object linked. No APK was built.

## Android collection wiring: queue, graph, and trie

The next ARM64 Android AOT source cut switches bounded queue indexing, graph
edge admission and ordered neighbor projection, and trie bytewise lookup,
insertion and prefix traversal to compiled LAXIS. Existing legacy objects
supply locks, indexed maps and vectors, and value transport. The old
`bounded_queue.cpp`, `graph_collections.cpp`, and `trie.cpp` are selected
only for the historical/reference path. This batch is wired but not yet
verified against the integrated Android build.


## Native binding symbol interning

The replacement scope and verified-data activation paths use compiled
LAXIS to intern exact, nonempty symbol-name bytes. A symbol is an immutable
arena handle distinct from text. Repeated names use the existing handle;
arena rollback drops newly allocated symbols along with the rest of the
transaction, with no external index to repair. Historical `src/symbol.cpp`
stays available to offline and desktop builds. This wires its name
canonicalization role into the replacement runtime; it does not verify a
Studio or APK launch.


## Interpreter wall clock

LAXIS owns timer and event policy. The native wall-clock archive uses
compiled LAXIS for elapsed/deadline limits and a thin C adapter for
Android's monotonic clock and absolute waits. The LAXIS interpreter
can install trusted, session-specific wall-clock providers; the legacy
functions remain the default for offline host sessions. For a build-owned
Studio native entry, the compiler lowers the interpreter's existing private
clock hooks to that entry's timer-session adapters. A successful wait
returns unit; it does not advance the compiled queue's virtual time.
An unsuccessful wait leaves the due interpreter timer queued rather than
losing or rescheduling its callback. The Android interpreter launch path
still needs to instantiate the compiled interpreter root and map returned
platform failures into guest conditions. This is not yet a whole
`timers.cpp` replacement.

The replacement native archive also contains a compiled LAXIS scheduler and
event registry. The scheduler supports virtual/wall advancement, one-shot
and recurring callbacks, cancellation, deadline ordering and a work limit.
The registry dispatches an ID snapshot without calling newly added handlers
or handlers removed before their turn. Both take trusted native callback
entries and keep callback execution out of any bytecode dispatcher. The
Studio compiler's general callable ABI and interpreter launch are not yet
connected to these native APIs; do not count this as a completed replacement.
