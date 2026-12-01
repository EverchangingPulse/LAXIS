# Native Lisp v0.14 — Project-aware ChatGPT, Android shell, observable conversations

This release extends v0.13. The existing project system, build and APK export commands, visual layout designer and independent Termux-controlled graphics tests are retained. The chat transcript, message roles, conversation view, access mode, command dispatch and terminal panel are defined in Native Lisp (`android/app/src/main/assets/studio.lisp`, with an extracted reference at `ide/chatgpt.lisp`). Java supplies the Android views, HTTPS/OAuth transport, observer event delivery, filesystem access and process execution primitives.

## Build and install

Retain the original v0.6 directory and signing key. Do not uninstall the existing app. Download the archive and run in Termux:

```sh
cd ~
unzip ~/storage/downloads/native-lisp-v14.zip
cd native-lisp-v14
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v14-debug.apk
```

The builder reuses the existing SDK cache and signing key. The APK version code is 16. The normal IDE is launched from its Android launcher icon. To run the separate graphical regression host:

```sh
bash scripts/test-graphics-apk.sh
```

## Chat tab

Open the ChatGPT output tab, or **More → ChatGPT panel** for an expanded conversation. The latter is also reachable through the recovery Layout menu if a customized descriptor hides the tab. Use **Connect**, complete the official browser authorization, and choose a model from the account catalog. Live account authorization, model access and inference depend on the provider's current service and the account's entitlements; they have not been verified by the host tests.

Type a question in the multiline composer and tap Send. User messages and assistant replies appear separately. Text is appended as server events arrive; intermediate assistant messages and local tool activity remain visible in the transcript. The chat displays public reasoning summaries if the server supplies them, not hidden chain of thought. Stop requests cancellation of inference; a running shell command may continue until its timeout. New chat discards the local session transcript and remote conversation context. The session keeps a bounded transcript of 120 entries and sends a bounded recent history of successful user/assistant turns (up to 10 pairs, subject to size limits) for follow-up questions. Changing the selected project clears the conversation and disables shell access; changing access mode starts a new backend context. Chats are not restored after restarting the app. No existing ChatGPT conversation or memories are imported.

The event pipeline uses an Observer publisher (`ChatEvents`) and stream buffer (`ChatStream`). The Android activity subscribes and delivers callbacks in FIFO order to the Lisp UI dispatcher. Adjacent stream deltas can be coalesced; the IDE does not poll the remote service for replies. The UI distinguishes text deltas, intermediate completed messages, tool activity, public summaries, completion and errors. The model's tool-call loop is bounded to 12 rounds and 30 calls per user message. This is a direct model/tool integration, not the full Codex agent harness.

## Project access

In the ChatGPT tab, choose **Access…**. Default mode is read-only access to the selected project. The assistant can recursively discover files by listing project directories and can read any regular UTF-8 project file within the per-file and pagination limits. It is not limited to the currently open file. It receives the selected project and active file names and can request the actual contents as needed. The current editor is saved before sending a question. Symlinks, absolute paths and traversal outside the project are rejected by the read-only tools. The default legacy workspace excludes unrelated named projects, the IDE configuration and build directories. Binary files are listed but not decoded by the text reader.

Tool schema:

- `list_project_files(path, offset)` — list entries, up to 200 per page; follow `NEXT_OFFSET`.
- `read_project_file(path, start_line, line_count)` — UTF-8 numbered lines, 1–400 per request; follow `NEXT_LINE`; regular text files up to 1 MiB, output capped per call.
- `run_terminal(command)` — only available in the explicitly enabled shell mode. Shell commands are not confined to the project directory by the OS.

No prompt is displayed for individual file reads. Selecting **Project + Android shell** grants the assistant the ability to issue commands without a per-command approval dialog for subsequent submitted questions in that project. This is powerful: it can modify, delete or transmit files accessible to the IDE UID. Only enable it for tasks and projects you trust. It is reset on project switch or sign-out. Do not assume prompt text constitutes a security sandbox. Android permissions still apply; the shell does not acquire Termux's UID, root, other apps' private directories, or automatic shared-storage access. Authorization credentials are held by the existing encrypted account store, not embedded in exported APKs.

## Terminal

Open **More → Terminal panel** (or the Terminal output tab in the default layout). Enter commands such as:

```sh
pwd
ls -la
cat src/main.lisp
find . -type f
uname -a
cd src && ls
```

The terminal runs `/system/bin/sh` in the selected project's directory as the IDE app. Commands run in separate processes, with stdout/stderr and exit status displayed. Each manual command has a 30-second timeout, each assistant command a 15-second timeout, and output is capped at 32 KiB. Direct process termination is attempted on timeout; this is not a process-group sandbox. The command console does not implement a PTY, a persistent interactive shell, full-screen terminal programs, Termux packages or a separate Linux distribution. `cd` and exported environment variables do not persist between commands; use `cd DIR && COMMAND`. Use the Android Files picker to import/export files when Android's storage restrictions prevent direct access.

## Acceptance checks on Android

1. Open a named project with at least two files. Sign in, choose a model, and ask it to list the project and explain a function in a file that is not open in the editor. Verify file discovery/read events and the answer.
2. Ask a follow-up question about the previous answer. Verify both questions and responses remain visible and that it uses recent conversation context.
3. Enable shell access explicitly and ask it to run `pwd`, `ls` and a harmless command that creates a new scratch file. Verify that no per-command prompt appears, command activity is shown, and the file appears in the project explorer. Test only with disposable files.
4. Disable shell access and verify that the assistant no longer has the terminal tool. Switch projects and verify that the previous conversation and shell access are cleared.
5. Enter commands in the manual terminal, verify stdout/stderr and exit codes, and try a command which exceeds its timeout. Confirm the application stays responsive.
6. Test Stop, New chat, light/dark theme and expanded chat. Scroll back during streaming and verify the view does not force the user to the bottom if they were reading earlier messages.
7. Run the independent graphical test host. It checks the inherited graphics fixtures, not the new chat UI gestures or live OpenAI service.

## Host verification and remaining limitations

- 396 core language checks, 20 mobile graphics checks, 239 IDE checks, 25 project-access/terminal/observer checks, 8 offline authentication helper checks, 9 IDE JNI checks: passed.
- All five CTest suites: passed.
- All 13 Android Java sources parsed for syntax. Android API type checking, actual APK build/install, device UI and live OpenAI request streaming remain unverified. No APK binary is shipped; this is the complete source and on-device builder.
- The current Android chat UI and tool execution are experimental. It is not a complete Codex integration, a secure process sandbox, a persistent terminal emulator or a full Linux environment.
- v0.13 project manifests, visual layout designer, APK packaging and compiler limits are documented in `README-v13.md`; earlier behavior in the versioned READMEs.
