# ARM64 native bootstrap qualification (emulated)

Candidate CLI and Studio comparison build: ef2c9fb. All 24 original smoke cases listed below were run independently in the interpreter, native CLI, and native Studio. CLI and Studio artifacts matched byte for byte. This is not a full language or device pass.

| Row | Symbol | Result |
| --- | --- | --- |
| 0 | `anchor` | exact pass |
| 1 | `center` | exact pass |
| 2 | `bool?` | exact pass |
| 3 | `consp` | exact pass |
| 4 | `f64?` | exact pass |
| 5 | `first` | exact pass |
| 6 | `i64?` | exact pass |
| 7 | `listp` | exact pass |
| 8 | `mapcar` | exact pass |
| 9 | `nil?` | exact pass |
| 10 | `null` | exact pass |
| 11 | `pair?` | exact pass |
| 12 | `remove-if-not` | exact pass |
| 13 | `rest` | exact pass |
| 14 | `text?` | exact pass |
| 15 | `graphics-capabilities` | exact pass |
| 16 | `device-capabilities` | exact pass |
| 17 | `device-call` | exact pass |
| 18 | `nil` | exact pass |
| 19 | `true` | exact pass |
| 20 | `false` | exact pass |
| 21 | `+` | exact pass |
| 22 | `-` | exact pass |
| 23 | `*` | exact pass |

The Android NDK built the shared Studio runtime and CLI with the independent native compiler enabled. Android packaging and physical validation were not performed.

Full candidate CTest with the 1ae6d70 bootstrap: 39/51 passed. Failures: core, ide, git_panel, meta, meta_advanced, indexed_data, advanced_collections, macro_isolation, ide_reload, laxis_project, project_source_discovery and project_snapshot. The core failure also reproduces on the untouched reference. Git fixture execution under QEMU failed to start. No gate was disabled.

From b9df7e4, the original laxis-cond-expand definition emits and loads a native artifact; the two-clause example returns (if false 1 42). The whole bundled collections library then fails at the vector-length binding initializer. The first failures in the remaining project sources are alien-equal? and dictionary-get; Studio application source exceeds the current 64 KiB transport bound.

## Follow-up native project checks

- The subsequent comparison batch matched 18/24, giving 42/48 exact. The remaining six cases involve nested definitions, assignment, or typed definition scopes.
- All 12 original collection emptiness predicates now emit artifacts accepted by the independent verifier. The vector case returned `(true false)`, and both linked-list reversals returned `(3 2 1)`.
- The original `alien-equal?` standalone definition now compiles and returns `(true false)` on equal and unequal samples, without changing its recursion. The full Alien Git library still requires callers such as `alien-member?`.
- The unchanged `src/main.lxs` now compiles and loads on the ARM64 candidate. Its native output reports all five runtime checks true, with final value `true`.
- Full collections still reaches an unsupported set-algebra compile route; full Studio source transport and Android packaging are unqualified.
