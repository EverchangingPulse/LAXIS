# Initial LAXIS source import

The source baseline is the complete Native Lisp Studio v0.23.9 recovery archive.

- Original archive SHA-256: `233c54ef3be17aa1ed81d14fee83d5f089da8bdd6c4ddc55eb2ea0734c2de4af`.
- Original selected PNG SHA-256: `64724fe5dd9966682d74122615fb1db2ae6a01a0e2a76f57d869a1d0910dbfa9`.
- All 283 original release checksums were verified before packaging.
- The original root README is preserved as `README-v23.1.md`; the root README is now the LAXIS introduction.
- No C++, Lisp, Android Java, build-script, test, or compiled-library content has been changed. The refreshed `release-v239.sha256` covers the source and new branding/documentation files.
- Existing GitHub license and commit history are retained; the import overlays a fresh clone and does not force-push.
- No local signing keys, credentials, workspaces, chat histories or generated APKs are included.

The original report documents host verification only. The branding import does not certify a new Android APK or a live hardware/API test. Android package identity is deliberately unchanged.

## Mandatory project manifest correction

The corrected import adds `project.lisp`, `src/main.lisp` and `tests/laxis-project.lisp`, and updates Lisp project selection to validate a manifest before registering an existing checkout. No placeholder app or test is generated. The native runtime and Java platform bridge are unchanged. The project manifest build/test target covers Lisp code, not native linking or APK generation. The original host report is historical; the correction was tested independently with 495 IDE checks and both manifest profiles.
