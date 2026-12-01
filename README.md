<p align="center"><img src="branding/laxis-logo.svg" alt="LAXIS orbital lambda logo" width="220"></p>

# LAXIS

**Lambda Architecture for eXtensible Intelligent Systems**

A native Lisp language, runtime, compiler and self-modifying development environment. Previously developed as Native Lisp Studio.

## Project direction

- Native C++ interpreter, compiler, ARM64 execution and low-level runtime primitives.
- Lisp-owned standard libraries, metaprogramming, IDE behavior and live reload.
- Adaptive Android development environment with integrated coding agents, model routing, persistent conversation context, delegation and local token budgets.
- Unicode text processing, native collections, graphics and permission-controlled device interfaces.

The initial source import is prepared from Native Lisp Studio **0.23.9-preview (41)**. The source files and original high-resolution selected logo are pending import; this initial commit establishes the public project identity and engineering conventions.

## Architecture

C++ provides fundamental capabilities. Lisp implements higher-level functionality. Java/JNI is limited to necessary Android platform integration. See [AGENTS.md](AGENTS.md) for the development rules.

## Status

Experimental preview. The v0.23.9 release reports 18 passing host-native test suites; Android SDK compilation, physical-device hardware access and live API testing for that version remain unverified.

## License

See the existing repository license. Third-party notices, including the Unicode data notice, will be retained in the source import.
