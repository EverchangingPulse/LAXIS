#!/usr/bin/env bash

build_trace() {
    local status=$1 command=$2 line=$3 pipeline=${4:-} source=${5:-${BASH_SOURCE[1]:-unknown}} i
    BUILD_TRACE_STATUS=$status
    BUILD_TRACE_REPORTED=1
    printf '\nBUILD FAILURE (exit %s)\n' "$status" >&2
    if [[ -n ${BUILD_ACTIVE_STAGE:-} ]]; then
        printf 'Build stage: %s\n' "$BUILD_ACTIVE_STAGE" >&2
        printf 'Expanded stage command: %s\n' "${BUILD_ACTIVE_COMMAND:-unknown}" >&2
    fi
    printf 'Failed command: %s\n' "$command" >&2
    printf 'Failure location: %s:%s\n' "$source" "$line" >&2
    if [[ -n "$pipeline" ]]; then
        printf 'Pipeline exit statuses: %s\n' "$pipeline" >&2
    fi
    printf 'Working directory: %s\n' "$PWD" >&2
    printf 'Shell stack trace (innermost first):\n' >&2
    for ((i=1; i<${#BASH_SOURCE[@]}; i++)); do
        printf '  at %s (%s:%s)\n' "${FUNCNAME[i]:-main}" "${BASH_SOURCE[i]}" "${BASH_LINENO[i-1]:-$line}" >&2
    done
    if [[ -n ${BUILD_REPORT_PATH:-} ]]; then
        printf 'Report: %s\n' "$BUILD_REPORT_PATH" >&2
    fi
    return 0
}

build_fail() {
    printf 'ERROR: %s\n' "$*" >&2
    build_trace 1 "explicit failure: $*" "${BASH_LINENO[0]:-$LINENO}" "" "${BASH_SOURCE[1]:-unknown}"
    trap - ERR
    exit 1
}

build_on_exit() {
    local status=$1 command=$2 line=$3
    trap - ERR EXIT
    if ((status != 0)) && [[ ${BUILD_TRACE_REPORTED:-0} != 1 ]]; then
        build_trace "$status" "$command" "$line"
    fi
    exit "$status"
}

build_step() {
    local label=$1
    shift
    local expanded
    printf -v expanded '%q ' "$@"
    local BUILD_ACTIVE_STAGE=$label BUILD_ACTIVE_COMMAND=${expanded% }
    local start=$SECONDS
    printf '\nCHECK %s\n' "$label"
    printf 'Command: %s\n' "$BUILD_ACTIVE_COMMAND"
    "$@"
    printf 'PASS %s (%ss)\n' "$label" "$((SECONDS - start))"
}

build_expect_diagnostic() {
    local file=$1 expected=$2
    if ! grep -Fq -- "$expected" "$file"; then
        printf 'FAIL: expected diagnostic containing: %s\nActual diagnostic:\n' "$expected" >&2
        cat -- "$file" >&2
        return 1
    fi
}

build_enable_diagnostics() {
    set -E
    trap 'build_trace "$?" "$BASH_COMMAND" "$LINENO" "${PIPESTATUS[*]}"; trap - ERR; exit "$BUILD_TRACE_STATUS"' ERR
}
