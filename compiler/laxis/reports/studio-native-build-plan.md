# Studio native build gates

The unchanged Android Studio entry contains 698,986 source bytes and 1,085 top-level forms. The largest form is 121,832 bytes: it embeds the assistant library seed. A split between forms cannot satisfy the legacy 65,536-byte artifact source limit. Several other forms embed long library or Wiki data. Raising one file limit would still leave the action count, image size, cumulative padding and inline literal limits.

1. **Compiler file slicing:** Read each module once, preserving exact byte offsets and line/column. Introduce a versioned candidate module set that stores short slices and source-span metadata rather than repeating the entire source prefix for every form. Authenticate the metadata against the canonical source and keep the old artifact parser unchanged. Test a late form beyond 64 KiB, multibyte columns, saved-phase diagnostics, and out-of-order or mismatched spans.
2. **Large literals:** Keep existing embedded seed strings unchanged. Represent their data in a separate read-only literal table, checked against the exact trusted source. Use a compiled invocation that receives that literal, rather than evaluating the enclosing form to get it. Test the actual 121,832-byte Studio form and shorter embedded seed forms without changing their scopes or side effects.
3. **Project sources:** Complete authenticated named calls and original module initializers for collections, Alien Git, and the main application. Test the unchanged files, not just small substitute expressions. Keep the preserved compiler for bootstrap and independent verification only.
4. **Studio APK:** Teach the Android packaging and Studio startup paths to consume and activate that prepared compiled module set. Keep editable source and live reload semantics distinct; bundling the old interpreted Studio entry beside a new compiler is not the finished build. Verify the app uses the candidate, run parity checks, and keep the original compiler and existing app identity.

## Qualified building blocks (ARM64 under QEMU)

- The preserved compiler emits all 314 native bootstrap units. The candidate runs the unchanged main program, whose five runtime checks pass.
- The unchanged collections library emits, loads, and matches focused ordinary collection checks. The captured budgeted Force path passed denial-without-forcing, public-binding replacement, and failed-force retry/permit-release checks.
- Studio's initial variable definitions and native member predicate match the interpreter. The real host can activate a narrowly qualified native image containing the unchanged original 117,862-byte assistant seed. It performs the write when needed, preserves user edits, and refuses source or artifact mismatches. This does not execute the full Studio program.
- LAXAOT2 independently verifies original source and native code and admits up to 2,048 actions within its source/image/fragment budgets. The 150-action CLI/Studio fixture matched byte-for-byte; LAXAOT1 still has the original action bound. General compact native declarations beyond the current per-form size window are not established.
- The earlier 272-case replay returned 253 exact matches. All 19 initial rejects were retested successfully on the combined subsequent build; a clean replay of all 272 on that build is separate from those targeted results.

## Still gating an APK

1. Compile and authenticate the full Studio source and all required modules with the candidate. A native bridge or a seed fixture does not establish full startup parity.
2. Resolve a module's immutable packaged companion for pre-authentication without writing it into the user's workspace before Studio's normal seed checks. During replay, authenticate the actual workspace bytes. If a customized dependency differs, never overwrite the user file or interpret it as a hidden fallback.
3. Build the Android native and Java components with matching candidate startup support. Stage the verified .lxc and exact companion assets; keep the prior compiler and tooling intact for recovery, not for silent replacement execution.
4. Verify a fresh and existing-workspace startup and the compiled platform services. Only then produce the unsigned candidate APK for the user's existing signing flow and on-device acceptance.
