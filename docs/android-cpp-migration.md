# C++ and Java boundaries in LAXIS Studio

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
