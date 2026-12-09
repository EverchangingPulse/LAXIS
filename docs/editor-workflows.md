# Editing, recovery, and tests on Android

## Local History, crash drafts and Undo Refactor

Open **File** or **Edit / Navigate**:

- **Local History** compares a saved revision with the open buffer. Apply a
  reviewed revision to the buffer and save it when ready. The history is
  private to the device and independent of Git. Studio stores up to 12
  revisions per file, with an overall 4 MiB / 128 revision budget.
- **Recover drafts** lists periodically saved unsaved buffers. Studio does
  not replace a source file after a crash. Open the draft's project, compare,
  and explicitly restore it to the editor. It warns if its saved base
  changed. Drafts can also be copied or explicitly discarded without
  changing the source. There are up to 16 protected drafts and a 256 KiB UTF-8
  limit per source; a process kill before the next checkpoint can still
  lose the last keystrokes.
- **Undo last project refactor** previews and reverses the latest committed
  project transaction, including Move to New File. Exact leases protect files
  and project metadata; if any differs the undo is refused. When undoing a
  move, the destination is removed only if it still matches the reviewed
  generated source. This does not undo unrelated Git or terminal activity.
  Restart Studio with no Git, Terminal, or Assistant session using the
  workspace before applying. Single-buffer changes are restored through
  the editor history instead.

## Structural keyboard actions

While editing a `.lxs` file, scroll the accessory row above the Android
keyboard to **Select form**, **Wrap ()**, **Wrap []**, **Form ↑**, and
**Form ↓**. Select repeatedly to go from the token under the caret to its
parent expression. Wrap groups complete forms. Move swaps one form with
an adjacent sibling where the surrounding syntax allows it. The stock
reader validates the resulting text, not just bracket balance. Fixed
positions such as parameters, binders, operators, and condition branches
do not reorder. Ambiguous movement of comments is refused.

## Test Explorer

Open **Tests → Test Explorer** in a named project. Discovery examines saved
configured test files without running them. Rows show pass/fail after a
run. Choose a case to run just that case, or use **Rerun failures** after
seeing at least one failure. Tap a failure location to jump to the exact
saved form; stale source is not highlighted.

A single existing `assert-equal` is a case, and legacy shared-state test files
remain selectable as clearly labeled whole-file suites. To define independent
cases, use ordinary zero-argument functions such as:

```lisp
(defn test-addition ()
  (assert-equal 42 (+ 20 22)))

(defn test-subtraction ()
  (assert-equal 2 (- 7 5)))
```

Optional `test-setup` and `test-teardown` run around each named case in a fresh
runtime with the configured project prelude. If the file cannot be safely
split, Studio retains whole-file behavior rather than claiming to run just
one assertion.

See [Android editor release checks](android-editor-release-checks.md) for
real keyboard, selection, zoom, and bottom-inset verification. Host and QEMU
checks are not Android UI validation.

## Actions at the cursor and live feedback

On a parsable LAXIS symbol or form, **Actions** on the keyboard accessory
opens a short list for that context. **Actions for enclosing form** moves
the target outward without changing Android's selection. The original
floating selection menu remains available. A listed action still checks
project scope and the exact code before it offers an edit.

Live diagnostics underline proven errors and flag their line numbers.
Hold the line-number gutter to see the findings; a tap toggles a source
breakpoint. In an incomplete project, the editor falls back to local
syntax checks rather than guessing what is undefined. **Layout → Editor
options** can turn live diagnostics off.

**Inline code suggestions** is opt-in in the same options. Suggestions
are made locally, using only the current buffer, and are not edits until
you press **Accept** or hardware **Tab**. They include a unique lexical
name and several multi-line LAXIS forms. Moving the cursor, editing, or
starting IME composition invalidates a suggestion.

**Dictate** invokes the installed Android speech provider, then lets you
edit the transcript and preview the produced code. Studio requests
offline recognition, but the provider can process audio online. It does
not automatically insert, save, or run the preview. See
[spoken forms](editor-code-dictation.md).

## Source debugger

In a checked private project, tap an executable source line number to
toggle its breakpoint. It can be added **before starting, while
running, or while paused**. A breakpoint binds to the first executable
expression on its exact line. Blank lines, comments, and quoted data
are not silently moved to a different line. If you edit a source
after setting a breakpoint, the saved marker is hollow until you
verify it against the current text. A running debugger uses its
original source snapshot; edits do not hot-swap running code.

Open **Debug → Start** (or **File → Source debugger**). **Start paused**
stops at the first executable expression. **Next line** runs remaining
expressions on the current line and pauses at the next executed line
in the same function or its caller; a breakpoint can stop it earlier
on another line. **Into**, **Out**, **Continue**, and **Stop** are in
the same control strip. Paused frames show locals and allow **Go to
source**. Closing the controls is not Stop.

The source debugger runs the project's checked interpreted source
in a separate runtime. It does not step through native code, arbitrary
reader extensions, module imports, device calls, or shell operations.
The existing top-level debugger remains available as a separate fallback.

## Compare commits from Git History

Git → History shows the commit subject separately from its abbreviated ID.
Tap the ID to copy the full SHA. **Go to commit** opens a read-only inspection;
it does not check out the commit. **More…** keeps the existing commit actions.

Choose **Select** on one or two commits. With one selected, available shortcuts
compare with its older or newer neighbor in the displayed History (including
across a page boundary), or with the newest commit matching that view. With two
selected, choose **Compare selected**. The first selection is the before side
and the second is the after side. The read-only Diff tab lists changed files.
Selected controls cannot be pressed again; once both spots are filled, the
other selection controls are disabled. **Clear selection** starts over.

## Build a Studio upgrade in its internal terminal

**Tools → Settings → Studio updates…** uses the bundled `.lxs` scripts and internal
terminal. It fetches `EverchangingPulse/LAXIS` on
`feature/studio-native-full-compiler` into a temporary app-private checkout,
then compiles the exact Studio source and cold-starts it in a disposable
workspace. It never writes to the open repository, uses Termux, invokes
Python on the phone, installs an APK, or writes over the running app. Its
bundled Git executable and public HTTPS settings are private to the upgrade;
the Git panel's working directory, credentials and branches are not used.

Leave the implementation branch field blank to build the development branch
alone. You can also enter up to eight branch names from the same repo, one
per line. Alien Git pins them and their `.gitdep` prerequisites, orders
otherwise independent branches oldest first, and presents the exact plan for
approval. The composition uses only private temporary Git refs. An actual
conflict, invalid manifest or scoped override requiring the dedicated
line-by-line preview stops the upgrade; it never silently chooses a winner.
The APK's compatibility ancestry stays tied to the development branch, not
to an unpublished temporary composition commit.

This first route can rebuild the Studio entry and its synced layout files.
The installed build records its Git tree and a fingerprint of all other tracked inputs. The branch must still contain that tree; Studio refuses unrelated or older snapshots.
If protected inputs differ (for example the compiler, Java/C++, resources,
bundled libraries, or the upgrade script itself), a full SDK build is needed.
A compiler or candidate startup failure is also a hard stop, not an
interpreted fallback.

After verification, save unsigned or choose a password-protected PKCS#12
containing the **same signing key as the installed Studio**. Android grants
access only to the selected document. Studio checks the certificate before
signing and again on the resulting APK. It neither keeps the key or password
nor installs automatically. If your original key is only in another app's
private storage, first make a private PKCS#12 copy available to the Android
picker. Do not send the key or password in chat.

To package the first upgrade-capable release, commit the exact inputs, run
`python3 compiler/laxis/studio-upgrade-baseline.py . <new-output-path>`, and
pass that file as `--upgrade-baseline` to the SDK packaging tool. Subsequent
compatible updates do not need that SDK preparation.
