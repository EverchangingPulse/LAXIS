#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
: "${PREFIX:?Run in Termux on the device}"
DOWNLOADS=${DOWNLOADS:-$HOME/storage/downloads}
[[ -d "$DOWNLOADS" ]] || { echo 'Run termux-setup-storage first.'; exit 2; }
timeout=${IDE_DEVICE_TEST_TIMEOUT:-600}
[[ $timeout =~ ^[0-9]+$ ]] || { echo 'Invalid IDE_DEVICE_TEST_TIMEOUT'; exit 2; }
shopt -s nullglob
before=("$DOWNLOADS"/native-lisp-diagnostic-*.txt)
printf '%s\n' 'Install the newly generated v0.17.1 APK (as an update), then open the IDE.' \
 'In ChatGPT, connect and select a model. Access… > Android shared storage…: grant All files access.' \
 'Select Access… > Test terminal + ChatGPT API. The test runs in the IDE UID, not Termux.' \
 'Waiting for a new v0.17.1 device report in Downloads. No existing report counts.'
end=$((SECONDS+timeout))
while (( SECONDS < end )); do
    for report in "$DOWNLOADS"/native-lisp-diagnostic-*.txt; do
        old=false
        for existing in "${before[@]}"; do if [[ $existing == "$report" ]]; then old=true; break; fi; done
        [[ $old == false ]] || continue
        grep -Fxq 'Native Lisp v0.17.1 device diagnostic' "$report" || continue
        cat "$report"
        printf 'Device report: %s\n' "$report"
        if grep -Fxq 'RESULT PASS' "$report" && grep -Fxq 'PERSISTENT SHELL PASS' "$report" && grep -Fxq 'LISP CLI PASS' "$report" && grep -Fxq 'TERMINAL PASS 11/11' "$report" && grep -Fxq 'API TOOL PASS 11/11' "$report" && grep -Fxq 'API RESPONSE PASS (read-back string and tool receipt received)' "$report"; then exit 0; fi
        exit 1
    done
    sleep 2
done
printf '%s\n' 'DEVICE TEST INCOMPLETE: no new report received. Check installation, storage permission and sign-in; no live pass recorded.' >&2
exit 2
