# Native Lisp v0.10 — Projects, libraries, numeric types, networking and mixed execution

This version extends the v0.9 Android IDE. The IDE remains a standalone APK; initial installation uses the Termux builder. The graphics test activity remains independent of the IDE. `README-v09.md` contains the preceding release's fuller APK-export and debugger documentation.

## Build and install on Android ARM64

```sh
cd ~
unzip ~/storage/downloads/native-lisp-v10.zip
cd native-lisp-v10
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v10-debug.apk
```

Keep the original v0.6 debug signing key and SDK cache. The builder reuses them. Prerequisites from earlier releases: Clang, CMake, Ninja, Boost headers, Python, unzip, JDK, AAPT2, apksigner, curl, zip and patchelf. If needed, install `boost-headers` rather than only `boost`. No ADB connection is needed for ordinary graphics tests.

After installing the new APK, `bash scripts/test-graphics-apk.sh` runs the existing PixelCopy/synthetic-View-touch test fixtures. The graphical tests check rendered window pixels; they do not inject physical system-level input.

## IDE and project structure

The Files panel provides New project, Open project, project selection, default workspace, New .lisp path, New library name and file tabs. Each new project has a `project.lisp` manifest, `src/main.lisp`, `tests/core.lisp`, and an APK-ready `apps/main.lisp` example. Libraries are ordinary Lisp source under `src/lib/`. Projects are separate workspace folders, not independent package namespaces. The `load` primitive resolves project-relative paths and falls back to bundled shared libraries under `src/lib/`.

Save writes the active file. Every dispatched IDE command autosaves the current buffer, so other tabs are already saved before switching. Save All flushes the active buffer and confirms this autosave policy. It is not a multi-buffer dirty-state manager.

Build supports current file, a named library, and all source files under the active project's `src/`. Rebuild clears that source's prior artifacts, parses its forms and emits a separate assembly file for each compatible expression, and a `.nlbc` bytecode artifact for each compatible typed function. Unsupported expressions are explicitly marked interpreted. Parse errors are reported. Generated assembly remains independent per form, with no project-level native linking. Build artifacts live under `build-asm/` and `build-bytecode/`. `load-bytecode` checks the source timestamp against the artifact; rebuild changed files before testing. The APK exporter embeds source libraries, not these build artifacts. APK export still packages an embedded runtime and Lisp entry point, rather than producing a fully AOT-native application.

Run executes interpreted code. Mixed executes eligible single-body typed `:i64`/`:bool` functions through a stack bytecode compiler and VM authored in Lisp, and interprets other forms. Mixed Tests applies this to each test file and its loaded dependencies. The Lisp VM is interpreted by the host runtime; no performance gain is asserted. The compiled-definition/call counts apply to the current runtime's bytecode counters (explicitly reloading the bytecode library resets them). Ordinary test files, the current file, or all tests of the selected project can also run interpreted. Native ARM64 conformance tests still run separately in Termux. There is no general in-process ARM64 linker or hybrid machine-code/AST runtime yet.

To use a built artifact: create `src/lib/arithmetic.lisp` with `(defn sum ((a :i64) (b :i64)) :i64 (+ a b))`, choose Build library `arithmetic`, then run this test in the IDE:

```lisp
(load "src/lib/sequence.lisp")
(load "src/lib/bytecode.lisp")
(def sum-built (bytecode-link (load-bytecode "src/lib/arithmetic.lisp" 1)))
(assert-equal 42 (sum-built 20 22))
```

The `lib/bytecode.lisp` compiler and VM can also be loaded explicitly, or run with the CLI `lisp run lib/sequence.lisp lib/bytecode.lisp tests/bytecode.lisp`. Typed recursion and generic dispatch are not compiled by this VM; the mixed mode leaves those forms interpreted.

## Bundled Lisp libraries

| Source | Contents |
|---|---|
| `lib/math.lisp` | Signed modulus, nonnegative integer exponentiation by squaring, gcd, exact rational pairs, complex pairs, complex arithmetic |
| `lib/sequence.lisp` | Iterators, enumerate, zip, take, drop, any/all, collection of an iterator |
| `lib/linalg.lisp` | List-backed numeric vectors, dot/cross products, scaling, norms, rectangular matrices, transpose, matrix sum/product and identity |
| `lib/bytecode.lisp` | Typed stack bytecode compiler, VM and linker to callable Lisp functions |
| `lib/http.lisp` | HTTP/HTTPS request wrappers, status/body helpers; uses APK's JVM network primitive |
| `lib/ftp.lisp` | Basic FTP text retrieval using EPSV, USER/PASS, TYPE A, RETR and QUIT over native sockets |

These files are also seeded as editable `src/lib/` files in the IDE workspace and included when exporting ordinary apps. The source copies are verified by `scripts/test-stdlib-seeds.py`. Existing workspace files are not overwritten on upgrade. The libraries are ordinary source modules; namespaces, private exports, versioned packages, dependency resolution, installation registries and binary library linking are still missing.

### Number systems and mathematics

- `i64`: signed two's-complement wraparound; `/` truncates toward zero and `%` is remainder.
- `BigInt`: explicit decimal `n` suffix or `bigint`; arbitrary precision using Boost. No automatic overflow promotion.
- `f64`: finite double values, e.g. `0.25`, `2.5e3`; typed interpreter parameters/results with `:f64`. Arithmetic supports integer/float mixing, but mixing bigint and float is rejected. Native ARM64 floating-point compilation is not implemented. Non-finite results and division by zero throw errors.
- `true`/`false`: strict Booleans separate from integers; bitwise integer AND/OR/XOR/NOT available.
- `#xFF` or `0xff`, `#o77` or `0o77`, `#b1010` or `0b1010`: signed i64 radix literals, including negative values. Out-of-range literals are rejected.
- Exact rationals are normalized bigint pairs via library functions; complex numbers are two-component lists, not built-in numeric tower types. Complex division uses float components and does not support bigint/float mixing.
- Integer exponentiation `power`, real exponentiation `real-pow`, `sqrt`, modulus `mod`, `%` remainder.
- Vectors and matrices are validated lists, not contiguous SIMD arrays; matrix operations are not GPU/BLAS accelerated. Fixed-width integer arithmetic still wraps, so use bigint components for exact large integer calculations.

```lisp
(load "src/lib/math.lisp")
(load "src/lib/sequence.lisp")
(load "src/lib/linalg.lisp")
(assert-equal 255 #xFF)
(assert-equal 63 #o77)
(assert-equal 10 #b1010)
(assert-equal 1024 (power 2 10))
(assert-equal 3 (mod -5 4))
(assert-equal '(5n 6n) (rational+ (rational 1 2) (rational 1 3)))
(assert-equal '(-5 10) (complex* (complex 1 2) (complex 3 4)))
(assert-equal '((58 64) (139 154))
    (matrix* '((1 2 3) (4 5 6)) '((7 8) (9 10) (11 12))))
```

Lists use immutable cons cells. `iterator` returns a closure with mutable iteration state; `iterator-next` returns `(has-value value)`, so Boolean false is a valid element. `enumerate` returns zero-based index/value pairs. Formal iterator interfaces, general enumerable protocols and contiguous typed arrays remain missing.

### Objects and inheritance

The existing CLOS-inspired system has single inheritance, inherited slots, mutable object identity, generic functions, methods specialized on multiple object arguments, and runtime class/instance inspection. Method selection is lexicographic by inheritance distance from left to right, with an unspecialized method as fallback. It is not full CLOS: multiple inheritance, method qualifiers/combination, call-next-method, metaobjects and generational GC remain incomplete. The current collector reclaims object and lexical-reference cycles, but is synchronous and not bounded-pause.

### Network and API usage

Inside the APK IDE:

```lisp
(load "src/lib/http.lisp")
(def response (http-get "https://example.com"))
(print (http-status response))
```

HTTP/HTTPS supports GET, POST, PUT, DELETE, HEAD, OPTIONS, request header pairs, UTF-8 request/response bodies and status. It uses standard JVM TLS certificate and hostname validation, does not automatically follow redirects, and has 10-second connect/read timeouts and 1 MiB body caps. `net-request` is currently provided by the APK JNI host, not the standalone CLI. JSON serialization/deserialization, response headers, PATCH, streaming, WebSocket, OAuth and API client generation are not implemented.

Native POSIX sockets work in both CLI and APK. `tcp-connect`, `tcp-send`, `tcp-read-line`, `tcp-read-all`, `socket-close` and `udp-exchange` are low-level primitives. Socket handles cannot be copied into or returned from parallel worker branches. TCP is plaintext. TCP reads and UDP payloads use byte strings, not a binary buffer API. `text-length`, `text-slice` and `text-find` use byte offsets. Connect/read/write timeouts are per operation, and DNS lookup can block; none of these calls are real-time safe. `unwind-protect` executes cleanup forms after normal or exceptional completion.

```lisp
(load "src/lib/ftp.lisp")
(ftp-get-text "127.0.0.1" 2121 "test" "local" "demo.txt")
```

Use FTP only with trusted servers/networks; it sends credentials and content in cleartext. This initial client downloads text using EPSV on the control host; no upload, directory listing, binary download, PASV fallback, FTPS or SFTP. Do not put credentials in distributable project source.

## Debugging and AI assistance

Existing debugger: top-level form-number breakpoints, Start/Step/Continue/Stop, global watches, isolated debug runtime and per-expression timing. Breakpoints inside executing functions, source-line mapping, local watches, call stacks, step-in/over/out, conditional breakpoints and asynchronous cancellation are still missing. A long-running interpreted operation can still occupy the worker.

Settings offers Ask ChatGPT / Share. It creates a prompt containing the current file and opens the Android share chooser. The user must choose the destination. This is not a ChatGPT session connector, API chat panel or agent, and it does not transmit code automatically. A direct assistant integration requires a supported authorization route or a secure API backend; no API secrets are embedded. Do not paste credentials into source or chat prompts.

## Verification and remaining work

Host results: see the accompanying host report. Physical Android v0.10 build and installation, exported APK installation, new GUI interaction, networking in the actual Android app and device performance remain unverified. Host TLS checks use a local test certificate; no public network service is required. The core interpreter, C++ runtime, Java/Android platform adapter, crypto and package builder are still native/Java primitives. Libraries, bytecode compiler/VM and application workflow are written in Native Lisp.

Still pending: full native linking and machine-code/interpretation integration inside APK; complete self-hosted toolchain; full debugger and profiler; terminal and Git; structured project namespaces/dependencies; Git/AI assistant integrations; full numeric tower and optimized arrays; GPU rendering; independent real-time rendering/simulation and generational collector; networking beyond the bounded primitives described here. This is a tested incremental preview, not a finished replacement for a production IDE.
