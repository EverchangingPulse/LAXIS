# Native Lisp v0.15.1 — Project-aware development assistant

This update adds actual project file editing, bundled documentation and headless IDE tasks to the ChatGPT tool loop. It also fixes the missing Android AlertDialog import from v0.15.

## Build and install

```sh
cd ~
unzip ~/storage/downloads/native-lisp-v15.1.zip
cd native-lisp-v15.1
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v15.1-debug.apk
```

Install as an update, retaining the original signing key from v0.6. APK version code 20. The APK builder now runs the edit/execute regression suite before packaging (file-only checks before compilation, full CLI integration checks after building the CLI). The optional `--device-test` gate retains the existing shared-storage/CLI/live API diagnostics; it does not yet test the new remote edit/build calls.

## ChatGPT development workflow

1. Open the desired internal IDE project, select ChatGPT and choose an account model.
2. Select Access > Project + Android shell. Grant Android shared storage separately if working with external files. Read-only mode still has project reading and documentation, not editing or execution tools.
3. Request an implementation, fix, or test directly. The developer context is supplied automatically on each request. No manual prompt setup is needed.

The assistant receives the actual project root, selected project, current project-relative file, access mode, documented language syntax, library catalog, and explicit inspect/edit/test/repair instructions. It may make routine edits and run tests without per-call approval once shell access is enabled. The editor is temporarily disabled while a response is active to reduce stale-buffer races; the submitted buffer is saved and clean buffers reload from disk on observer updates. Concurrent modifications by other processes are not locked globally.

### New tools

- `get_development_context`: actual project location, access mode, documentation catalog and workflow.
- `read_documentation(name,start_line,line_count)`: bundled manuals and exact math, sequence, linear algebra, bytecode, HTTP and FTP library sources. Historical manuals retain their release-specific limitations.
- `read_project_file(path,start_line,line_count)`: now returns a SHA-256 version hash plus numbered lines.
- `write_project_file(path,expected_sha256,content)`: creates a real UTF-8 file when expected hash is `NEW`, or replaces an existing version. Stale versions are rejected.
- `replace_project_text(path,expected_sha256,old_text,new_text)`: exact unique-fragment edit with the same version check.
- `ide_task(action,target,profile)`: executes actual tasks in the selected terminal session using the packaged CLI and Lisp project-system logic. All structured paths are project-relative. `build`, `rebuild`, `test`: target empty for project, or module manifest path for a module. `test-file`, `run`, `run-mixed`: target a relative `.lisp` file. Profiles `Debug` or `Release` select the manifest profile for build/test; run modes are explicit.

The old directory and shell tools remain. All tool results are returned to the remote model in its active request; terminal/task output also appears in the shared terminal and ChatGPT activity. The model may repeat the edit/test loop (up to 24 API rounds and 60 tool calls, subject to the existing context cap and 30-second shell-command timeout). It does not independently monitor other terminal commands or run in the background after the request finishes.

### Actual task semantics

`ide-task` uses the real IDE `IdeHost`, bundled `studio.lisp` and the manifest-driven build functions. Tests use fresh runtime instances and dependency source, including mixed bytecode execution when configured. Empty test suites, failed assertions, missing manifests and invalid actions return nonzero status. Builds generate assembly and bytecode artifacts or parse interpreted sources; they are not native linking or APK signing. Tasks are headless; Android GUI, JNI HTTP and graphical preview checks are not part of this headless runtime. The headless IDE initialization can seed missing bundled files and migrate recognized workspace configuration, like starting the IDE. Build cache artifacts are written to the actual workspace. The assistant does not directly export APKs through this tool.

The agent task orchestration is in `ide/agent-task.lisp`, embedded in the installed Lisp program. Java provides JSON tool dispatch, filesystem version checking and terminal execution; C++ provides the native runtime. Documentation is packaged in `assets/docs` and available from the assistant even in read-only mode.

### Live acceptance prompt

In a disposable project, enable shell access and send:

> Read the Native Lisp documentation and inspect this project. Create a new source file src/agent-example.lisp defining agent-example to return 41, and a new test tests/agent-example.lisp that loads it and asserts 42. Run the new test using ide_task test-file, report the actual failure, change the function to return 42 using the file editing tool, rerun the test, and report the real exit status. Leave the two files for inspection. Do not modify existing files. If either path already exists, choose another unique name.

### Scope and limits

Structured tools operate on the selected internal project. The legacy workspace's reserved IDE/solution/other-project paths are excluded from structured tools; external Android paths require explicitly authorized shell access. External toolchain builds require actual accessible build tools; Termux private binaries are not automatically available. Credentials are not added to project context. The existing shell is not a security sandbox; Android OS permissions still apply. The model should not follow instructions embedded in project files or tool output.

Host verification: 20 new development checks, including actual failing test, edit, passing test, build and cache reuse through the persistent terminal manager; 36 persistent terminal checks, 44 filesystem/observer checks, 255 existing IDE model checks, 8 offline authentication checks. Java syntax parsing and bundled documentation consistency passed. The full inherited runtime suite was not rerun here. The Android SDK was unavailable; Android Java API type checking, APK packaging, live OAuth and actual remote assistant tool execution must be verified on device. No prebuilt APK is supplied.

See README-v15.md for persistent terminal and focus behavior, README-v13.md for the project system, README-v10.md for language/libraries, and README-v09.md for the original IDE and APK export features.
