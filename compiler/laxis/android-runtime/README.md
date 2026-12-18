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

The bundle gate binds a candidate image, entry source, and ordered
companion catalogue to a **separate immutable, build-owned** catalogue
before projecting any action spans. Its input is an array of 40-byte
records: five 64-bit fields for kind, path pointer/length, and content
pointer/length. The caller must own all readable ranges. Entry and image
come first, followed by strictly sorted unique companion paths. The
existing source and image budgets apply. On failure it exposes zero
spans. The build-owned input must be generated from verified output; a
self-consistent untrusted manifest is not a trust anchor. The producer
and action activation still need to be wired. This gate alone does not
verify source semantics or grant execution.

The staged action plan binds each unit to its trusted catalogue row (or
a named synthetic module), rejects unknown and duplicate units, checks
compact source spans and exact seed text, and resolves load targets
against the same catalogue. The framer uses the immutable build-owned
image after matching, never the candidate copy. Plan and frame counts
both reset on a plan error. The output is bounded and non-executable:
trusted catalogue generation, trusted form and machine-word verification,
and activation still have to be connected.

The native binding component uses the standalone value arena with a
single owner. Scope records are append-only and existing values are
immutable during a transaction. Exact text names resolve from newest
binding to oldest, then through parent frames. Preview can see staged
bindings; ordinary lookups keep seeing committed ones until commit.
Rollback rewinds the journal and arena watermarks. These APIs do not
accept or execute a machine-code record; the future verified activator
must decide when it may commit a stage.

The data activation component dispatches only closed scope, literal
binding, and lexical-copy records from an already verified producer.
It stages an entire batch in the binding transaction and either commits
it or rolls it back, reporting the failing record and status. This
component cannot call functions or interpret a raw AOT action. No
producer is wired up to the Studio image yet, and native function
verification and execution remain separate requirements.

The linked-call path adds immutable, arena-local primitive handles. A
trusted data activation record can bind one of ten fixed primitives:
cons, car, cdr, not, and checked signed-word addition, subtraction and
comparison. A caller supplies the expected ID; scope lookup, ID, arity,
kind and arithmetic range are checked before the primitive runs. A
different binding or invalid handle is refused, not invoked indirectly.
No arbitrary function pointer or raw AOT words are accepted. This is a
limited linked runtime path, not Studio's general call or closure
implementation.

The optional build-owned catalogue entry takes only candidate bytes.
`emit-startup-catalogue.py` serializes explicitly supplied build inputs
to assembly, and `laxis_add_owned_startup_catalogue` connects it to the
non-executable planner. The release build must verify the image and
provide immutable snapshots before using the serializer. The serializer
does not authenticate input or make it runnable, and nothing in the
current Android target configuration invokes it. A release target can
call `laxis_generate_owned_startup_catalogue(ENTRY ... IMAGE ... VERIFICATION ...)`
with absolute, build-owned input paths and an absolute verifier-generated JSON stamp of the form
`{"version":1,"sha256":{"studio.lxs":"…","native-startup/studio.lxc":"…"}}`.
The stamp must include each explicit companion and is not itself a verifier.
The serializer embeds only the exact byte buffers whose digests match.
The build rule tracks the stamp, both inputs, and every explicit
`COMPANIONS` mapping (`src/lib/name.lxs=/absolute/build/path`). Python
runs only during build-time serialization, never on Android.

The historical `stage-native-android.py` and `stage-native-studio.py`
commands require `--offline-proof`. Their caller-supplied compiler and
artifact header checks do not prove release provenance. Their output is
marked offline-only and rejected by the packager. They do not issue a
release verifier stamp.

## Native compilation and interpretation

The compiled path must emit ARM64 assembly for the input LAXIS source;
typed instruction records executed by a dispatcher are not a compiled
artifact. If the native compiler cannot handle a form, report that failure
rather than silently evaluating the source. Interpreted execution,
including debugger Step Into, belongs to the LAXIS interpreter.

The LAXIS-written standalone ARM64 emitter in
`../integrated/managed/arm64-standalone-reader-backend.lxs` directly emits
AAPCS64 instructions for its typed scalar subset. That subset is not
Studio's full source compiler or a completed Android startup route.

The offline `arm64-closed-source-units` entry in
`../integrated/managed/arm64-closed-source-units.lxs` accepts a bounded
dependency-first list of (filename, parsed forms) pairs. A unit can
declare leading literal loads of earlier bare .lxs filenames. Only
direct imports are visible; ambiguous names and missing dependencies
are errors. The result gives each unit's own symbol catalogue and ARM64
assembly. Cross-unit calls are ordinary arity-checked symbolic branches
to linkage symbols that cannot be interposed at runtime. The compiler
does not run load, read files, or emit calls to reader-service host
intrinsics on this route. The Android workspace-to-linker route and
general LAXIS value ABI are not connected by this offline entry.

For offline generation, run
`compiler/laxis/build-closed-source-assembly.sh BOOTSTRAP OUTPUT DEPENDENCY.lxs ENTRY.lxs`.
It stages an explicit dependency-first set (32 files, 1 MiB total),
then uses the LAXIS compiler to write one ARM64 assembly output. An
existing output is replaced only after the whole source set succeeds.
The bootstrap runs on the build host; it is not linked into the output
or used by the compiled program.

An independent `--boxed-entries UNIT.lxs:FUNCTION,...` build profile emits
an explicit native catalogue for selected untyped functions, with up to
eight ordinary value parameters. The supported expression subset includes
literals, value references, `list`, `cons`, `if`, `let`, pair readers/predicates,
`eq?` on arena values, proper-list `at` with a signed i64 index, and boxed
`+` for wrapping i64, finite f64, and mixed i64/f64. Floating literals
retain their binary64 values; nonfinite results are rejected. Bigint
literals use canonical signed bytes in the arena, bigint `eq?` compares
values, and `+` accepts two bigints or a bigint and an i64, without
truncation. Mixed bigint/f64 addition and other bigint operations are
not yet wired. A boxed `let` reserves up to
sixteen lexical slots; initializers run in the outer scope.

Calls to earlier selected entries in the same source unit are arity-checked
direct ARM64 calls. Direct, full-arity self-calls in tail position jump to
the function body and reuse its ARM64 frame; arguments are staged left to
right before any parameter slot changes. Other recursive cycles and
dynamic calls are not supported. Other function bodies are not compiled
by this profile. The Studio module loader does not yet use this profile to
load whole untyped libraries.

Bytecode belongs to an active interpreter session. It may be kept in
memory for frequently executed functions or code paths, not emitted
by native Build or used to start the IDE. Native startup neither
provisions `src/lib/bytecode.lxs` nor installs its helpers; any existing
workspace file is untouched. Isolated native compiler regression
fixtures can compile these source definitions to ARM64 to exercise
language primitives, without enabling or executing the bytecode VM.

The startup plan archive uses that offline command for the capacity
policy in `startup_plan_limits.lxs`. Its checked-in ARM64 assembly is
linked into the planner and called before matching the bundle. Regenerate
it with:
```sh
compiler/laxis/build-closed-source-assembly.sh BOOTSTRAP \
  compiler/laxis/android-runtime/startup-plan-limits-generated.S \
  compiler/laxis/android-runtime/startup_plan_limits.lxs
```
The transport still guards null pointers and clears output counts.
This is one connected planner policy, not a complete Android target.

## Native timer callback values

The native scheduler can bind to a single arena environment and accept a
compiled unary function handle. LAXIS validates the arity and queues the
callback. The scheduler boxes the due time and calls the existing native
catalogue, with no interpreted fallback. A queue cannot schedule, cancel,
or advance while its arena transaction is open. The environment and its
arena must outlive the queue. The virtual-clock ARM64 fixture covers
errors, ordering and cancellation; Studio and event bindings are still
separate integration work.

## Disconnected experiments

The call-frame executor and the restricted compile-defn producer below
are historical experiments, not Android targets or native compiler
fallbacks. They are retained for reference but excluded by
`components.cmake`.

The checked call-frame executor runs narrow, typed records issued by a
verified compiler. It binds argument handles and locals, can resolve a
lexical name, invoke an exact linked primitive, branch or jump with bounded
fuel, and return a value. A failing frame rewinds its arena allocations
and reports the failing instruction. It cannot run arbitrary image words or a full Studio module. The trusted
producer still has to connect these capabilities to Studio's functions.

Nested calls use immutable, externally verified prototypes and
arena-local closure handles. A closure records its lexical frame and a
by-value snapshot of captured local handles, separately from its
prototype. The linked frame executor supports closure construction,
capture reads and nested calls with exact registry and prototype
identity, arity checks, shared instruction fuel and bounded call depth.
Failures retain the inner instruction/prototype/depth and rewind
temporary arena allocations. By-reference mutable upvalues, arbitrary
AOT execution and a verified Studio producer remain out of scope for
this path.

The restricted source compiler emits one checked prototype from a
`defn` with ASCII parameter names, signed 32-bit literals, Booleans,
nil, local and parameter reads, conditionals, lexical let, and nested calls
to fixed linked primitives.
It rejects duplicate parameters, shadowed primitive calls, unsupported
syntax, trailing forms and allocation/complexity limits. The
compile-and-run entry invokes only the prototype just produced from
the supplied source, through the normal checked frame. It has no C++
dependency and does not compile a Studio module, build its catalogue,
or verify executable words in its AOT image.

For closed source modules, a declaration pass records exact names and
arities before lowering bodies. Up to 32 supported defn forms share
one verified zero-capture registry. Direct calls bind module-local names
statically, including forward references; they remain inside the
executor's checked arity, fuel, depth, and rollback boundary. Entry
indices are declaration order. Dynamic call targets, imports,
top-level effects, and general Studio module activation are not supported
by this path. This route does not execute raw AOT words.

## Closed-source native timer and event callbacks

The offline direct-assembly driver accepts
`--callbacks unit.lxs:function[,other.lxs:function]` before the bootstrap
path. This is a build-owned catalogue, not a Studio workspace option.
Each descriptor must resolve to a distinct unary `:i64` function in the
supplied closed source set. Input code cannot supply an address or nominate
a platform export. The index is zero-based descriptor order; for index N,
the resulting ARM64 object exports two hidden registration shims:

- `int64_t laxis_aot_timer_callback_N(struct laxis_timer_queue *, int64_t delay, int64_t periodic)`
- `int64_t laxis_aot_event_callback_N(struct laxis_event_registry *, int64_t name)`

Link the object with `laxis_android_timer_clock`, which also provides the
registries. Only the host owns the queue/registry, and keeps the containing
native image alive throughout registration and dispatch. The timer supplies
the due time and discards the scalar result. The event passes its scalar
argument and captures the scalar result; a negative result is still a value,
not an error status. Both adapters branch directly to the compiled function.
This supports static, capture-free scalar entries, not general Studio
closures or interpreter wall-clock provider installation.

## Native record primitives

The boxed ARM64 emitter lowers direct calls to `class`, `new`, `class?`,
`object?`, `class-of`, `instance?`, `raw-slot`, and `raw-set-slot`.
Class descriptors keep canonical symbol keys in inherited order and reject
duplicates. An instance owns a contiguous range of mutable fields in the
arena. Construction either defaults every field to nil or supplies one value
per field. The current lane supports up to 128 fields in a class and does not
provide generic dispatch, first-class record primitives, or interpreted
fallbacks for these calls. Writes to pre-existing records during an open
activation transaction are rejected rather than escaping rollback.

## Interpreter Watch route

Studio compiles the original frame inspector from `interpreter/laxis-interpreter.lxs`.
The request bridge reads exactly one name without interning input, then calls
the inspector with the frame published by the interpreter worker. It never
uses the Studio dispatcher frame as a substitute. The worker must publish
same-arena handles while stopped and clear them before resuming. This
change does not yet implement the worker's Start and Step routes.
The native Watch printer supports nil, lists, symbols, machine integers,
booleans, unit, strings and function previews; other values return an
explicit unavailable message rather than being evaluated.

## Linked functions in the startup environment

The optional `--native-entries unit.lxs:function[,other.lxs:function]`
driver mode emits an immutable relocation-read-only catalogue and its
hidden `laxis_aot_install_native_entries(env)` entry point. The loader
installs it once on a pristine session, before verified activation.
Descriptor order assigns zero-based indices. A verified activation record
with opcode `LAXIS_ACT_NATIVE_ENTRY` binds a symbol to a native function
value (its `word` is the index, not an address). The binding transaction
rolls back native handles along with all other staged values on failure.

Native calls validate the function handle, exact expected index when
specified, arity, arguments, and returned handle before exposing a result.
The initial compiler adapter accepts one boxed signed word and boxes its
signed-word result; it calls source-generated ARM64 directly. General
callable values and closures need their own lowering, and no existing
Studio asset generates or installs this catalogue yet.

### Boxed project artifact preparation

`laxis_add_boxed_link_prepare(... BOOTSTRAP ...)` builds the pre-execution
stage for a boxed `.lxc`. The LAXIS writer emits a single LAXAOT2
`<entry>` peer-artifact action containing a `LAXBOX1` body, exact UTF-8
source, little-endian instruction words and typed relocation rows. The
normal envelope reader checks the outer framing. The boxed stage requires
an independently regenerated, compiler-owned copy and compares every
candidate byte with it before decoding or writing staging instructions.
Copying a candidate and calling that copy trusted is not verification.

The compiled LAXIS linker accepts only canonical CALL26 placeholders,
strictly ordered unique sites, aligned internal entry/veneer targets and
matching supported arities. Import rows name immutable catalogue IDs and
in-image veneers, never external addresses supplied by the file. The
first local entry is zero-argument. All relocations are checked before
output is changed; successful output is caller-owned RW staging words
and an entry byte offset, not a callable or an executable mapping.

The native project compiler does not yet produce the required canonical
machine-word/relocation records for arbitrary boxed source. Existing
boxed assembly also needs separate typed data, descriptor and
page-relative fixups, verified section placement, trusted runtime
imports, and an isolated execution owner before native Run can call it.
This stage does not change ordinary Run, the scalar verifier, or either
interpreter path. Use
`test-standalone-aot-envelope-android.sh --boxed-link LLVM_BIN QEMU BOOTSTRAP`
to verify the real frame-reader-to-relocation path under ARM64 emulation.

## Produce startup bindings from closed LAXIS source

`build-closed-source-assembly.sh --startup-data - BOOTSTRAP OUTPUT data.lxs`
emits supported root bindings. Replace `-` with
`unit.lxs:function[,other.lxs:function]` to include linked unary entries.
The build parses source without evaluating it. Nil, Boolean, signed words,
and bounded UTF-8 text become data rows. A closed scalar expression such
as `(def total (twice 21))` becomes a private zero-argument ARM64 function
and a native initializer row. During activation it calls visible compiled
functions directly, boxes its signed result and binds it in source order.
An initializer may capture up to eight earlier root `i64` bindings from the
explicit source order, including results of previous initializers. The
generated thunk reads those bindings from the active transaction before
entering the native function. Lexical `let` bindings still shadow root
names. Forward references, non-`i64` scalar captures, effects and unsupported
forms are rejected rather than evaluated or skipped. Boxed `list`/`cons`
initializers can take literals, prior root values, and nested boxed
constructors. They allocate native arena pairs and retain element order
and types; a direct boxed alias keeps the same handle. A box can be read
by another boxed initializer, but is not a scalar argument. Shadowed
constructors, duplicates, and conflicts with compiled function names are
errors. This subset includes Studio's first 20 declarations, not its
effectful workspace seeding or the complete Studio application.

Use `laxis_generate_closed_startup(TARGET BOOTSTRAP /path/to/host/compiler
SOURCES /path/to/build-owned/data.lxs [ENTRIES unit.lxs:function])` to
create a static archive. Its hidden
`laxis_aot_activate_startup(env, failure)` takes a fresh initialized
environment, optionally installs the linked catalogue, then activates the
root rows in one binding transaction. On failure discard that environment.
The runtime never parses or runs those source files. This is a standalone
source producer for the supported subset, not a complete Studio image
producer or replacement APK target.

## Native workspace starter files

`laxis_generate_workspace_seed(TARGET BOOTSTRAP /path/to/host/compiler
STUDIO_SOURCE /path/to/build-owned/studio.lxs)` lowers Studio's existing
`seed` declaration and immediate call into a dedicated ARM64 archive.
The build rejects changes to the guard, destinations or write shape; it
embeds the current source literals without duplicating them in C.
`laxis_aot_seed_workspace(fd)` takes an already-open app-private workspace
directory. It returns zero for an existing workspace containing a project
file and four for a completed seed. A negative result is an error. The
native scan excludes symlinks and `.git`, bounds traversal, and uses the
same visible project suffixes as the old host. Destination directories may
not be symlinks; each file is published atomically without overwriting an
existing entry. Failed partial batches are not rolled back; the caller must
report failures and not assume it can retry a partially seeded workspace.
This is the seed routine only, not a general `host-files`/`host-write`
replacement or a full Studio startup.

Pass `FIRST_STAGE` to `laxis_generate_workspace_seed` to compile the
preceding root declarations from the same Studio source, before the seed
function and call. This profile exports
`laxis_studio_first_stage(env, workspace_fd, result)`: it admits a
pristine initialized environment and a caller-owned app-private directory
descriptor, activates the declarations in one arena transaction and only
then runs the seed. The result distinguishes admission failure, failed
state activation (with row index), and seed failure (file count unknown).
After any failure discard the environment; filesystem effects cannot be
rolled back. The two profiles are alternatives, not libraries to link
together. The first stage does not activate the remaining Studio source
or substitute for JNI startup, initial render, or dispatch.

### Native startup handoff

The platform adapter supplies a pristine environment, an app-private workspace
directory descriptor, and timer/event storage. The launch policy (in LAXIS)
loads build-owned boot state, seeds the workspace, attaches runtime services,
and transfers control to a link-time `(defn studio-entry () ...)`. The entry
returns an arena value; a negative status identifies a failure and the launch
report preserves its phase. Discard a failed session, even if some workspace
files were created.

For an explicitly supplied build-owned entry, use
`laxis_generate_workspace_seed(... FIRST_STAGE ... NATIVE_ENTRY /path/to/entry.lxs)`.
This is a native handoff, not a bytecode loader or an APK target. The launch
fixture exercises it with real Studio boot data and a small compiled entry.
It does not replace the missing full Studio entry, Android wiring, or CLI.

The native launch profile optionally links a three-argument LAXIS
`studio-dispatch` alongside the zero-argument entry. The request boundary
passes length-delimited event, argument and edited buffer to native code.
The init reply must succeed before the session accepts later requests.
Those requests reuse the same environment, timer service and workspace;
argument allocations roll back on transport failure. This does not yet
supply Android JNI reply transport or compile the real Studio dispatcher.

### Linked Studio JNI

The Android cutover target must provide `laxis_studio_seed` via
`laxis_generate_workspace_seed` with `FIRST_STAGE` and the real
`NATIVE_ENTRY`. The app CMake then attaches the C JNI transport to
`lisp_studio`. Java supplies the app-private workspace and request bytes;
it does not supply an executable or choose a fallback. Startup publishes a
token only after compiled initialization and reply encoding both succeed.
Requests use the same token until the Activity's worker drains and closes
it. This transport does not replace the renderer, CLI or interpreter and
does not bypass the existing cutover build gate.

Use `laxis_generate_workspace_seed(... FIRST_STAGE PRODUCTION ...)` for the
app and CLI's shared build-owned Studio image. Production selects the actual
`view` and `dispatch` from the packaged source and emits no image on an
unresolved dependency. `NATIVE_ENTRY` is for explicit compile checks only,
not a substitute for production. The `laxis_add_studio_request_cli` component
routes `studio-request WORKSPACE [EVENT ARGUMENT EDITED ...]` to the same
entry as JNI. All requests in one invocation share a session. This component
also accepts `ide-task WORKSPACE LINKED_STUDIO_SOURCE PROJECT ACTION TARGET
PROFILE` for Terminal project tasks. It authenticates the source argument
against the linked Studio bytes, forwards data-only arguments to compiled
Studio, and emits the text report and its success/failure exit code. Mixed
Run uses the disposable interpreter worker; the ordinary Run command uses
the current native scalar execution lane. This is not a full release CLI:
standalone commands such as `run-compiled`, `git-run` and `call-task` still
need independent entry points, and project Build emits unlinked assembly.
The `ide-check WORKSPACE LINKED_STUDIO_SOURCE` command starts the immutable
linked Studio in a private scratch workspace, checks the initial view with
compiled LAXIS, and removes all scratch state before reporting success.
It does not check custom IDE source candidates or build an APK.
Run `test-android-studio-native-launch.sh --production-cli CLI QEMU_AARCH64`
against a statically linked ARM64 test executable with the production seed
to exercise this route under user-mode emulation.

### Isolated linked test execution

The native test prelude and session transport execute a verified, already
linked zero-argument test entry. Each invocation gets its own arena, timer
and event state, and bounded output capture. The LAXIS prelude handles
assertions and formats pass/fail results; the platform copies the result
and measures elapsed time. This does not discover, compile, or link a
workspace test. Studio's `host-test` remains blocked on that producer.

For build-owned tests, use `laxis_add_native_test_image` to produce the
ARM64 executable from an ordinary `.lxs` test source and explicit,
dependency-first source files. It accepts closed function declarations and
a test body. A literal `load` must resolve to an earlier supplied source
under the project root. Unsupported input leaves any existing image
untouched. This is a build-time producer, not the in-app compiler/loader.

### Bounded Studio link-object reader

The private LAXIS ET_REL reader validates the section, string, symbol and
relocation tables produced by Studio's AArch64 assembly build. It checks
bounds, disjoint stored ranges, ordered relocation sites and expected opcode
families. It does not authenticate provenance, apply relocations, link or
execute anything. The caller must retain the exact validated bytes.

To repeat the ARM64 probe without compiling a new Studio seed, pass the
existing normal release JNI object first, then any other real release objects:

```sh
bash compiler/laxis/build-studio-source-reader-assembly.sh \
  --elf-object-probe "$LAXIS_BOOTSTRAP" "$WORK/probe.S"
"$ANDROID_ARM64_CLANG" -static -Wl,--no-undefined "$WORK/probe.S" \
  compiler/laxis/standalone-proof/bionic-test-tls.S -o "$WORK/probe"
"$QEMU_AARCH64" "$WORK/probe" "$JNI_ASSEMBLY_OBJECT" "$STUDIO_SEED_OBJECT" "$CLI_ASSEMBLY_OBJECT"
```

The first object's denial checks mutate copies in private mappings only.

### One-object internal link proof

The private LAXIS local linker assigns RX, R, RW and zero-fill section
offsets with 16 KiB role separation. The bounded map is preliminary layout,
not ELF segment headers. Internal fixed-base patch words are checked for
range, width, opcode and alignment. Cross-object resolution, default-visible
interposition, GOT/PLT, dynamic fixups and all ELF publication are excluded.

The test fixture is generated from LAXIS data and is never executed:

```sh
oracle=compiler/laxis/tests/studio-elf-local-link-oracle.lxs
"$LAXIS_BOOTSTRAP" call-task "$oracle" studio-elf-local-oracle assembly > "$WORK/fixture.S"
"$LAXIS_BOOTSTRAP" call-task "$oracle" studio-elf-local-oracle link-script > "$WORK/layout.ld"
"$ANDROID_ARM64_CLANG" -c "$WORK/fixture.S" -o "$WORK/fixture.o"
"$NDK_LLD" --fatal-warnings --no-relax -z max-page-size=16384 -T "$WORK/layout.ld" \
  "$WORK/fixture.o" -o "$WORK/lld-oracle"
bash compiler/laxis/build-studio-source-reader-assembly.sh \
  --elf-local-link-probe "$LAXIS_BOOTSTRAP" "$WORK/local-probe.S"
"$ANDROID_ARM64_CLANG" -static -Wl,--no-undefined "$WORK/local-probe.S" \
  compiler/laxis/standalone-proof/bionic-test-tls.S -o "$WORK/local-probe"
"$QEMU_AARCH64" "$WORK/local-probe" "$WORK/fixture.o"
```

The compiled probe checks the expected offsets and patch words from the
fixed-base LLD oracle, plus deliberate range/alignment/unsupported cases.

### Ordered cross-object link proof

The cross-object profile only accepts an explicitly ordered vector of
separate validated objects; it does not read or select archive members. It
lays out every object per role before emitting private offsets and indexes
only nonlocal definitions by bounded exact names. A strong definition wins
over a weak one; among weak-only definitions explicit input order wins.
Duplicate strong definitions invalidate the unpublished maps. Local symbols
resolve by original object/ordinal. Default-visible definitions are deferred
unless asked for in a closed lookup; the numeric patch entry binds only local
or hidden targets. Missing weak and missing strong stay distinct. No dynamic
sections, executable mappings or output files are produced by this profile.

The tiny external-LLD oracle for this proof can be reproduced with final
`--no-relax` links at fixed addresses. The binaries are never run:

```sh
oracle=compiler/laxis/tests/studio-elf-cross-link-oracle.lxs
for name in a b c w; do
  "$LAXIS_BOOTSTRAP" call-task "$oracle" studio-elf-cross-oracle "$name" > "$WORK/$name.S"
  "$ANDROID_ARM64_CLANG" -c "$WORK/$name.S" -o "$WORK/$name.o"
done
"$LAXIS_BOOTSTRAP" call-task "$oracle" studio-elf-cross-oracle layout > "$WORK/cross.ld"
"$NDK_LLD" --fatal-warnings --no-relax -z max-page-size=16384 -T "$WORK/cross.ld" \
  "$WORK/a.o" "$WORK/b.o" "$WORK/c.o" -o "$WORK/cross-strong-oracle"
bash compiler/laxis/build-studio-source-reader-assembly.sh \
  --elf-cross-link-probe "$LAXIS_BOOTSTRAP" "$WORK/cross-probe.S"
"$ANDROID_ARM64_CLANG" -static -Wl,--no-undefined "$WORK/cross-probe.S" \
  compiler/laxis/standalone-proof/bionic-test-tls.S -o "$WORK/cross-probe"
"$QEMU_AARCH64" "$WORK/cross-probe" "$WORK/a.o" "$WORK/b.o" "$WORK/c.o" "$WORK/w.o"
```

The compiled probe compares known LLD words for `a+b`, `a+b+w`, `a+w+b`
and `a+b+c`, and checks duplicate rollback and deferred symbols.

### GNU regular archive prerequisite

The ordered archive profile uses independently pinned immutable source
spans. It checks GNU regular archive headers, bounded member/name ranges,
big-endian symbol indexing and actual selected-member definitions. A GNU
thin archive or inconsistent symbol claim fails closed. Earlier pinned
archives remain eligible as new strong unresolved names arrive. An unresolved
weak reference never requests a member. Repeating the same canonical archive
span does not repeat an already selected member. Numeric member order and
the private symbol index are the only outputs: unresolved imports are not
declared resolved, and no executable or extracted object file is written.

Repeat the narrow archived dependency-cycle proof with the pinned NDK tools:

```sh
oracle=compiler/laxis/tests/studio-elf-archive-oracle.lxs
for name in root alpha beta gamma optional; do
  "$LAXIS_BOOTSTRAP" call-task "$oracle" studio-elf-archive-oracle "$name" > "$WORK/$name.S"
  "$ANDROID_ARM64_CLANG" -c "$WORK/$name.S" -o "$WORK/$name.o"
done
"$NDK_AR" rcs "$WORK/A.a" "$WORK/alpha.o" "$WORK/optional.o"
"$NDK_AR" rcs "$WORK/B.a" "$WORK/beta.o" "$WORK/gamma.o"
"$NDK_AR" rcsT "$WORK/thin.a" "$WORK/alpha.o"
"$NDK_LLD" -r --why-extract="$WORK/why.tsv" "$WORK/A.a" "$WORK/root.o" \
  "$WORK/B.a" "$WORK/A.a" -o "$WORK/archive-order.o"
bash compiler/laxis/build-studio-source-reader-assembly.sh \
  --elf-archive-probe "$LAXIS_BOOTSTRAP" "$WORK/archive-probe.S"
"$ANDROID_ARM64_CLANG" -static -Wl,--no-undefined "$WORK/archive-probe.S" \
  compiler/laxis/standalone-proof/bionic-test-tls.S -o "$WORK/archive-probe"
"$QEMU_AARCH64" "$WORK/archive-probe" "$WORK/A.a" "$WORK/root.o" "$WORK/B.a" "$WORK/thin.a"
"$NDK_NM" -n --defined-only "$WORK/archive-order.o"
```

The selected layout order is root, beta, alpha, gamma. LLD's
`--why-extract` trace records the same three causes but may report a
nested cause before its caller. The AR probe also checks rejected thin,
false owner, stale pin and bad-index cases on private test bytes.

### Read-only Android dynamic import proof

The private dynamic-role proof accepts the observed Studio ARM64 JNI DSO
and Android PIE shapes, checks 16 KiB layout, RELRO and interpreter/SONAME,
and verifies the RELATIVE prefix and file-backed writable sites of the
recorded RELA/PLT metadata. It describes imports as ordinal, exact name,
binding and one checked libc.so/LIBC version or an intentional unversioned
weak hook. It can compare all these fields against a separately pinned
structural plan. It does not emit ELF, apply a fixup, load an image, or
promise the Android runtime has the imports.

The read-only native probe checks existing normal release files without
running them or copying their full contents into temporary files:

```sh
bash compiler/laxis/build-studio-source-reader-assembly.sh \
  --elf-dynamic-import-probe "$LAXIS_BOOTSTRAP" "$WORK/dynamic-probe.S"
"$ANDROID_ARM64_CLANG" -static -Wl,--no-undefined "$WORK/dynamic-probe.S" \
  compiler/laxis/standalone-proof/bionic-test-tls.S -o "$WORK/dynamic-probe"
"$QEMU_AARCH64" "$WORK/dynamic-probe" \
  "$STUDIO_DSO" "$STUDIO_DSO_IMPORT_PIN" "$STUDIO_PIE" "$STUDIO_PIE_IMPORT_PIN"
```

Supply independent import pins for the exact build, verified by digest
alongside the artifact digests before running the probe. Do not generate
expected pins by parsing the candidate with the verifier. For a known
reference artifact, use NDK `llvm-readelf --dyn-syms --wide` and
`--version-info --wide` and verify the referenced provider/version. The
probe's private DIP1 transport is four ASCII magic bytes, a little-endian
u16 role (1 DSO, 2 PIE), and a u16 count. Each undefined symbol except the
null ordinal is recorded in dynamic symbol-table order as u16 ordinal,
u16 name length, u8 ELF binding, u8 version index, u8 library (1 libc.so,
0 none), and the exact name bytes followed by NUL. The probe checks the
entire expected typed sequence before testing private-copy type, version
and stale-name mutations. Trailing or incomplete pins are rejected.
Previous normal and 87d580a staged builds have 56 DSO and 74 PIE rows;
the de7cf7a staged build has 56 DSO and 76 PIE rows, adding
`getcwd@LIBC` and `syscall@LIBC`. This is not a loader, authenticity
claim, or Bionic startup verification.

### Pinned Android startup objects

The independent CRT reader accepts only these exact ARM64 Android API 26
inputs from NDK 27.2.12479018 (r27c):

| Role | NDK file | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| JNI DSO begin | crtbegin_so.o | 3648 | 3e6502f6919545f500e1fd2e81bdae15c2169fa2225e1369598c96af00dbeedd |
| JNI DSO end | crtend_so.o | 840 | 60ac71634f21a7b2ba70e0c60deaaeee2058f4aa06b7000dc63677771a87c3b6 |
| CLI PIE begin | crtbegin_dynamic.o | 3784 | d321f673376bf93df2052b0a59d9732fdcf209248153c810ea621c0b45627d24 |
| CLI PIE end | crtend_android.o | 840 | 60ac71634f21a7b2ba70e0c60deaaeee2058f4aa06b7000dc63677771a87c3b6 |

Only the ordered role pairs 1/2 or 3/4 are valid. Both end files have
identical bytes; their identities derive from the requested role pair.
Verify typed section metadata and the six DSO or five PIE PREL32
unwind records without relocating, executing, or changing the inputs.
This leaves the general ET_REL policy unchanged and does not establish
the final image's GNU BTI/PAC properties or verify Bionic startup.

Compile the focused proof with the existing assembly builder's
--elf-android-crt-probe mode and link with bionic-test-tls.S using the
ARM64 NDK compiler and -static. Pass the four CRT paths in the table
order to the resulting QEMU probe; it tests the real pinned bytes,
swaps, truncation, and private mutations.

### Private no-export CLI metadata

The CLI PIE table constructor takes an independently authenticated DIP1
role-2 import receipt, not a candidate ELF. It first checks complete,
contiguous, unique typed records, bounded exact names and provider/version
requirements. It creates private packed native tables only after the
entire receipt and output span pass. It supports the observed single
versioned libc.so provider and the two intentional unversioned weak
hooks. No exports, alternate providers, or unknown weak hooks are
accepted by this narrow profile.

Output begins with eight 64-bit words: total bytes, string-table offset
and size, symbol-table offset, version-table offset, GNU hash offset,
version-need offset, and total symbol count including null. The string
order is deterministic but need not match LLD's order. No-export GNU hash
has one empty bucket and bloom word, and no chains. No program/section
headers, dynamic addresses, GOT/PLT, fixups, loader or APK are created.

Build with --elf-pie-tables-probe using the assembly builder, link that
small probe statically with bionic-test-tls.S, and run it under ARM64
QEMU with an independently pinned CLI import receipt. The probe writes
only the private output to stdout. Compare decoded symbol, string and
version-need records with the same exact build's readelf reference, and
compare version and GNU hash bytes directly.

### Private JNI export-name GNU hash

This focused DSO profile consumes a separately authenticated DEH1 export
receipt, never an ELF or a table of executable addresses. Its little-endian
header contains four ASCII magic bytes, a u16 role (1), u16 count, u16 first
ordinal (57 for the pinned 56-import DSO profile), and zero u16 reserved.
Each row has u16 source ordinal, u16 name length, ASCII name, and NUL.
The names must be distinct and include all five platform JNI entry names.
Names sharing an eventual address are separate exports.

The private constructor builds the observed GNU hash shape, using stable
input order within each bucket. It also makes an explicit source-to-dynamic
ordinal remap. A bounded private index detects duplicates; output is not
published until the whole receipt, capacities, and disjointness pass.
It does not assign symbol address or size, emit dynsym, emit an ELF, or
change the default release build. The caller must pin the exact receipt
before passing it in; neither this constructor nor its fixture sets policy
for a future release's exported names.

Build with --elf-dso-gnu-hash-probe using the assembly builder and link
with bionic-test-tls.S using the ARM64 NDK compiler and -static. The
QEMU probe receives only the pinned DEH1 file and returns four u64 header
words (total bytes, hash offset, hash bytes, remap offset), followed by
private GNU hash bytes and packed u32 remap entries. Compare the hash bytes
with the same independently identified artifact; a test in which source
order is changed should compare each name lookup and the stable remap.


### Read-only Editor dynamic role proof

The Editor DSO is a separate DIP1 role (3), not a relaxed Studio DSO.
It verifies its two 16 KiB RX/RW loads, read-only notes, non-executable
stack, RELRO, no interpreter or entry point, exact Editor SONAME, libc
provider and PLT-only relocation layout. It requires unique, defined
global functions for both Editor JNI entries and the LAXIS delimiter
scanner, with each full span in a file-backed executable section/load.
All four typed imports must match a separately pinned owner-approved
DIP1 file. This is structural verification, not execution, source
attribution, or a claim that the APK installs.

```sh
bash compiler/laxis/build-studio-source-reader-assembly.sh \
  --elf-editor-role-probe "$LAXIS_BOOTSTRAP" "$WORK/editor-role.S"
"$ANDROID_ARM64_CLANG" -static -nostdlib++ -Wl,--no-undefined "$WORK/editor-role.S" \
  compiler/laxis/standalone-proof/bionic-test-tls.S -o "$WORK/editor-role"
# Verify independently approved hashes of EDITOR_ELF and EDITOR_IMPORT_PIN first.
"$QEMU_AARCH64" "$WORK/editor-role" "$EDITOR_ELF" "$EDITOR_IMPORT_PIN"
```

The pinned de7cf7a Editor ELF has SHA-256
`232148b404fb853fe10b161234b7553a761474ebdc78cffdfb4c24d4946e7d7c`.
Its 63-byte DIP1 pin has SHA-256
`cd5a28a775e56fbdae3de752dd11efc5705fa1e817c157f3335f026d289044d4`.
Independent NDK llvm-readelf symbol/version reports identify ordinals
1–4 as malloc, free, memmove, and memcmp (GLOBAL, version index 2,
provider libc.so/LIBC). Do not calculate the expected pin from a
candidate being verified. The CLI exits 0 on success; 20 means bad
arguments, 21 an unavailable ELF, 22 an invalid pin frame, 23 an invalid
Editor shape/owner, 24 an import-pin mismatch, and 25 a teardown failure.
This profile is opt-in. The default Gradle role checks are unchanged.

### Isolated indexed timer storage

The private LAXIS timer storage proof uses 742,272 bytes per explicitly
supplied zeroed owner. It supports 10,000 live rows with a stable slot
free chain, a heap keyed by (due time, original registration ID), and a
bounded ID index using backward-shift deletion, not persistent tombstones.
The rows reserve opaque numbers; they do not represent rooted callbacks.
Preflight validates delay/ID bounds, destination disjointness and periodic
deadline overflow before publication. A failed drain can end without
fast-forwarding the clock; nested and over-budget drains are rejected.

The focused ARM64 probe schedules 10,000 periodic rows; it checks all
100,000 private invocations in ten stable rounds and rejects an additional
one, then verifies capacity reuse, wrapped index collision deletion,
one-shot retirement, and clock/deadline/ID errors. Compile with the
assembly builder's --timer-index-storage-probe mode and link only the
probe statically with bionic-test-tls.S. This is not a production Studio
attach, a callback/rooting proof, a wall-clock scheduler, or an arena
capacity change.

### Private timer sidecar lifecycle

The isolated sidecar validates a serialized caller's owner/arena identity
and exact role-specific layout before requesting one 742,400-byte
anonymous read/write mapping. The caller supplies its own disjoint
eight-word ledger and actual backing spans. The allocator publishes
attachment only once the indexed heap has initialized; failed setup
immediately retires its mapping. A failed unmap quarantines the ledger so
the same serialized owner can retry the exact pointer and size without
exposing a queue, remapping, or double-releasing. Teardown must be called
by the serialized owner after guest execution has returned; it is not
a concurrent cancellation operation.

The --timer-index-sidecar-probe assembly-builder profile exercises real
ARM64 mmap/munmap across representative Studio, Test, Mixed and boxed Run
owner shapes, with fault injection for map failure, dirty mapped storage,
and unmap failure before and after attachment. None of these lanes is
switched on in production here. This slice does not implement callback
roots, invoke or replay guest code, or enlarge any arena.

### Private rooted timer drain adapter

The opt-in adapter adds a nonmutating due-row snapshot and versioned
per-sidecar callback/argument root slots. A live immutable owner and exact
arena identity are necessary to access an active root. Nested drains and
sidecar retirement are rejected while a drain is active. The adapter waits
before changing the queue, then retires or reschedules the timer before
invocation; invocation-time arity and returned condition status remain
the native callable boundary's responsibility. The two transient roots
are cleared on the ordinary return or negative status path. A trusted
unwind owner can abort only the exact active extent token.

The --timer-index-drain-probe profile exercises same-deadline order,
cancellation and insertion from the callback, clock wait failure,
native negative statuses, explicit unwind and root/extent removal using
private LAXIS test leaves. The --timer-index-drain profile assembles
against the existing native callable and monotonic clock leaves without
adding default wiring. No owner adopts the adapter in this slice. No
collector scans these slots yet, and a real platform nonlocal unwind
which does not call the abort hook has not been tested or enabled.

### Real boxed restart crossing (test-link only)

The --timer-index-restart-probe source-reader profile builds a test-link
overlay. Combine it with the normal linked Studio selection/restart
objects in a disposable ARM64/QEMU test executable, using these three
linker wrappers only in that executable:

- laxis_reader_owned_timer_after
- laxis_reader_owned_timer_advance
- laxis_reader_boxed_restart_retire_result

The wrapper uses the actual boxed native apply and restart transport,
not the synthetic status leaves of the smaller drain probe. It checks
callback and argument roots before and after the real apply, verifies
the originating target and the exact clause and argument payload survive
drain cleanup, and retires its sidecar before ordinary child disposal.

Feed native-timer-sidecar-restart-outer.lxs and
native-timer-sidecar-restart-inner.lxs as two run-mode requests in a
disposable Studio workspace. The first request expects (42 1): the
nonmatching inner restart is crossed, the outer handler receives 41,
and the next queued timer runs in the same child. The second expects 1:
the actual callback's inner restart handles its transfer and returns
42 while its roots are still active. The wrapper rejects the request
if any expected cleanup or root assertion fails. Require two ROOTED
witnesses on stderr, one per child, so stock-route output alone cannot
pass. This proves native status-carrying restart cleanup, not platform
longjmp, GC, or default Studio timer integration.

### Boxed indexed timer owner lifecycle candidate

The --boxed-indexed-timer-owner profile compiles a private owner with an
unchanged stock boxed worker prefix, followed by its timer receipt and
sidecar storage in the same anonymous mapping. It accepts candidate
activation lanes 2 (timers) and 3 (timers with restart) only. Existing
stock frame/row, arena initialization, timer ABI and restart activation
are used; no other mode or environment is accepted. A caller-owned
serialized receipt accounts for the complete map before setup can fail.
Once poisoned by a failed retirement, it can only retry exact retirement,
not publish a queue or start a new owner. The embedded sidecar cannot be
unmapped separately, and active extents prevent owner retirement.

The --boxed-indexed-timer-owner-probe profile links against the actual
stock ARM64 worker and boxed restart archives (without the CLI main).
It checks both real layout variants and lifecycle faults with exact
mmap/munmap accounting. This profile does not select indexed timer
imports, execute a guest request, or replace any normal owner's
constructor or close. The next gated slice must attach and retire
this owner inside the exact boxed selection call boundary before choosing
the sidecar as the guest route.

### Opt-in boxed indexed timer routing

The separate --boxed-indexed-timers-abi and --boxed-indexed-timer-route
profiles produce an optional boxed test link. Link them together with
the six owned timer symbol wraps (after, every, cancel, clock, advance,
run) and the disposable_timer_value wrap. The sealed import catalogue
keeps its existing IDs, arities and authentication checks; both the
direct calls and the fixed first-class descriptors target the guarded
route in the opt-in link. A marked but invalid owner never falls back
to the old queue. The ABI explicitly selects the indexed owner only
for disposable boxed lanes 2 and 3. Other lanes use existing owners.
The optional route preserves the current 64-live public limit.

The candidate still runs inside the existing validated activation and
W^X transitions, copies the native result or condition back before
closing the full allocated child mapping, and uses the same restart
transport and monotonic clock leaves. Normal build scripts do not
select the opt-in profile. This is not a switch for the Studio Console,
the ordinary Mixed worker, Test, or an Android install, and it does
not increase the boxed arena or claim capacity- or GC-parity.


The offline `--boxed-candidate-list-display-probe` emits a private native
display writer and a standalone ARM64 fixture. The input is a real flat
proper list in the exact phase-2 expanded candidate arena; this does not
grant a guest operation. It formats machine integers and inline UTF-8 text
with the Studio datum printer's spelling and escapes. It shares the
1 MiB byte ceiling, rejects other value kinds and overlong/cyclic spines,
and copies to the trusted output only when the complete representation
fits. It does not expose a list-shaped result in another arena, alter the
condition copy path, or wire display, event capacity, or default release.

The offline `--boxed-candidate-event-probe` reuses the native event policy over
a private 10,000-row ordered registry (240,040 bytes). Each active emission owns
its own 80,016-byte result mapping; there is no fixed 64-emission scratch slab.
The fixture uses opaque callback/value tokens and builds and checks ordinary
pointer-linked tag-2 conses. It is not a language arena, Studio binding, or
release payload. It verifies all 10,000 results and their order, ID re-use
avoidance after the capacity rejection, ID-box failure before publication,
and nested emission seeing a new subscription that the active outer emission
must exclude. Both skip subscriptions removed before invocation. Callback
failure exits through the normal scratch-retirement path and restores depth.

The separate offline `--boxed-candidate-event-owner-probe` binds that registry
to an exact live large-arena receipt and generation with its own disjoint
mapping and immutable backlink. The trusted serialized owner must close the
registry before retiring the borrowed arena. Active emission depth prevents
closure, and stale or altered receipts cannot borrow or retry retirement.
Allocation or initialization failure never publishes a borrowable registry;
failed unmap retains the exact sealed mapping for a later retry. The probe
simulates allocation and unmap failures, injects a stale in-map seal, and
sets the actual event-policy depth for the active-close check without yet
executing authenticated language callbacks.

The separate offline `--boxed-candidate-event-adapter-probe` selects the exact
shifted worker geometry instead of a standalone arena capsule. Its hidden
on/off/emit entries use candidate-local symbol, closure, ID, and result
handles. Registration verifies descriptor provenance without demanding
unary arity; emit checks arity and preserves an already-raised callback status.
The fixture uses the native value allocator/cons, exact shifted lease and real
`bcv_invoke_one` through the native closure frame. Compiled callbacks read
and change a mutable captured cell; a later emission observes the changed
value. It also checks deferred arity, unchanged raised condition and its
fields, wrong topic/type/epoch, and removal/addition during emission while the
result remains a proper list. Catalogue lookup still uses a fixture implementation. This does not link the production
catalogue or Studio dispatch.

The private event failure boundary uses the existing native event-condition
projector and distinguishes its own arity error from errors returned by a
callback. It copies encoded raised conditions through the bounded transfer
before retiring the event map and then the child. Failed retirement restores
both parent arena cursors, preserving the existing parent values and allowing
an exact retry while the child remains sealed. The fixture injects each
retirement fault separately, then verifies the copied condition in the parent
after unmapping the child. The private child-retirement seam is still
fixture-owned; this is not a switch of the Studio route.

The separate offline `--boxed-candidate-event-image-probe` exercises the
producer's actual paired and protected compiler catalogue with the normal
sealed-image stage. The event owner holds a non-owning reference to that
view and uses separate four-word admission and invocation witnesses for
each depth. Unbound, altered phase, foreign generation, and interior
descriptor uses are rejected. The callback comes from the staged compiler
image, not the fixture's own code or descriptor; it observes two different
values of a mutable lexical cell. The fixture closes the event owner before
retiring the view. Local test activation still supplies the expanded child
storage; no stock dispatch or compiler import privilege is changed.

The separate `--boxed-candidate-events-abi` and
`--boxed-candidate-event-service-probe` pair runs a real compiled guest
against the expanded worker. The event-only proof admits direct import IDs
20–22 and existing symbol interning ID 6 in addition to the non-service
base; it remaps only those three event service entries and keeps timer,
restart, and first-class service capability imports denied. The event
locator in the shifted worker is disjoint from the timer reservation and
holds a backlink to a separate owning receipt, never a guest address.
Guest code registers a captured callback and sees its proper ordered list,
unregisters it and observes an empty second emission, then the fixture closes
events before releasing the expanded worker and sealed image. This profile
is not selected by the installed Studio route.

The private compiled-guest event probe can also inspect the child result just
before the unchanged parent transfer. It checks every cons and result, not a
formatted substitute. Two stable captured callbacks produced 10,000 ordered
items in the child (5,000 of each value) using 32,022 arena slots when the
guest registered ten callbacks per loop step. A register-one-per-step guest
fit 8,186 items (32,766 slots); the next item exhausted the 32,768-slot arena.
The compact typed parent still transfers 512 items but rejects 513 or more
with the same inputs. That is a distinct transfer limit, not a limit on the
event registry. The 10,001st registration produces the exact language error
without changing the 10,000-row registry or consuming an ID. A compiled
reentrant callback also verifies the outer snapshot skips a removed
subscriber and excludes a newly added one while the nested emission sees it.

The separate `--boxed-candidate-event-values-abi` and
`--boxed-candidate-event-callable-probe` pair extends only that private
event lane with first-class import IDs 27–29. Three fixed read-only service
descriptors give event aliases identity and arities 2/1/2. Dispatch recognizes
only those exact aliases or authenticated guest closures in the current
sealed native image. `apply` validates the complete proper tail before
dispatching, preserves prefix order, and rejects improper or oversized
arguments. Actual compiled fixtures cover indirect and `funcall` calls,
`apply` with a nonempty list and prefix, a unary event alias that removes
itself when used as a callback, and exact wrong-arity/improper-tail statuses.
No stock or joined direct-service profile opts into these bindings.

The separate `--boxed-candidate-joint-callable-abi` and
`--boxed-candidate-joint-callable-probe` pair extends the private joint
profile only with the first-class timer/event factories (26/27) and
shared indirect call/apply (28/29). Both locators must independently
validate and describe the same worker, owner and generation before the
dispatcher classifies a handle by its exact descriptor. Opcode zero
is valid. Compiler-issued closures still require their image witness.
The direct-only joint, event-only, timer-only and default profiles do
not pick up the joint callable resolver.

The focused ARM64 replay schedules through `funcall`, advances
through `apply`, emits through a captured event alias inside the
timer callback, and reads the clock through a zero-argument alias.
It also preserves nested-advance and deferred callback-arity errors
and retries poisoned service teardown without rerunning the callback.
The joint callable profile also validates exact aliases from either
family at registration, then checks unary arity at invocation. A timer
can call the immutable `off-event` alias and an event can call
`cancel-timer`; unrelated descriptors remain denied. Both paths keep
their existing callback ownership, error projection and cleanup.
This does not add expanded restart imports or production routing.

The separate private `--boxed-candidate-joint-restart-abi` and
`--boxed-candidate-joint-restart-probe` pair attaches the existing compiled
LAXIS restart policy to an exact expanded worker and sealed catalogue. The
restart locator is separate from the event/timer locators, and the five guest
imports cannot address it or expose a private transfer record. The expanded
tag-53 record carries nonlocal control only within its sealed child; it is
not copied as a condition or exposed to the parent. Introspection metadata
is omitted only for the trusted private implementation closures, not for
guest functions or the default ABI, because the old metadata allocator is
bounded to compact arenas.

Native fixtures drive a timer into an event callback that invokes a restart,
verify active restart names and lookup, propagate the exact wrong-arity
condition, and verify that the two scheduler roots and restart scope are
idle before teardown. The high-arena case verifies an authentic tag-53
record above handle 16,384. No default Studio route selects this profile.

Use the paired opt-in `--boxed-candidate-joint-restart-callable-abi` and
`--boxed-candidate-joint-restart-callable-probe` to validate first-class
timer/event values in that same expanded restart owner. These add only the
authenticated joint alias factory and bounded indirect-call/apply entries
(IDs 26–29) to the direct restart probe. An emitted timer/event alias still
borrows both the timer and event owners in the exact child generation; the
restart scope has its own existing typed locator and status range. The
scenarios in `native-boxed-candidate-restart-callable-source.lxs` exercise a
timer calling a captured emit alias to reach an active restart, bad restart
arity, and binary alias registration followed by deferred callback arity.
Neither these flags nor the direct-only restart probe selects the default
Studio path.

### Separate Linked Build profile

Configure the ARM64 Studio build with `LAXIS_ENABLE_STUDIO_PROJECT_LINKED_BUILD=ON`
and `LAXIS_ENABLE_STUDIO_JOINT_CALL_TASK=OFF` to opt in on the regular joint
Studio owner. Do not combine this profile with the named Project profiles,
Console assets, or the selected Conditions owner. Default builds are unchanged.

In the enabled profile, **Project commands → Linked Build…** builds explicitly
declared, saved sources for the bounded native compiler catalogue. **Rebuild
all** starts unchecked. The Build report distinguishes new compilation from
reuse of the same saved inputs. Linked Build keeps its result as data in the
current Studio session; it does not run code, publish an executable, or
replace ordinary Build or Project Run.
