# Native Lisp v0.14.1 — Shared storage access hotfix

This update retains the v0.14 IDE, project system, assistant and shell. Android All Files Access is declared but not granted automatically. Open ChatGPT > Access… > Android shared storage… > Open Android settings. Enable Allow access to manage all files, return, then check Android storage status. Enable Project + Android shell separately. These permissions are independent. Shared files become accessible within Android's restrictions; Termux private files and other apps' private directories remain protected. Shell access allows the assistant to read or change accessible shared files without individual prompts. Revoke the grant from Android settings when not needed. APK exports inherit the manifest declaration, but do not inherit the grant.

## Build and install

```sh
cd ~
unzip ~/storage/downloads/native-lisp-v14.1.zip
cd native-lisp-v14.1
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v14.1-debug.apk
```

Install over the existing Studio application with its original signing key; do not uninstall. Version code 17. Keep the v0.6 directory containing the signing key.

## Device acceptance test

1. In Android Files, confirm the extracted project is in Downloads, including any nested directory of the same name.
2. In Studio, enable Android shared storage using the Access… menu. Confirm the status toast says granted. The Terminal panel also has a Storage… button.
3. Enable Project + Android shell. Ask the assistant to use `list_shared_directory` for `/storage/emulated/0/Download/native-lisp-v14`, descend into any nested directory, and use `run_terminal` to read a non-sensitive source file. Do not rely on `test -d` as evidence of readable contents.
4. Check that the assistant shows actual filenames and file contents. Test manually with `ls -la` and `find` without a pipeline to avoid masking command errors.
5. Revoke Android All Files Access, check status, and verify that the assistant no longer offers the shared-storage listing tool on a new request. Project-only access remains separate.

The new listing tool uses absolute paths within primary shared storage, reports the visible entry count, paginates results, and surfaces filesystem errors. It cannot prove visibility of files filtered by Android or readability of individual files; actual file reads are necessary. The assistant receives the current permission status and a diagnostic policy on every request. Changing storage authorization resets remote conversation context on the next request, like changing project/shell authorization. This update does not add direct external project editing, root, Termux package management or permission to other apps' private directories.

## Verification

244 IDE checks and 31 project access, terminal and observer checks passed on the host. Android permission settings, APK compilation and installation, and live assistant shared storage reads remain device acceptance tests. The full inherited test suite was not rerun for this hotfix. See README-v14.md for previous release features and historical results.
