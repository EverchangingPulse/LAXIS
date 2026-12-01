# Native Lisp v0.20 — extended macro infrastructure

This release continues v0.19. Original source, compiler, Android IDE, project
system, assistant, Git, terminal, build kit and tests are retained. For the
inherited IDE and APK workflows, see README-v19.md and README-v18.md. APK output is now
`native-lisp-studio-v20-debug.apk`. The previous signing key is reused by the
existing build script.

New core operations: `defmacro`, `macroexpand-1`, `macroexpand`, `macroexpand-all`,
`macro?`, `gensym`, quasiquote/unquote/splicing, `defoperative`, `compile-time`,
`with-syntax-context`, `syntax-context`, `function-info`, `class-info`.

New reusable Native Lisp library: `lib/meta.lisp`. Editable IDE copy:
`src/lib/meta.lisp`. Generated pre-parsed library: `compiled/meta.nlir`.
The high-level metaprogramming algorithms are Lisp; evaluator/reader/phase
primitives are in C++. The existing Java adapter only changes documentation,
version and shell launcher wiring; no new application-specific Java class.

**Full API and examples:** `android/app/src/main/assets/docs/meta-guide.txt`.
**Requirement-by-requirement scope:** `docs/metaprogramming-roadmap.lisp`.

The new library includes context-sensitive macros, inherited slot policies,
operatives, staged bytecode, restricted partial evaluation, around advice,
structural rewriting, programmable source passes, type-tag elaborators,
contracts, finite-sample properties, dialect descriptors, reflection, generated
macros, compile-time reflection, module transforms, explicit effects and CPS,
polynomial differentiation, gateway bindings, schema generation, state-machine
coroutines, cleanup, lint rules, structural refactoring and composable lenses.
Many are deliberately limited foundations, not full implementations of the
advanced original specifications. Arbitrary native FFI, GPU kernels, custom
native layouts, automatic lexical hygiene, full type-system extension,
full continuations, source-mapped macro debugging and full application hot reload
remain pending. Read the guide before relying on any feature.

## Build and test on Termux

```sh
pkg install clang cmake ninja boost-headers git ca-certificates
cd ~
unzip ~/storage/downloads/native-lisp-v20.zip
cd native-lisp-v20
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v20-debug.apk
```

The APK builder includes the new macro CLI checks and compiled-image tests.
`test-android.sh` includes the new CTest suite and CLI checks. Install as an
update to preserve existing workspace data. Use the existing SDK cache and
signing key. Full Android APK compilation and the live UI remain unverified
on the development host.

## Try it

```lisp
(defmacro add-two (x) `(+ ,x 2))
(defn sample ((x :i64)) :i64 (add-two x))
(sample 40)
```

Use the IDE's Compile menu to inspect the macro expansion or expand the next
paused debug form. Use `lbuild expand FILE` for static expansion, and
`lisp emit-arm64-macros FILE` for a file with macro definitions followed by
one native-compilable expression. IDE mixed execution tries expansion before
bytecode compilation of single-body typed functions. The old interpreted
runtime remains available. Single-file expansion remains file-local. Manifest builds use ordered compile-time
preludes from transitive dependencies and preceding source files. Ordinary load
forms and runtime initialization are not executed there.

Library images are NLIR2: regenerate NLIR1 artifacts with
`scripts/compile-libraries.sh build/lisp`. NLIR is pre-parsed data, not native
machine code. All original sources are retained for editing.

For the explicit macro phase limitations, safety model and complete examples,
consult the bundled meta guide. The scope file is Lisp data, not a claim that
all requested metaprogramming systems are complete.

## v0.20 changes

- Symbol macros, anonymous transformers, transformer inspection and generalized
  assignment expansion (`defsymbol`, `macro`, `macro-function`, `macro-transform`,
  `defsetter`). Compiler-call transformations use `defcompiler-macro` and
  `keep-original` during isolated static expansion.
- `syntax-quote` supports name-based automatic gensym with trailing `#` in a
  template. This is not full lexical hygiene; identifiers are still interned names.
- `defsyntax` supports tail ellipses for one pattern variable, literal syntax
  classes and optional guards. `let-macro`, `defattribute`, `with-attributes`,
  `defderive`, `with-derivations` and property-test shrinking are Lisp libraries.
- `register-slot-policy` installs inherited read and write policies used by
  ordinary `slot` and `set-slot`; `raw-slot` and `raw-set-slot` explicitly bypass
  policies. Construction and generic dispatch are not intercepted.
- `reload-functions` validates batches of ordinary interpreted function
  replacements, retaining references to original functions. `rollback-functions`
  restores the prior implementation using a receipt. No native invalidation,
  live frame migration, object migration or cross-thread transaction is claimed.
- The CLI and shell accept `lbuild expand SOURCE [SOURCE ...]`. Manifest builds
  use compile-time declarations in ordered dependency sources. Existing module
  fingerprints invalidate affected consumers when dependency sources change.
  There is no separate namespace/export enforcement or unrestricted phase loading.
- The IDE inspector and artifact builder use the extended static expander.
  New runtime operations are available in the existing IDE evaluator. No new
  application-specific Java class was added.
- Unmodified v0.19 workspace copies of `src/lib/meta.lisp` migrate automatically;
  customized copies are preserved. The editable IDE upgrade candidate is
  `ide/studio-v20.lisp` when the original is different.

Run `bash scripts/test-meta-extended.sh build/lisp` for the targeted suite.
This includes interpreter/compiled-image assertions, negative checks, ARM64
cross-assembly or device execution, and a real module build/cache fixture.
The original v0.19 guide remains below the new examples in the bundled guide.
