# LAXIS engineering instructions

## Architecture

- C++ owns only the native runtime foundation: execution, compilation, memory management, native storage, low-level I/O and necessary primitives.
- LAXIS (formerly Native Lisp) owns standard-library abstractions, IDE logic, UI layouts, workflows, agent orchestration, routing, task continuation and high-level algorithms.
- Java/JNI is reserved for necessary Android platform integration. Justify any new Java class or native primitive; never move higher-level logic into C++ or Java as a build workaround.
- These rules apply to fixes as well as features.
- Follow existing Python/Scheme naming conventions; prefer descriptive names, small cohesive functions and SOLID design where applicable. Avoid explanatory comments in application code where clear naming and decomposition suffice.

## Project standard

- Every named LAXIS project, including the LAXIS source repository, requires a valid root `project.lisp` manifest.
- Register existing projects from their manifests; never manufacture placeholder source files or bypass manifest validation to make a Git checkout selectable.
- Keep declared entry points, source files, dependencies, profiles and tests consistent with the actual project.

## Reliability and safety

- Preserve the Android package identity and existing signing/data migration paths unless explicitly authorized to change them.
- Keep live IDE reload independent of the ChatGPT worker, conversation state and active request.
- Preserve token budgets, account/project isolation, explicit agent selection precedence and least-privilege delegation.
- Hardware capabilities are disabled by default and must respect both app and OS permissions. Do not silently upload peripheral data.
- Keep runtime, bundled Lisp source, compiled libraries and tests synchronized. Never disable a regression gate to make a build pass.
- Report actual test results and distinguish Linux host, Android SDK, physical hardware and live API verification.
- Never commit credentials, private signing keys, local workspaces, conversation journals or local build output.
- Do not force-push or rewrite repository history without explicit authorization.
