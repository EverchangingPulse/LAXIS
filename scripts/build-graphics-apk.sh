#!/usr/bin/env bash
# Historical Termux entry point. Its former implementation remains in Git
# history; this branch must not reconnect the C++ Android packaging path.
set -euo pipefail
printf '%s\n' 'The legacy C++ Termux APK builder is disconnected. Use the native Android build after the LAXIS runtime cutover is complete.' >&2
exit 1
