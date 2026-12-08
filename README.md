<p align="center"><img src="branding/laxis-logo.png" alt="LAXIS orbital lambda logo" width="280"></p>

# LAXIS

**Lambda Architecture for eXtensible Intelligent Systems**

LAXIS is a Lisp language, compiler and runtime. LAXIS Studio is its self-modifying development environment. Previously developed as Native Lisp Studio.

**Current source baseline:** 0.23.9-preview.1 (Android build 42). Experimental preview.

## Features

- Native C++ interpreter, compiler, typed ARM64 execution, metaprogramming and parallel execution.
- Native dictionaries, red-black trees, vectors, sets, queues, stacks and other collections, with higher-level collection algorithms in Lisp.
- Unicode code-point and grapheme operations, graphics, networking and permission-controlled device capabilities.
- Responsive Android IDE with editable Lisp layouts, project tooling, terminal, tests, and live IDE reload without resetting the separate chat worker.
- Integrated coding agents with configurable roles, delegation graphs, `@agent` selection, `#commands`, model routing, attachments, persistent context and local token budgets.

- [Alien Git Tools](docs/alien-git-tools.md): dependency-aware semantic inheritance planning preview in LAXIS Studio.

## Architecture

| Directory | Responsibility |
|---|---|
| `src/` | Native C++ foundations and primitives |
| `lib/` | Native Lisp standard libraries and agent orchestration |
| `ide/` | Lisp-owned IDE modules and layouts |
| `android/` | Android platform bridge, application resources and build configuration |
| `compiled/` | Generated Lisp library images |
| `scripts/`, `tests/` | Build and regression tooling |
| `branding/` | Original selected logo and vector/icon derivatives |

C++ provides capabilities; Lisp implements high-level functionality; Java/JNI exists only where Android integration requires it. See [AGENTS.md](AGENTS.md).

## Conditions and diagnostics

LAXIS supports structured typed conditions, Clojure-style exception data and `try`/`catch`/`finally`, and dynamically scoped Common Lisp-inspired handlers and named restarts. See [Conditions and stack traces](docs/conditions.md). The APK build retains original failure diagnostics and runs mandatory condition/trace regressions.

## Truthiness and runtime type predicates

Only `nil` (including the empty list) and `false` are false in conditional contexts. All other values, including numeric zero, empty strings and `unit`, are true. This applies to `if`, `loop`, `not`, collection filtering and comprehension guards. Explicit `:bool` argument and return annotations still require Boolean values.

Runtime predicates return `true` or `false` without coercion:

| Category | Predicates |
|---|---|
| Numbers | `number?`, `integer?` / `i64?`, `float?` / `f64?`, `bigint?` |
| Scalars | `boolean?` / `bool?`, `symbol?`, `string?` / `text?`, `unit?`, `nil?` / `null?` |
| Lists | `cons?` / `pair?`, `list?` |
| Runtime references | `function?`, `class?`, `object?`, `canvas?`, `window?`, `socket?`, `text-line-index?` |
| Native collections | `collection?` (advanced native collections), `dictionary?`, `vector?`, `tuple?`, `array?`, `deque?`, `queue?`, `stack?`, `set?`, `sorted-dictionary?`, `sorted-set?`, `priority-queue?` |

`number?` includes i64, floating-point and arbitrary-precision integers. `integer?` retains its existing i64-only meaning. `type-of` returns the concrete runtime type symbol, for example `:i64`, `:bool`, `:symbol`, `:nil`, `:cons` or `:vector`. It does not evaluate truthiness or coerce values. Identifiers remain case-sensitive.

```lisp
(number? 1)
(symbol? 'hi)
(boolean? false)
(type-of 1)
(if 0 'yes 'no)
```

## Mandatory project manifest

Every named LAXIS project requires a valid `project.lisp` at its root. The root manifest in this repository defines the executable Lisp runtime self-check in `src/main.lisp`, the collection library source, Debug and Release profiles, and real runtime and Unicode regression tests. This is a Lisp development target; building the complete native runtime and Android IDE still uses CMake and the platform build scripts below.

Clone the repository into `projects/LAXIS` in the IDE workspace and select LAXIS through Open project. The corrected IDE discovers valid manifests and registers the chosen existing project in the workspace solution without creating or replacing source files. On an older installed IDE, add `"projects/LAXIS/project.lisp"` to the `projects` entry of the existing workspace `solution.lisp`, preserving its other entries. Do not use New project over an existing checkout.

## Build on Linux

Install a C++20 compiler, CMake, Boost headers and Ninja. X11 and libpng are optional desktop graphics dependencies.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DLISP_MOBILE_WINDOW=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

The mobile-window configuration matches the host regression backend, not an installed Android app. The CLI target is `build/lisp`.

## Build on Android (Termux, ARM64)

Use the existing Termux toolchain and Android SDK cache. See the [Android build script](scripts/build-graphics-apk.sh) and [current release notes](README-v23.9.md).

```sh
sha256sum -c release-v239.sha256
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v239-debug.apk
```

For an existing installation, use the original signing key and retain the original app data. The internal package `org.nativelisp.studio`, output names and runtime identifiers remain unchanged in this branding import. The Android launcher display label is LAXIS Studio; the internal package and signing identity are preserved. The new label still requires Android build verification.

## Device permissions and AI

Device access is opt-in. The Android bridge checks app settings and OS permissions, including separate consent for screen capture and supported USB devices. Hardware data is not automatically sent to the integrated assistant. Chat usage budgets are local token counters, not a guarantee of the provider's subscription quota. Model availability depends on the authenticated provider. See [device guide](android/app/src/main/assets/docs/device-guide.txt) and [release notes](README-v23.9.md).

## Verification and release history

The imported v0.23.9 host report records 18 passing native test suites. Android SDK compilation, live hardware, live ChatGPT requests and touchscreen interaction for this release remain unverified. These results belong to the imported baseline; the branding import does not claim to rerun them.

- [v0.23.9 release notes](README-v23.9.md)
- [v0.23.9 host test report](host-test-report-v23.9.txt)
- [v0.23.8 multi-agent and Unicode release](README-v23.8.md)
- [v0.23.7 agent budget and memory release](README-v23.7.md)
- [v0.23.6 live IDE reload release](README-v23.6.md)
- [Import provenance](docs/github-import.md)

## License

See the repository's existing [GPLv3 license](LICENSE). Third-party notices, including [Unicode data licensing](docs/UNICODE-LICENSE.txt), are retained. The name and generated logo are not a claim of trademark clearance or affiliation with other products.

## Update and build from main on Termux

In a clean checkout, run `bash scripts/update-and-build.sh`. It fetches main, fast-forwards only, refuses divergent or dirty local source, preserves the existing Android signing key, and runs the normal APK builder. Alien Git interpreted, compiled and Git-panel regression checks are mandatory with bundled Git. The generated APK is also copied to `~/storage/downloads/LAXIS-Studio.apk` (the legacy output filename remains available). The live IDE revision is advanced so pre-Alien saved IDE source is backed up rather than silently overriding the updated bundled source.

The consolidated source preserves the newer persistent steering mailbox and budget controls while recovering in-place chat rendering and composer focus handling from the earlier chat branch. Android SDK compilation and device testing remain required.

### Conditional selector

Use `cond` to select the first matching clause without nesting `if` forms:

```lisp
(cond
  ((< temperature 0) "freezing")
  ((< temperature 20) "cool")
  (else "warm"))
```

Tests run in order and later tests are skipped after a match. Each clause must
contain a test and at least one body expression. An optional `else` must be
last; without a match and without `else`, the result is `nil`. Multiple body
expressions execute in order and the final one is returned. The interpreter
executes the selector as a runtime special form. The typed bytecode and ARM64
backends support selectors with one expression per clause and an `else` branch;
unsupported bytecode forms fall back to interpretation.

### Growable array lists

`array-list` creates a mutable, array-backed collection. `array-list-ref` and
`array-list-set!` access an element by index, while `array-list-add!` appends,
`array-list-pop!` removes and returns the last element, and
`array-list-reserve!` reserves storage. `array-list-size`, `list->array-list`
and `array-list->list` provide size and snapshot conversion. Mutating
operations affect every alias to the same array-list. Its elements must be data
accepted by the existing immutable collection validation, and other mutable
array-lists cannot be nested inside it. A parallel branch receives its own
snapshot; mutable array-lists cannot be returned as parallel results. Existing
`array` and `vector` operations retain their original immutable behavior.
