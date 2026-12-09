# LAXIS Language Server

The standalone language server connects an external LSP client to the LAXIS
Reader and static analyzer over stdin/stdout. It does not install an extension
in an editor or turn Studio for Android into an LSP client.

## Build and connect

From the repository root on a host with the normal CMake/C++ build tools and
Python 3:

```sh
cmake -S . -B build-lsp -DLISP_ENABLE_X11=OFF -DLISP_ENABLE_PNG=OFF
cmake --build build-lsp --target laxis-lsp-analysis
```

Set your LSP client's command for `.lxs` files to this argument array, with
absolute paths:

```json
["python3", "/path/to/LAXIS/scripts/laxis-lsp.py", "--analysis", "/path/to/LAXIS/build-lsp/laxis-lsp-analysis"]
```

Do not start it as an interactive terminal program. Its standard output is
reserved for the [LSP protocol](https://microsoft.github.io/language-server-protocol/specifications/lsp/3.17/specification/).

## What it can check

- Open, incremental and full-buffer edits, and close events update versioned
  diagnostics. It uses standard UTF-16 LSP positions even where LAXIS's Reader
  uses UTF-8 byte offsets.
- Completion suggests stock symbols and top-level definitions from open LAXIS
  files. It also suggests visible parameters and `let` bindings when the
  active form can be parsed. It does not run code or offer generative completions.
- Go to Definition and Find References use checked symbol bindings within the
  open source set, including lexical shadowing. If code or a dependency
  makes a binding ambiguous, the server does not guess. Quoted data is not
  counted as code use.
- By default, the server has only the buffers the client opened. It reports
  Reader syntax diagnostics, not missing bindings or type errors that could
  depend on unopened files. To request full supported binding, arity and
  type checks for a small closed project, pass an explicit ordered URI list
  in `initialize.initializationOptions`:

```json
{"laxisClosedSources": ["file:///work/my-project/src/helpers.lxs", "file:///work/my-project/src/main.lxs"]}
```

  Include all of the project's authoritative sources in their actual order;
  when any listed source is closed or not open yet, the checker goes back
  to syntax-only mode for that group. Unlisted open files are kept out of
  this configured scope.

The server analyzes up to eight 64 KiB buffers per scope. It does not read the
workspace filesystem, expand project macros or reader extensions, discover
projects from manifests, or execute LAXIS source. It does not advertise
renaming, code actions, semantic tokens, or debugging.

## Verify the protocol

```sh
ctest --test-dir build-lsp -R laxis_lsp_protocol --output-on-failure
# Or run without CTest:
LAXIS_LSP_ANALYSIS_BINARY="$PWD/build-lsp/laxis-lsp-analysis" python3 tests/test_laxis_lsp.py
```

The tests send real framed JSON-RPC messages, verify cross-file navigation and
diagnostic revisions, and exercise edits after supplementary Unicode characters.

## Connect from Android Studio

Studio's own live LAXIS diagnostics work without a server. To try the
optional Android LSP client, expose your trusted server through a
**loopback-only TCP bridge** to its standard input/output, then open
**File → Language server**. Use the local port and the document URI as
the server knows it. For example, in Termux with `socat` and an already
configured `laxis-lsp` launcher, expose only loopback:

```sh
socat TCP-LISTEN:43861,bind=127.0.0.1,reuseaddr,fork EXEC:/absolute/path/to/laxis-lsp-launcher
```

Selecting **Connect & share this file** sends the current file and later
edits to that server. Studio does not send other workspace files. It
closes the connection when you switch files. Use the same menu to get
server diagnostics, select a plain-text completion, jump to a
definition, find references, or disconnect. Navigation is limited to
that approved document; snippets, server commands and additional edits
are not executed. Loopback restricts the address but does not authenticate
other apps on the phone: only connect to a server you started and trust.
