#!/usr/bin/env bash
# The historical Termux builder stays disconnected. These explicit host-SDK
# modes validate inputs or stage three guarded LAXIS core binaries for Gradle;
# they never package, sign, run a user project, or select a legacy runtime.
set -euo pipefail
shopt -s nullglob
root=$(cd -- "$(dirname -- "$0")/.." && pwd)
policy="$root/scripts/studio-gradle-payload.lxs"

# Stream the full symbol table through an exact allowlist: the core has
# over 100,000 symbols and only these five private definitions are needed.
append_studio_feature_owner_proof() {
    local readelf=$1 elf=$2 report=$3
    if ! LC_ALL=C "$readelf" --symbols --wide "$elf" | LC_ALL=C awk '
        $8 ~ /^laxis_aot_studio_test_explorer_(discovery|retain|run|forget)$/ ||
        $8 == "laxis_aot_studio_extract_function" {
            if (NF != 8 || $4 != "FUNC" || $5 != "LOCAL" || $6 != "HIDDEN" ||
                    $7 !~ /^[1-9][0-9]*$/ || $2 !~ /^[[:xdigit:]]+$/ || $2 ~ /^0+$/ ||
                    seen[$8]++) exit 2
            ++count
            if ($8 == "laxis_aot_studio_extract_function")
                print "Linked Studio Extract Function owner: " $8
            else
                print "Linked Studio Test Explorer owner: " $8
        }
        END { if (count != 5) exit 2 }
    ' >> "$report"; then
        echo 'Gradle core lacks unique compiled Extract Function and Test Explorer owner functions.' >&2
        return 1
    fi
}

# Require the full compiled owner in both product ELFs, never through a
# dynamic export or an undefined alias, on fresh staging and later verification.
verify_mixed_retention_core() {
    local readelf=$1 elf=$2
    LC_ALL=C "$readelf" --symbols --wide "$elf" | LC_ALL=C awk '
        $8 ~ /^laxis_reader_worker_(mixed_or_stock_batch|mixed_owner_release|cleanup_pump_admit|cleanup_pool_try_admit|reserve_admission_rows|return_joined_lane)$/ {
            if (NF != 8 || $4 != "FUNC" || $5 != "LOCAL" || $6 != "HIDDEN" ||
                    $7 !~ /^[1-9][0-9]*$/ || $2 !~ /^[[:xdigit:]]+$/ || $2 ~ /^0+$/ ||
                    seen[$8]++) exit 2
            ++count
        }
        END { if (count != 6) exit 2 }
    '
}

verify_joint_run_core() {
    local readelf=$1 elf=$2
    [[ -x "$readelf" && -f "$elf" && ! -L "$elf" ]] || return 1
    LC_ALL=C "$readelf" --symbols --wide "$elf" | LC_ALL=C awk '
        $8 ~ /^laxis_reader_(studio_owner_joint_listing|bcjo_studio_listing|bcjo_cleanup|boxed_candidate_stage_boxed_full_stage)$/ {
            if (NF != 8 || $4 != "FUNC" || $5 != "LOCAL" || $6 != "HIDDEN" ||
                    $7 !~ /^[1-9][0-9]*$/ || $2 !~ /^[[:xdigit:]]+$/ || $2 ~ /^0+$/ ||
                    seen[$8]++) exit 2
            ++count
        }
        END { if (count != 4) exit 2 }
    ' || { echo "Studio core lacks the private linked joint Run owner: $elf" >&2; return 1; }
    printf '%s\n' 'Verified the private compiled Studio joint Run owner.'
}

# Check the linked private functions before stripping, in both core ELFs.
verify_gradle_debug_elf() {
    local readelf=$1 elf=$2
    [[ -x "$readelf" && -f "$elf" && ! -L "$elf" ]] || return 1
    LC_ALL=C "$readelf" --symbols --wide "$elf" | LC_ALL=C awk '
        $8 ~ /^laxis_reader_(debug_compile_(boxed_poll|verified_boxed_dispatch|verified_boxed_activate)|closed_library_owner_activate|studio_owner_preview_frame|studio_owner_preview_input)$/ {
            if (NF != 8 || $4 != "FUNC" || $5 != "LOCAL" || $6 != "HIDDEN" ||
                    $7 !~ /^[1-9][0-9]*$/ || $2 !~ /^[[:xdigit:]]+$/ || $2 ~ /^0+$/ ||
                    seen[$8]++) exit 2
            ++count
        }
        END { if (count != 6) exit 2 }
    ' || { echo "Studio core lacks the private verified Debug and Preview owner: $elf" >&2; return 1; }
    printf '%s\n' 'Verified the private compiled Studio Debug and Preview owner.'
}

verify_core() {
    local bootstrap=$1 readelf=$2 cores=$3 work=$4 verified_debug=${5:-false} file label
    [[ -x "$bootstrap" && -x "$readelf" && -d "$cores" && ! -L "$cores" ]]
    local entries=("$cores"/* "$cores"/.[!.]* "$cores"/..?*)
    if (( ${#entries[@]} != 3 )); then
        echo 'Gradle core needs exactly its three Android ARM64 binaries.' >&2
        return 1
    fi
    for label in studio editor cli; do
        case "$label" in
            studio) file=liblisp_studio.so;;
            editor) file=liblaxis_editor.so;;
            cli) file=libnativelisp_cli.so;;
        esac
        [[ -s "$cores/$file" && -f "$cores/$file" && ! -L "$cores/$file" ]]
        if [[ $label == cli && ! -x "$cores/$file" ]]; then
            echo 'Bundled terminal CLI must be executable as libnativelisp_cli.so.' >&2
            return 1
        fi
        "$readelf" --file-header --program-headers --dynamic --dyn-syms --wide "$cores/$file" > "$work/$label.elf"
        if [[ $label == studio ]]; then
            append_studio_feature_owner_proof "$readelf" "$cores/$file" "$work/$label.elf" || return 1
        fi
        "$bootstrap" call-task "$policy" studio-verify-gradle-elf "$work/$label.elf" "$label"
        if [[ $label == studio || $label == cli ]]; then
            if ! verify_mixed_retention_core "$readelf" "$cores/$file"; then
                echo "Gradle core lacks its private compiled Mixed Run worker owner: $file" >&2
                return 1
            fi
            verify_joint_run_core "$readelf" "$cores/$file" || return 1
            if [[ $verified_debug == true ]]; then
                verify_gradle_debug_elf "$readelf" "$cores/$file" || return 1
            fi
        fi
    done
}

# Copy from a pinned, private Git checkout so ignored/untracked files and
# checkout changes cannot enter the compiler closure via CMake globs.
snapshot_studio_core() (
    local root=$1 work=$2 revision=$3 resolved
    export GIT_NO_REPLACE_OBJECTS=1 GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    git -c core.hooksPath=/dev/null clone --quiet --shared --no-checkout -- "$root" "$work/source"
    git -C "$work/source" -c core.hooksPath=/dev/null -c core.autocrlf=false checkout --quiet --detach "$revision"
    resolved=$(git -C "$work/source" rev-parse --verify HEAD^{commit})
    [[ "$resolved" == "$revision" ]]
    git -C "$work/source" rev-parse --verify HEAD^{tree}
)

core_file_digest() {
    local row
    row=$(sha256sum < "$1")
    printf '%s\n' "${row%% *}"
}

write_studio_upgrade_baseline() {
    local bootstrap=$1 work=$2 output=$3 revision tree fingerprint path
    local assets=(android/app/src/main/assets/studio.lxs android/app/src/main/assets/layout.lxd ide/layout.lxd)
    local -x GIT_NO_REPLACE_OBJECTS=1
    revision=$(git -C "$root" rev-parse --verify HEAD^{commit}) || return 1
    tree=$(git -C "$root" rev-parse --verify "$revision^{tree}") || return 1
    git -C "$root" ls-tree -rz --full-tree "$tree" | head -c 2097153 > "$work/upgrade-tree" || return 1
    [[ $(stat -c %s -- "$work/upgrade-tree") -le 2097152 ]] || return 1
    "$bootstrap" call-task "$policy" studio-gradle-protected-tree-records "$work/upgrade-tree" \
        > "$work/upgrade-protected" || return 1
    # call-task adds one LF after the unchanged NUL-separated protected records.
    tail -c 1 "$work/upgrade-protected" | cmp -s - <(printf '\n') || return 1
    fingerprint=$(head -c -1 "$work/upgrade-protected" | sha256sum) || return 1
    for path in "${assets[@]}"; do
        [[ -f "$root/$path" && ! -L "$root/$path" && $(realpath -e -- "$root/$path") == "$root/$path" ]] || return 1
        git -C "$root" cat-file blob "$revision:$path" | cmp -s - "$root/$path" || return 1
    done
    cmp -s -- "$root/${assets[1]}" "$root/${assets[2]}" || return 1
    "$bootstrap" call-task "$policy" studio-gradle-write-upgrade-baseline "${fingerprint%% *}" "$tree" > "$output"
}

verify_features() {
    local bootstrap=$1 payload=$2 work=$3 relative path magic revision tree
    local bad=0
    [[ -x "$bootstrap" && -d "$payload" && ! -L "$payload" ]]
    payload=$(realpath -e -- "$payload")
    revision=$(GIT_NO_REPLACE_OBJECTS=1 git -C "$root" rev-parse --verify HEAD) || return 1
    tree=$(GIT_NO_REPLACE_OBJECTS=1 git -C "$root" rev-parse --verify "$revision^{tree}") || return 1
    if ! GIT_NO_REPLACE_OBJECTS=1 git -C "$root" ls-tree -z "$tree:lib" |
            head -c 65537 > "$work/pinned-library-tree.lxd" ||
            ! "$bootstrap" call-task "$policy" studio-gradle-pinned-payload-inventory \
                "$work/pinned-library-tree.lxd" "$tree" > "$work/inventory"; then
        echo 'Could not derive the Gradle feature inventory from the pinned Git tree.' >&2
        return 1
    fi
    cat "$root/lib/laxon.lxs" "$root/scripts/linked-standalone-manifest.lxs" "$policy" > "$work/wiki-policy.lxs"
    wiki="$root/android/app/src/main/assets/docs/wiki-display.json"
    if [[ ! -s "$wiki" || -L "$wiki" ]] ||
            ! "$bootstrap" call-task "$work/wiki-policy.lxs" studio-gradle-wiki-inputs "$wiki" > "$work/wiki-hashes" ||
            ! (cd -- "$root" && sha256sum --quiet --strict -c "$work/wiki-hashes"); then
        echo 'Missing or stale Gradle Wiki display or source digest table.' >&2
        bad=1
    fi
    while IFS= read -r relative; do
        [[ -n "$relative" ]] || continue
        path="$payload/$relative"
        if [[ ! -s "$path" || ! -f "$path" || -L "$path" || $(realpath -e -- "$path") != "$path" ]]; then
            printf 'Missing Gradle feature payload: %s\n' "$relative" >&2
            bad=1
            continue
        fi
        if [[ $relative == *.lxc ]]; then
            magic=$(od -An -v -tx1 -N8 -- "$path" | tr -d '[:space:]')
            if [[ $magic != 4c4158414f54310a && $magic != 4c4158414f54320a && $magic != 4c41584c4942310a ]]; then
                printf 'Unrecognized Gradle native artifact header: %s\n' "$relative" >&2
                bad=1
            fi
        fi
    done < "$work/inventory"
    if [[ -e "$payload/native-startup/.offline-proof-only" ]]; then
        echo 'Offline proof startup assets are not a Gradle release payload.' >&2
        bad=1
    fi
    # Normal release selects Studio's linked project export; this optional
    # compatibility asset is neither an export prerequisite nor a producer receipt.
    path="$payload/apk-template/laxis-runtime.apk"
    if [[ -e "$path" || -L "$path" ]]; then
        if [[ ! -s "$path" || ! -f "$path" || -L "$path" || $(realpath -e -- "$path") != "$path" ]] ||
                (( $(stat -c %s -- "$path") > 48 * 1024 * 1024 )) ||
                ! unzip -Z1 "$path" | head -c 8193 > "$work/template-entries" ||
                ! "$bootstrap" call-task "$policy" studio-verify-optional-app-template "$work/template-entries" ||
                ! (set -o pipefail; unzip -p "$path" assets/laxis-linked | cmp -s - <(printf 'LAXIS-LINKED-APP-1\n')); then
            echo 'Optional Gradle app template must match the linked-only archive contract.' >&2
            bad=1
        fi
    fi
    path="$payload/studio-upgrade-baseline"
    if [[ -f "$path" && -s "$path" && ! -L "$path" && $(realpath -e -- "$path") == "$path" ]] &&
            { [[ $(stat -c %s -- "$path") -gt 192 ]] ||
              ! "$bootstrap" call-task "$policy" studio-verify-gradle-baseline "$path" ||
              ! write_studio_upgrade_baseline "$bootstrap" "$work" "$work/upgrade-expected" ||
              ! cmp -s -- "$path" "$work/upgrade-expected"; }; then
        echo 'Gradle upgrade baseline does not identify this pinned Studio Git tree and source.' >&2
        bad=1
    fi
    # The reviewed runtime currently has no producer for a trusted, bundled
    # Git executable stage. A certificate alone cannot satisfy that contract.
    if [[ ! -f "$payload/git-tooling-policy.lxd" || -L "$payload/git-tooling-policy.lxd" ]]; then
        echo 'Missing Gradle feature payload: git-tooling-policy.lxd (verified external tool ownership)' >&2
        bad=1
    elif ! "$bootstrap" call-task "$policy" studio-verify-gradle-git-metadata "$payload/git-tooling-policy.lxd"; then
        bad=1
    fi
    (( bad == 0 ))
}

case ${1:-} in
    --build-native-gradle-core-receipt)
        [[ $# == 4 ]] || { echo "Usage: $0 --build-native-gradle-core-receipt OFFLINE_BOOTSTRAP NDK_CLANG NEW_EXECUTABLE" >&2; exit 2; }
        bootstrap=$(realpath -e -- "$2")
        clang=$(realpath -e -- "$3")
        out=$(realpath -e -- "$(dirname -- "$4")")/$(basename -- "$4")
        [[ -x "$bootstrap" && -x "$clang" && ! -e "$out" && ! -L "$out" ]]
        work=$(mktemp -d -- "$(dirname -- "$out")/.laxis-receipt.XXXXXXXX")
        trap 'rm -rf -- "$work"' EXIT
        managed="$root/compiler/laxis/integrated/managed"
        {
            for unit in require bits lane 'control-name-member?' 'control-syntax-name?' \
                'control-global-name?' closed-phase independent-ir-program standalone-i64-decisions \
                standalone-workspace standalone-reader-backend closed-source-units \
                closed-callbacks closed-startup; do
                cat -- "$managed/arm64-$unit.lxs"; printf '\n'
            done
            cat -- "$root/scripts/studio-gradle-core-receipt-emitter.lxs"
        } > "$work/compiler.lxs"
        # This is explicit compiler-generation provenance only. No bootstrap
        # executable, interpreter, or filesystem provider is linked.
        "$bootstrap" call-task "$work/compiler.lxs" emit-gradle-core-receipt-native \
            "$root/scripts/studio-gradle-core-receipt-native.lxs" > "$work/receipt-assembly"
        "$clang" --target=aarch64-linux-android26 -static -nostdlib++ -Wl,--gc-sections -s \
            -x assembler "$work/receipt-assembly" -o "$work/receipt"
        chmod 0555 -- "$work/receipt"
        ln -T -- "$work/receipt" "$out"
        ;;
    --emit-native-gradle-core-receipt)
        (( $# == 13 || $# == 14 )) ||
            { echo "Usage: $0 --emit-native-gradle-core-receipt LEAF LEAF_SHA256 LAUNCHER_ROWS ROWS_SHA256 REVISION TREE BOOTSTRAP_SHA256 GRAPH_SHA256 SOURCE_SHA256 STUDIO_SHA256 EDITOR_SHA256 CLI_SHA256 [QEMU]" >&2; exit 2; }
        [[ -f "$2" && -x "$2" && ! -L "$2" && -f "$4" && ! -L "$4" &&
            $3 =~ ^[0-9a-f]{64}$ && $5 =~ ^[0-9a-f]{64}$ ]]
        work=$(mktemp -d)
        trap 'rm -rf -- "$work"' EXIT
        install -m 0500 -- "$2" "$work/receipt"
        head -c 4161 -- "$4" > "$work/launcher.sha256"
        [[ $(core_file_digest "$work/receipt") == "$3" ]] ||
            { echo 'Native receipt runner checksum mismatch.' >&2; exit 2; }
        [[ $(core_file_digest "$work/launcher.sha256") == "$5" ]] ||
            { echo 'Native receipt launcher checksum mismatch.' >&2; exit 2; }
        chmod 0400 -- "$work/launcher.sha256"
        export LC_ALL=C
        # Bash preserves the final LF through EOF; success means it read NUL.
        # An argv string cannot carry NUL. Never silently truncate the frame.
        if IFS= read -r -d '' rows < "$work/launcher.sha256"; then
            echo 'Native receipt launcher rows may not contain NUL.' >&2
            exit 2
        fi
        runner=()
        if (( $# == 14 )); then runner+=("$(realpath -e -- "${14}")"); fi
        "${runner[@]}" "$work/receipt" "$6" "$7" "$8" "$9" "${10}" "$rows" "${11}" "${12}" "${13}"
        ;;
    --stage-gradle-upgrade-baseline)
        [[ $# == 3 ]] || { echo "Usage: $0 --stage-gradle-upgrade-baseline BOOTSTRAP NEW_BASELINE_FILE" >&2; exit 2; }
        bootstrap=$(realpath -e -- "$2")
        out=$(realpath -e -- "$(dirname -- "$3")")/$(basename -- "$3")
        [[ -x "$bootstrap" && ! -e "$out" && ! -L "$out" ]]
        work=$(mktemp -d -- "$(dirname -- "$out")/.laxis-baseline.XXXXXXXX")
        trap 'rm -rf -- "$work"' EXIT
        if ! write_studio_upgrade_baseline "$bootstrap" "$work" "$work/studio-upgrade-baseline"; then
            echo 'Cannot stage upgrade metadata for this pinned Studio Git tree and source.' >&2
            exit 1
        fi
        ln -T -- "$work/studio-upgrade-baseline" "$out"
        printf 'Staged Git-bound Studio upgrade metadata: %s (no activation image or APK built)\n' "$out"
        ;;
    --stage-gradle-git-policy)
        [[ $# == 3 ]] || { echo "Usage: $0 --stage-gradle-git-policy BOOTSTRAP NEW_POLICY_FILE" >&2; exit 2; }
        bootstrap=$(realpath -e -- "$2")
        out=$(realpath -e -- "$(dirname -- "$3")")/$(basename -- "$3")
        [[ -x "$bootstrap" && ! -e "$out" && ! -L "$out" ]]
        work=$(mktemp -d -- "$(dirname -- "$out")/.laxis-git-policy.XXXXXXXX")
        trap 'rm -rf -- "$work"' EXIT
        "$bootstrap" call-task "$policy" studio-gradle-emit-git-tooling-policy > "$work/git-tooling-policy.lxd"
        "$bootstrap" call-task "$policy" studio-verify-gradle-git-metadata "$work/git-tooling-policy.lxd"
        ln -T -- "$work/git-tooling-policy.lxd" "$out"
        printf 'Staged Git tooling ownership policy: %s (no Git executable, CA, or APK staged)\n' "$out"
        ;;
    --stage-gradle-source-companions)
        [[ $# == 3 ]] || { echo "Usage: $0 --stage-gradle-source-companions BOOTSTRAP NEW_OUTPUT_DIRECTORY" >&2; exit 2; }
        bootstrap=$(realpath -e -- "$2")
        out=$(realpath -e -- "$(dirname -- "$3")")/$(basename -- "$3")
        [[ -x "$bootstrap" && ! -e "$out" && ! -L "$out" ]]
        export GIT_NO_REPLACE_OBJECTS=1
        revision=$(git -C "$root" rev-parse --verify HEAD)
        work=$(mktemp -d)
        pending=
        trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -rf -- "$pending"; fi' EXIT
        mkdir "$work/source"
        "$bootstrap" call-task "$policy" studio-gradle-companion-inventory > "$work/sources"
        while IFS=$'\t' read -r path asset doc; do
            [[ -n "$path" ]] || continue
            [[ -f "$root/$path" && ! -L "$root/$path" ]]
            mkdir -p -- "$(dirname -- "$work/source/$path")"
            git -C "$root" cat-file blob "$revision:$path" > "$work/source/$path"
            if ! cmp -s -- "$root/$path" "$work/source/$path"; then
                printf 'Local companion source differs from the selected commit: %s\n' "$path" >&2
                exit 1
            fi
            if [[ "$doc" != - ]]; then
                [[ -f "$root/$doc" && ! -L "$root/$doc" ]]
                git -C "$root" cat-file blob "$revision:$doc" > "$work/packaged-doc"
                if ! cmp -s -- "$root/$doc" "$work/packaged-doc" || ! cmp -s -- "$work/source/$path" "$work/packaged-doc"; then
                    printf 'Startup companion differs from its packaged source copy: %s\n' "$path" >&2
                    exit 1
                fi
            fi
            (cd -- "$work/source" && sha256sum -- "$path") >> "$work/source-hashes"
        done < "$work/sources"
        example="$work/source/examples/standalone-counter"
        (cd -- "$example" && "$bootstrap" run src/counter.lxs tests/counter-tests.lxs) > "$work/counter-tests.log"
        grep -Fq 'Standalone Counter: 22 dispatch and view assertions passed' "$work/counter-tests.log"
        bash "$root/compiler/laxis/build-closed-source-assembly.sh" --boxed-app "$bootstrap" "$work/counter.S" \
            "$example/src/counter.lxs" "$example/src/project-entry.lxs"
        grep -Eq '^(laxis_native_app_dispatch:|[.]set laxis_native_app_dispatch,)' "$work/counter.S"
        (cd -- "$work/source" && sha256sum --quiet --strict -c "$work/source-hashes")
        pending=$(mktemp -d -- "$(dirname -- "$out")/.laxis-gradle-sources.XXXXXXXX")
        while IFS=$'\t' read -r path asset doc; do
            [[ -n "$path" && "$asset" != - ]] || continue
            install -D -m 0644 "$work/source/$path" "$pending/assets/$asset"
        done < "$work/sources"
        assembly=$(sha256sum -- "$work/counter.S")
        "$bootstrap" call-task "$policy" studio-gradle-companion-receipt "$revision" "$work/source-hashes" \
            "${assembly%% *}" > "$pending/source-companions-proof.lxd"
        mv -nT -- "$pending" "$out"
        [[ ! -e "$pending" ]]
        pending=
        printf 'Staged six original startup companions and the tested counter starter sources: %s (source only)\n' "$out"
        ;;
    --stage-gradle-wiki)
        [[ $# == 3 ]] || { echo "Usage: $0 --stage-gradle-wiki BOOTSTRAP NEW_OUTPUT_DIRECTORY" >&2; exit 2; }
        bootstrap=$(realpath -e -- "$2")
        out=$(realpath -e -- "$(dirname -- "$3")")/$(basename -- "$3")
        [[ -x "$bootstrap" && ! -e "$out" && ! -L "$out" ]]
        work=$(mktemp -d)
        pending=
        trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -rf -- "$pending"; fi' EXIT
        mkdir "$work/source"
        "$bootstrap" call-task "$policy" studio-gradle-wiki-source-inventory > "$work/source-list"
        while IFS= read -r path; do
            [[ -n "$path" ]] || continue
            [[ -f "$root/$path" && ! -L "$root/$path" ]]
            install -D -m 0644 "$root/$path" "$work/source/$path"
            (cd -- "$work/source" && sha256sum -- "$path") >> "$work/source-hashes"
        done < "$work/source-list"
        display="$root/android/app/src/main/assets/docs/wiki-display.json"
        [[ -s "$display" && -f "$display" && ! -L "$display" ]]
        install -m 0644 "$display" "$work/approved.json"
        cat "$root/lib/laxon.lxs" "$root/scripts/linked-standalone-manifest.lxs" "$policy" > "$work/wiki-policy.lxs"
        "$bootstrap" call-task "$work/wiki-policy.lxs" studio-gradle-wiki-inputs "$work/approved.json" > "$work/display-input-hashes"
        (cd -- "$work/source" && sha256sum --quiet --strict -c "$work/display-input-hashes")
        (cd -- "$work/source" && "$bootstrap" run lib/sequence.lxs lib/ui.lxs lib/wiki.lxs ide/wiki-ui.lxs scripts/export-wiki-display.lxs) > "$work/rendered"
        "$bootstrap" call-task "$work/wiki-policy.lxs" studio-gradle-verify-wiki-display "$work/approved.json" "$work/rendered"
        (cd -- "$work/source" && sha256sum --quiet --strict -c "$work/source-hashes")
        pending=$(mktemp -d -- "$(dirname -- "$out")/.laxis-gradle-wiki.XXXXXXXX")
        install -D -m 0644 "$work/approved.json" "$pending/assets/docs/wiki-display.json"
        display_digest=$(sha256sum -- "$pending/assets/docs/wiki-display.json")
        "$bootstrap" call-task "$work/wiki-policy.lxs" studio-gradle-wiki-receipt "${display_digest%% *}" "$work/source-hashes" > "$pending/wiki-proof.lxd"
        mv -nT -- "$pending" "$out"
        [[ ! -e "$pending" ]]
        pending=
        printf 'Staged immutable Wiki assets only: %s (no compiled library or APK built)\n' "$out"
        ;;
    --verify-gradle-joint-elf)
        [[ $# == 3 ]] || exit 2
        verify_joint_run_core "$2" "$3"
        ;;
    --verify-gradle-debug-elf)
        [[ $# == 3 ]] || exit 2
        verify_gradle_debug_elf "$2" "$3"
        ;;
    --verify-gradle-core)
        shift
        verified_debug=false
        if [[ ${1:-} == --verified-debug ]]; then
            verified_debug=true
            shift
        fi
        [[ $# == 3 ]] || exit 2
        work=$(mktemp -d)
        trap 'rm -rf -- "$work"' EXIT
        verify_core "$1" "$2" "$3" "$work" "$verified_debug"
        ;;
    --check-gradle-features)
        [[ $# == 3 ]] || exit 2
        work=$(mktemp -d)
        trap 'rm -rf -- "$work"' EXIT
        verify_features "$2" "$3" "$work"
        ;;
    --stage-gradle-core)
        shift
        native_profile=()
        verified_debug=false
        mixed_requested=false
        while [[ ${1:-} == --mixed-worker-retention || ${1:-} == --verified-debug ]]; do
            case "$1" in
                --mixed-worker-retention)
                    [[ $mixed_requested == false ]] || exit 2
                    mixed_requested=true
                    native_profile+=(-DLAXIS_ENABLE_MIXED_WORKER_RETENTION=ON)
                    ;;
                --verified-debug)
                    [[ $verified_debug == false ]] || exit 2
                    verified_debug=true
                    native_profile+=(-DLAXIS_ENABLE_STUDIO_VERIFIED_DEBUG=ON)
                    ;;
            esac
            shift
        done
        (( $# >= 5 )) || { echo "Usage: $0 --stage-gradle-core [--mixed-worker-retention] [--verified-debug] BOOTSTRAP SDK NDK NEW_OUTPUT ordered .lxs SOURCES..." >&2; exit 2; }
        bootstrap=$(realpath -e -- "$1")
        sdk=$(realpath -e -- "$2")
        ndk=$(realpath -e -- "$3")
        out=$(realpath -e -- "$(dirname -- "$4")")/$(basename -- "$4")
        [[ -x "$bootstrap" && ! -e "$out" && ! -L "$out" ]]
        shift 4
        approved_sources=()
        declare -A seen=()
        for path in "$@"; do
            [[ $path == /*.lxs && $path != *$'\n'* && $path != *';'* && -f "$path" && ! -L "$path" ]]
            path=$(realpath -e -- "$path")
            [[ -z ${seen[$path]+found} ]]
            seen[$path]=yes
            approved_sources+=("$path")
        done
        cm="$sdk/cmake/3.22.1/bin"
        readelf="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-readelf"
        work=$(mktemp -d)
        pending=
        trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -rf -- "$pending"; fi' EXIT
        export GIT_NO_REPLACE_OBJECTS=1
        revision=$(git -C "$root" rev-parse --verify HEAD^{commit})
        if ! git -C "$root" diff --quiet "$revision" --; then
            echo 'Commit the Studio release inputs before staging the native core.' >&2
            exit 1
        fi
        tree=$(snapshot_studio_core "$root" "$work" "$revision")
        # Preserve declaration order and original basenames while isolating
        # each external launcher source from further writes to the original.
        launch_inputs=()
        (( ${#approved_sources[@]} <= 64 ))
        for path in "${approved_sources[@]}"; do
            name=${path##*/}
            [[ "$name" != *$'\r'* ]]
            launcher="$work/launch/${#launch_inputs[@]}/$name"
            install -D -m 0444 -- "$path" "$launcher"
            launch_inputs+=("$launcher")
            core_file_digest "$launcher" >> "$work/launcher.sha256"
        done
        ordered=$(IFS=';'; printf '%s' "${launch_inputs[*]}")
        install -m 0555 -- "$bootstrap" "$work/bootstrap"
        compiler_digest=$(core_file_digest "$work/bootstrap")
        "$cm/cmake" -G Ninja -DCMAKE_MAKE_PROGRAM="$cm/ninja" \
            -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
            -DCMAKE_BUILD_TYPE=Release -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -DLAXIS_VERIFY_STUDIO_JNI=OFF \
            "-DLAXIS_STUDIO_BOOTSTRAP=$work/bootstrap" "-DLAXIS_RELEASE_STANDALONE_SOURCES=$ordered" \
            "${native_profile[@]}" -S "$work/source/android/app/src/main/cpp" -B "$work/native"
        # Full seed code generation is memory and scratch intensive; use a fixed
        # single worker for the same bounded schedule as the release proof.
        "$cm/cmake" --build "$work/native" --target lisp_studio laxis_editor lisp --parallel 1
        # The linked binaries and the build plan are final. Drop the largest
        # private generated listing before staging a second copy of the binaries.
        rm -f -- "$work/native/laxis_studio_seed-seed.S"
        pending=$(mktemp -d -- "$(dirname -- "$out")/.laxis-gradle-core.XXXXXXXX")
        mkdir -p "$pending/jniLibs/arm64-v8a"
        core="$pending/jniLibs/arm64-v8a"
        for lib in liblisp_studio.so liblaxis_editor.so; do
            install -m 0755 "$work/native/$lib" "$core/$lib"
        done
        install -m 0755 "$work/native/libnativelisp_cli.so" "$core/libnativelisp_cli.so"
        policy="$work/source/scripts/studio-gradle-payload.lxs" verify_core "$work/bootstrap" "$readelf" "$core" "$work" "$verified_debug"
        printf '%s\n' 'Verified Mixed Run worker retention in Studio JNI and bundled CLI.'
        receipt=studio-gradle-core-stage-receipt
        debug_digests=()
        if [[ $verified_debug == true ]]; then
            receipt=studio-gradle-verified-debug-stage-receipt
            for unit in debug-compile-boxed-bridge-data debug-compile-owner-retained-activation-data closed-library-activation; do
                path="$work/native/laxis_studio_seed-$unit.lxd"
                [[ -s "$path" && -f "$path" && ! -L "$path" ]]
                debug_digests+=("$(core_file_digest "$path")")
            done
        fi
        "$work/bootstrap" call-task "$work/source/scripts/studio-gradle-payload.lxs" "$receipt" \
            "$revision" "$tree" "$compiler_digest" "$(core_file_digest "$work/native/build.ninja")" \
            "$(core_file_digest "$work/source/android/app/src/main/assets/studio.lxs")" "$work/launcher.sha256" \
            "$(core_file_digest "$core/liblisp_studio.so")" "$(core_file_digest "$core/liblaxis_editor.so")" \
            "$(core_file_digest "$core/libnativelisp_cli.so")" "${debug_digests[@]}" > "$pending/core-build-proof.lxd"
        mv -nT -- "$pending" "$out"
        [[ ! -e "$pending" ]]
        pending=
        printf 'Staged three verified Studio core ELF structures: %s (startup not run; no APK built)\n' "$out"
        ;;
    *)
        printf '%s\n' 'The legacy C++ Termux APK builder is disconnected. Use the native Android build after the LAXIS runtime cutover is complete.' >&2
        exit 1
        ;;
esac
