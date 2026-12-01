# Native Lisp v0.16.1 — Semantic Git commands and assistant edit review

## Semantic Git forms (v0.16.1)

The command is the head of the S-expression. `gitl` and the IDE Git tool already select Git, so do not prefix forms with `git`. A single apostrophe quotes a Lisp symbol, e.g. `'main`, `'src/main.lisp`, `'message`. It is not a string delimiter. Use double-quoted strings for values with whitespace or when a symbol cannot represent the value. Bare numeric limits are integers. The form is parsed as literal data and never evaluated as user code.

| Form | Git arguments |
|---|---|
| `(status)` or `(status 'short)` | `status --short` |
| `(status 'long)` | `status --long` |
| `(init)` | `init --template= -b main` |
| `(diff 'staged)` | `diff --cached` |
| `(diff 'unstaged)` | `diff` |
| `(add 'src/main.lisp "file with spaces.lisp")` | `add src/main.lisp "file with spaces.lisp"` |
| `(commit 'message 'Fix)` | `commit -m Fix` |
| `(commit 'message "Fix the parser")` | `commit -m "Fix the parser"` |
| `(log 'oneline 'limit 5)` | `log -n 5 --oneline` |
| `(log 'detailed 'limit 5)` | `log -n 5` |
| `(switch 'create 'feature)` | `switch -c feature` |
| `(switch 'main)` | `switch main` |
| `(remote 'verbose)` | `remote -v` |
| `(pull 'origin 'main)` | `pull --ff-only origin main` |

Log defaults to 20 one-line entries; limit is 1–1000. Remote operations default to origin. Raw flags, unquoted operands, unsupported forms and the old `(git ...)` wrapper are rejected, not silently passed through. Existing raw shell `git` is unchanged. The dedicated executor retains its existing stricter path, repository, remote and operation validations. Only the syntax shown here and in the Git panel is supported; this is not a full Git command language yet.

The system shell still needs the entire form as one argument. Use `gitl "(status 'short)"` or `gitl "(commit 'message \"Fix the parser\")"`. Shell double quotes can expand dollar signs and backticks; escape those for literal values, or enter the unwrapped form in the IDE Git dialog. The dedicated Git tool passes arguments directly without shell interpolation. The IDE refreshes its bundled Git library on update; an unmodified old workspace copy is migrated, while custom copies are preserved. Previously saved forms must be migrated manually. The APK version is 22.

## Build and installation

In Termux:

```sh
pkg install git ca-certificates
cd ~
unzip ~/storage/downloads/native-lisp-v16.1.zip
cd native-lisp-v16.1
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v16.1-debug.apk
```

Install as an update with the existing signing key. Version code 22. The builder copies the locally installed Termux Git executable, HTTPS remote helper, dependencies and CA certificate bundle into the APK. It tests the staged Git and helper before signing. Portability to the installed IDE's Android UID is not established by Termux smoke tests. `BUNDLE_GIT=0 bash scripts/build-graphics-apk.sh` builds without Git if the staged binary or dependencies are incompatible; the edit-diff viewer still works. This source distribution does not contain prebuilt Git binaries.

## Edit review

Structured assistant write/replace operations return the actual before/after diff, with added and removed line counts and old/new line numbers. Chat renders added lines with green text/background and removed lines with red text/background. The Changes output tab shows recent edits, including edits to untracked files. It is an in-memory history, not an undo system. Unchanged lines are omitted. Large diffs use bounded comparison; a fallback is explicitly labeled non-minimal, and truncated display is labeled. Shell and dedicated Git operations also compare before/after snapshots of eligible UTF-8 project text files. Snapshots are limited to 128 files, 4 MiB total, 1 MiB per file, 20 changed-file reports; incomplete snapshots are explicitly reported. Hidden, binary, build-output, external files and transient changes between snapshots are not covered. Git diff can inspect tracked changes independently. No complete audit log or automatic rollback is provided.

## Git panel

Open a **named project** and select Git in the output tab row, or More > Git panel. If you have a customized layout, add `(tab -82 "Git")` and `(tab -100 "Changes")` to the desired tab container in `ide/layout.lisp`; alternatively use More or the Layout recovery menu. Unmodified prior default layouts migrate automatically. Git has Status, Diff, Commands, GitHub authentication and Changes controls. The dedicated Git executor always works at the selected project's root, not the terminal's current directory.

In Commands > Run custom Lisp Git form, execute:

```lisp
(version)
(init)
(config 'author-name "Your Name")
(config 'author-email "your-email@example.com")
(status)
(add 'src/main.lisp)
(diff 'staged)
(commit 'message "Initial commit")
(log)
(switch 'create 'feature/example)
(branch)
```

Review staged files before committing. `git init` creates a real Git repository with initial branch main. Existing repositories are not simulated. `git diff` includes numeric statistics and a patch for unstaged tracked changes, `(diff 'staged)` for staged changes. Untracked files appear in status and in assistant change reports when edited, not in ordinary Git diff until staged.

## GitHub

Create a fine-grained personal access token on GitHub, with access limited to the intended repository and Contents read-only or read/write permissions as needed. Use Git > GitHub… to enter it. Never paste the token into chat, project files, remote URLs, shell history or commit messages. This is PAT authentication, not an OAuth account login. The token is held in the running IDE's memory and is cleared by Disconnect or activity destruction. Loading it is not proof of authentication. The dedicated Git executor uses HTTPS with certificate verification and a GitHub-scoped authorization header. Arbitrary Android shell access is not a security sandbox, and malicious repository configuration or processes should not be trusted. Avoid granting broad token permissions.

```lisp
(remote 'add 'origin "https://github.com/OWNER/REPOSITORY.git")
(remote 'verbose)
(fetch 'origin)
(pull 'origin 'main)
(push 'origin 'main)
```

Create the remote repository on GitHub first. For an existing origin use `(remote 'change-url 'origin "https://github.com/OWNER/REPOSITORY.git")`. Pull is fast-forward only; unrelated or diverged history needs manual resolution. No forced pushes or destructive reset in the dedicated executor. Dedicated remote actions currently support a single HTTPS GitHub origin. Automatic clone/import, GitHub OAuth/device login, pull requests, visual merges and other VCS backends are not implemented. Remote GitHub operations have not been tested live in this environment.

## Native Lisp Git translator and terminal

The library `lib/git.lisp` translates literal S-expressions into argument vectors, not interpolated shell commands. It is included as `src/lib/git.lisp` in the workspace and available as bundled documentation. `git-argv` returns a list of strings. The CLI has `git-compile LIB FORM` (prints the arguments) and `git-run LIB FORM` (executes Git with the arguments, preserving its exit code). The terminal provides `git` and `gitl` when the APK includes Git:

```sh
git status --short
gitl "(status 'short)"
gitl "(log 'limit 1 'oneline)"
```

Shell commands use the persistent shell's working directory; the dedicated Git tool uses the selected project root. The raw shell and gitl do not receive the GitHub token. Use the Git panel or assistant `git_task` for authenticated HTTPS actions. Raw shell commands have the IDE's Android permissions, including the ability to execute destructive commands, and are not restricted by the dedicated Git operation allowlist.

## Assistant workflow

The ChatGPT tab receives `git_task` with a literal `form` string, along with existing project edits, documentation, shell and test tools. The policy asks the model to inspect diffs, edit via conflict-checked tools, test locally, and not commit, push, change remotes or switch branches unless explicitly requested. GitHub token entry is a local UI action, never an assistant tool. `read_documentation` can retrieve `git-guide.txt` and `git.lisp`. Existing shell permission is needed for assistant Git actions. Dedicated Git operations do not run shell interpolation. The general-purpose shell remains available as before.

## Validation and limitations

Host tests cover local Git operations, argument translation, command-injection rejection, diff counts, actual shell changes and the shared repository. The build workflow runs Git smoke tests for the actual staged binaries under Termux. Android SDK compilation, app-UID Git execution, visible Android diff styling and live remote GitHub/API integration require device verification. The existing live device diagnostic does not test GitHub. See README-v15.1.md for the previous release and development workflow.
