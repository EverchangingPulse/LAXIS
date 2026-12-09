# Independent LAXIS compiler source checkpoint

The LAXIS implementation is built alongside (not in place of) the original compiler. The Git ref `candidate7-reference` preserves the original Candidate 7 source snapshot. Earlier source-only batches below are historical; their counts describe compiler routes, not parity.

## Native bootstrap and ARM64 build

1. Build the unchanged reference without `LAXIS_PORT_SOURCE_DIR`. Build the bootstrap driver against its headers and `liblisp_core.a`:

   ```sh
   c++ -std=c++20 -O1 -I"$REFERENCE_SOURCE/src" \
     compiler/laxis/bootstrap-emit.cpp "$REFERENCE_BUILD/liblisp_core.a" \
     -pthread -o "$BUILD_WORK/laxis-bootstrap-emit"
   python3 compiler/laxis/bootstrap-native.py --direct \
     --output "$BUILD_WORK/laxis-port-compiler.hpp" \
     --report "$BUILD_WORK/bootstrap.txt" --jobs 4 \
     --legacy "$BUILD_WORK/laxis-bootstrap-emit"
   ```

2. Configure a separate ARM64 candidate build directory with the regular ARM64 toolchain options and both definitions below:

   ```sh
   cmake -S . -B "$CANDIDATE_BUILD" \
     -DLAXIS_PORT_SOURCE_DIR="$PWD/compiler/laxis" \
     -DLAXIS_PORT_BOOTSTRAP_HEADER="$BUILD_WORK/laxis-port-compiler.hpp"
   cmake --build "$CANDIDATE_BUILD"
   ```

   Use the host and guest toolchain flags your environment needs. The original CLI is not used as a fallback by the candidate. The existing verifier independently rebuilds reference words to authenticate images; these words are not the candidate's output. Compiler source files are never evaluated to initialize the candidate.

3. In a separate scratch directory, create `smoke.lxs` containing `(+ 40 2)`. Use the candidate CLI on ARM64 (or an ARM64 emulator) to run `eval '(compile-file "smoke.lxs")'`, followed by `eval '(load "smoke.lxc")'`. The latter must return `42`. To compile a C++ Studio verifier externally, use the candidate target's public compile definitions (especially `LAXIS_PORT_AOT`); linking the reference class layout against the candidate library is invalid.

The unchanged Studio source has booted from the native image under ARM64 emulation, and Studio’s real Build Project action emitted ARM64 assembly returning `42` for a disposable project. This is not qualification of the full language, all IDE features, the packaged APK, or a physical Android device.

### Resuming a long native compile

For local builds, set `LAXIS_AOT_CHECKPOINT_FILE` to an absolute path in a
private scratch directory and set `LAXIS_AOT_CHECKPOINT_KEY` to the SHA-256 of
the candidate CLI. Then run the usual `compile-file` command. Run the same
command with the same variables to resume after an interruption. If the
compiler or any source bytes changed, use a fresh checkpoint file.

The checkpoint contains source and cached native emission records. It is
not an executable. Resumed output goes through the same independent artifact
verification as a normal build. Keep the checkpoint private and delete it
when no longer needed. `LAXIS_AOT_CHECKPOINT_BATCH` optionally changes the
number of new declarations per checkpoint (1–512, default 64). Ordinary
builds do not read or write checkpoints unless enabled.

`bash tests/check-native-aot-checkpoint.sh /path/to/lisp [emulator ...]`
checks interrupted replay, byte-identical output, native execution, and
rejection of stale source and tampered checkpoint data.

### Native Studio live reload checks

The Studio entry's existing live apply/rollback actions compile only changed,
signature-compatible independent function definitions. A rejected update leaves
the previous runtime active. A native companion can be reloaded separately
through `IdeHost::reload_native_companion`: only already-loaded `src/lib/*.lxs`
units are accepted. Save its draft under `ide/modules/` with the same filename.
Module activation is in-memory and atomic; rollback does not edit the draft or
the installed startup sources. The API does not add an Android menu action.

The ARM64 fixtures are `tests/studio_native_hot_candidates.cpp` (preparation and
replacement protocol), `tests/studio_native_hot_dispatch.cpp` (real Studio
function reload and Build Project), and `tests/studio_native_hot_companion.cpp`
(actual math companion reload with an unrelated editor binding kept intact).
Compile them using the candidate ARM64 C++ toolchain with `-DLAXIS_PORT_AOT`,
`-Isrc -Icompiler/laxis/aot-host`, and the candidate `liblisp_core.a`.
The last two take unchanged `android/app/src/main/assets/studio.lxs`, its
authenticated `studio.lxc`, the repository's `lib` directory, and a new scratch
workspace, in that order. The fixtures do not access a live repository or
shell, or validate an Android device.

### Candidate Android assets

Use the candidate executable to stage the exact Studio startup and every bundled library:

```sh
python3 compiler/laxis/stage-native-android.py --jobs 3 \
  "$BUILD_WORK/native-apk-assets" -- "$QEMU_AARCH64" "$CANDIDATE_CLI"
```

Omit the emulator when already on ARM64. The destination must be new. A rejected Studio dependency or library leaves no staging directory. A successful stage supplies `native-startup/studio.lxc`, its exact source companions, and the `compiled/*.lxc` files, including the Assistant service image. Do not copy parser images (`.nlir`) from a reference APK into this candidate. Staging alone does not establish runtime parity, verify the Android package, or change the default compiler.

Before linking the final APK, run the packaged startup sanity check against that exact staging directory:

```sh
cmake --build "$CANDIDATE_BUILD" --target lisp_native_android_bundle_tests
"$QEMU_AARCH64" "$CANDIDATE_BUILD/lisp_native_android_bundle_tests" \
  "$PWD/android/app/src/main/assets" "$BUILD_WORK/native-apk-assets" \
  "$BUILD_WORK/native-apk-runtime-check"
```

The check compares the native and interpreted cold-start model, verifies the active layout, and enters the authenticated Assistant service without a network call. The runtime-check directory must be new. It is not a substitute for installing and testing on an Android device.

For the cloud build, the unsigned packaging step consumes the exact staging output, fresh DEX and resources, and the API-30 ARM64 JNI and CLI binaries. Use the existing verified Git payload when building the full Studio app:

```sh
python3 compiler/laxis/package-native-android.py \
  --resources "$APK_INPUTS/resources.ap_" --dex "$APK_INPUTS/dex" \
  --native-libs "$ANDROID_NATIVE_BUILD" --native-assets "$BUILD_WORK/native-apk-assets" \
  --build-tools "$ANDROID_BUILD_TOOLS" --readelf "$LLVM_READELF" \
  --git-payload "$VERIFIED_GIT_PAYLOAD" --output "$BUILD_WORK/LAXIS-Studio-native-unsigned.apk" \
  --runtime-check "$QEMU_AARCH64" "$CANDIDATE_BUILD/lisp_native_android_bundle_tests"
```

Packaging reruns the runtime gate, checks the ARM64 binaries and archive, and only then exposes the unsigned file. It never uses the reference APK's compiler binaries or parser images.

## Wiki dependency batch 01

Adds ten exact private Wiki routes covering traversal, deduplication, words and validation, with direct native map/filter/reduce callbacks. The original loader publishes only a completed validated snapshot. Eight subroutines in those paths remain open, so this is not full Wiki activation. The public source inventory stays 702/702. No builds or tests run.

## Root continuation 31

Writes the four remaining inventoried route names: independent native IR construction and ARM64 assembly emission, native-pass validation and the compiler pipeline. The verified lookup is bounded to i64 literals, literal addition and typed unary addition present in the trusted source snapshot. It rejects unprepared IR and macro expansion without invoking the old compiler. Source-route accounting is complete; general parity, private Wiki lookup, broader phase support and self-hosting are not established. No builds or tests run.

## Root continuation 30

Adds original coroutine source builders, bounded syntax guards, guarded staging routes, a resolved graphical Wiki bridge, and three inert macro declarations. Compiler staging fails closed until its independent IR provider is prepared; arbitrary staged eval and syntax guard evaluation are not used. The graphical bridge is source-only and still needs the private Wiki lookup closure and device verification. No builds or tests run.

## Root continuation 29

Adds nine exact guarded declaration routes and the original native transformer record for `defcoroutine`. Macro applications remain distinct from declaration coverage; the coroutine transformer still needs verified `meta-coroutine-sequence`. Preserves private Wiki key resolution source, which is not yet a full Wiki loader. Source only; no builds or tests run.

## Root continuation 28

Adds ten exact routes across lazy storage, parallel sequences, conditional expansion, and the Wiki wrapper. The optional checked host prepares the worker leaves and lazy-builder child before activation and does not compile them on dispatch. Wiki lookup still needs its private table/lookup dependencies, and general lazy macro invocation is open. Source only; no builds or tests run.

## Root continuation 27

Adds the original `control-compile` and six control source builders, protected `with-semaphore`, and the two inert control declarations. Generated forms are data, not evaluated during lowering. The control macro application path still needs prepared phase transport; source only, no builds or tests run.

## Root continuation 26

Adds the original ControlProcedure initializer and nine control operations. Preserve checked continuation calls, effect errors, and ordered construction of source data with fresh symbols. The open `control-compile` callee remains necessary for full activation. Source only; no builds or tests run.

## Root continuation 25

Adds exact specialization, partial evaluation, elaboration, inference, typed expansion, cache lookup, two IR traversal routes, and bounded macro trace. The exact meta partial-evaluation selector uses guarded integer dispatch; typed names resolve without generic eval. Macro trace expands only already-native non-operative macros. Source only; no builds or tests run.

## Root continuation 24

Adds checked inert declaration records for ten original macros. Ahead-of-time source replay can now authenticate the earlier template and the exact original traced, accessor and equality declarations in the same unit. General macro applications and dynamic phase work are still open; these routes do not execute templates through an interpreter at native activation. Source only; no builds or tests run.

## Root continuation 23

Adds the original symbolic derivative, three generated named transformations, two native directive lookups, and four property-testing functions. The optional checked host resolves the exact prefixed symbol selectors without executing arbitrary source. Named transformations and exact same-file projections are written; raw AOT transport of the original deriving/attribute declaration groups remains separate. Source only; no builds or tests run.

## Root continuation 22

Adds matching, instantiation, rule application and saturation routes, four original partial-evaluation functions, the checked differentiation entry, and separate admission of the original inert container template. The opt-in verifier uses its already-defined canonical integer dispatch for the original residualizer, not a generic interpreter evaluation. Differentiation still needs the original `meta-derive` callee. Source only; no builds or tests run.

## Root continuation 21

Adds exact EGraph signature, row rebuild, member traversal, representative extraction, insertion and match helper definitions. Adds the two named dependencies from Batch 20. The original matching recursion still requires the separate `egraph-match` callee. Source only; no builds or tests run.

## Root continuation 20

Adds nine exact EGraph definitions and checked admission of the original class declaration. Preserve original validation, graph revision updates, guarded recursive ownership, and dependency checks. The `egraph-signature` and `egraph-rebuild-row` callees are still open; this is not coverage of the entire optimizer module. No builds or tests run.

## Root continuation 19

Adds native named routes for the original four layout containers and two lazy-matrix operations, including five private matrix dependencies. The four reader forms already worked in the standalone pipeline: add the missing bounded AOT admission without a second parser or emitter. The optional host independently authenticates projected UI declarations and original sparse matrix helper calls. Also prioritize Batch 18 exact Promise and lazy-list records over generic linking. Source only; no build or tests run.

## Root continuation 18

Wrote the native Promise constructor/state-machine and budgeted forcing routes, the exact hygienic `delay` and `delay-force` declaration records, and the original lazy sequence constructors, predicate and take functions. The optional host authenticates the LAXIS-generated Promise programs before use, then links to those prepared programs rather than compiling the bundled functions at activation. Delay terminal invocation and full sequence-module coverage are not claimed. Source only; no build or tests run.

## Root continuation 17

Ten effect, continuation, coroutine, slot, and syntax-context definitions gained named source routes. Native closures keep the original captured values and mutable cell ordering; checked forwarded callables and runtime guards remain mandatory. No builds or tests were run.

## Root continuation 16

Ten original syntax matcher, template and schema definitions gained source routes. The optional prepared host defers only known lexical peer dependencies already authenticated within the unit and requires them before replaying another action. No claim is made for whole-module activation or parity. No builds or tests were run.

## Root continuation 15

Ten original metaprogramming toolkit, rank, merge and capture definitions gained named source routes. Native callbacks and guarded recursive edges preserve original evaluation order. No builds or tests were run.

## Root continuation 14

Ten original match, rewrite and pipeline definitions gained source routes with checked callback and recursive behavior. The native pipeline path preserves source order but is not claimed to have constant-stack tail recursion. No builds or tests were run.

## Root continuation 13

Ten original lens, typed record and syntax-predicate definitions gained native source routes. Owned lens callbacks retain source-order capture and verified operation identity; syntax and record values preserve the original representation. No builds or tests were run.

## Root continuation 12

Ten original metaprogramming helper definitions gained named native source routes. They preserve the original association, filtering, type decisions and distinct self-tail/returning recursion protocols. No builds or tests were run.

## Root continuation 11

Ten UI and meta definitions gained source routes. Six ordered UI declarations are emitted and authenticated as one mixed group so inheritance, the generic, and both methods stage together. The original host verifier is unchanged. No builds or tests were run.

## Root continuation 10

Ten original editor, higher-order, and layout definitions gained named source routes. Editor replacement preserves the cap and tail edge; closure factories embed their checked child code; layout wrappers call the prepared node binding. No builds or tests were run.

## Root continuation 09

Ten original matrix and editor definitions gained named source routes. These keep nested callback capture, prepared dependency identity, editor byte offsets, and original tail or non-tail recursion. Whole library loading and execution remain unverified.

## Root continuation 08

Ten original linear-algebra definitions gained source routes, including vector validation and arithmetic, dot and cross products, norms, and matrix-shape validation. Prepared module admission requires the recorded dependencies. The full unchanged linalg module and verification remain open.

## Root continuation 07

Ten original sequence definitions gained source routes, preserving callback checks, iterator ownership, and source-order tail calls. The AOT admission handles these named definitions when prepared with their dependencies, not every declaration in the original sequence module. No builds or tests were run.

## Root continuation 06

The source adds typed named emitters and bounded reader, macro, and phase forms. For the single-export phase module, LAXIS writes the child native artifact and the optional host overlay authenticates it before replay. The recorded program is installed through the existing lexical phase semantics without re-emitting child code during activation. No builds or tests were run.

## Root continuation 05

Two original rational arithmetic routes, five bounded syntax/macro routes, and three bounded definition phases were added. The compiler emits the source-origin payload; the existing verifier authenticates and activates the checked stock phase. No builds or tests were run.

## Root continuation 04

Four rational or complex arithmetic definitions and six bounded condition and restart forms were added. The origin serializer is shared with the existing catch/throw route, and the original verifier and runtime guards still govern activation. No builds or tests were run.

## Root continuation 03

This batch adds eight original complex-number definitions and bounded catch/throw. Complex constructor calls in dependent modules keep checked binding resolution and argument evaluation order. The closed catch/throw path writes the original source-origin payload and uses the existing checked saved-phase entry. No builds or tests were run.

## Root continuation 02

This checkpoint adds the original power wrapper, scoped macro inspection, and narrow authenticated saved-phase activation for literal compile-time addition, identity for/list, and a warning signal. It also accounts for previously written else and template &rest/&body routes. No build, test, or execution was run.

## Root continuation 01

The compiler source adds authenticated numeric imports for mod, gcd and power-step; guarded managed self-tail lowering for gcd and power-step; protected cleanup and bounded literal eval; and five original checked runtime calls. BATCHES.json records the routes and their limits. Dependencies for Force still need independent compilation; no fallback to the old compiler was added. This is a source-only checkpoint.

## Prior checkpoint record

# Independent LAXIS compiler source checkpoint

The integrated LAXIS source is cumulative through eight post-Checkpoint-2 batches. The base archive and each overlay are preserved separately. Changes are limited to the side-by-side port. The reference inventory contains 1,077 rows and 702 distinct symbols. No build, test, or execution verification was performed. No consolidated coverage count is claimed.

The file compiler entry is arm64-compile-file-port. It reaches the named-record and closed-expression routes. The separate arm64-plan-module-set entry plans literal module dependencies with an explicit source catalog. Its actions do not yet have an independent activation/serialization path for full original programs containing loads. The existing source-load runtime calls C++ compile_pair_program. No bridge to that path was added.

BATCHES.json names every affected file, Library ID, and operator range, and lists the changed compilation units reachable by direct source calls from each entry. These are source-level observations. Arity, operand shape, declaration shape, lexical shadowing and artifact format all constrain a route. The operator list is not a pass count. Existing scalar cond and typed bitwise work managed by the root is separate.

The snapshot includes the integrated .lxs source and unchanged reference manifest. The existing load-compiler.lxs names artifacts for a future build. Compiled .lxc files are excluded.
