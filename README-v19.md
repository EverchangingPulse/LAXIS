# Native Lisp v0.19 — metaprogramming foundation

This release continues v0.18. Original source, compiler, Android IDE, project
system, assistant, Git, terminal, build kit and tests are retained. For the
inherited IDE and APK workflows, see README-v18.md. APK output is now
`native-lisp-studio-v19-debug.apk`. The previous signing key is reused by the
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

The new library includes context-sensitive macros, explicit slot policies,
operatives, staged bytecode, restricted partial evaluation, around advice,
structural rewriting, programmable source passes, type-tag elaborators,
contracts, finite-sample properties, dialect descriptors, reflection, generated
macros, compile-time reflection, module transforms, explicit effects and CPS,
polynomial differentiation, gateway bindings, schema generation, state-machine
coroutines, cleanup, lint rules, structural refactoring and composable lenses.
Many are deliberately limited foundations, not full implementations of the
advanced original specifications. Arbitrary native FFI, GPU kernels, custom
native layouts, automatic lexical hygiene, full type-system extension,
full continuations, source-mapped macro debugging and transactional hot reload
remain pending. Read the guide before relying on any feature.

## Build and test on Termux

```sh
pkg install clang cmake ninja boost-headers git ca-certificates
cd ~
unzip ~/storage/downloads/native-lisp-v19.zip
cd native-lisp-v19
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v19-debug.apk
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
runtime remains available. The file build's static macro environment is
file-local; ordinary load forms are not executed there.

Library images are NLIR2: regenerate NLIR1 artifacts with
`scripts/compile-libraries.sh build/lisp`. NLIR is pre-parsed data, not native
machine code. All original sources are retained for editing.

For the explicit macro phase limitations, safety model and complete examples,
consult the bundled meta guide. The scope file is Lisp data, not a claim that
all requested metaprogramming systems are complete.
