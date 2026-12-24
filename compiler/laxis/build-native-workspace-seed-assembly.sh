#!/usr/bin/env bash
# Offline extraction and direct ARM64 lowering of a build-owned Studio seed.
set -euo pipefail
# Build independent objects for the opt-in retained Conditions profile.
if [[ ${1:-} == --condition-compiler-object || ${1:-} == --condition-metadata-object ||
      ${1:-} == --condition-activation-object || ${1:-} == --condition-runtime-object ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --condition-{compiler,metadata,activation,runtime}-object LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    out=$(realpath -- "$(dirname -- "$3")")/$(basename -- "$3")
    [[ -x "$bootstrap" && ! -L "$out" && ( ! -e "$out" || -f "$out" ) ]] || exit 2
    work=$(mktemp -d)
    pending=
    trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -f -- "$pending"; fi' EXIT
    integrated="$root/integrated"
    managed="$integrated/managed"
    {
        while IFS= read -r unit; do
            cat -- "$integrated/${unit%.lxc}.lxs"
            printf '\n'
        done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$integrated/load-compiler.lxs")
        for unit in closed-boxed-startup closed-callbacks closed-startup closed-source-units \
            standalone-reader-backend standalone-i64-decisions standalone-workspace \
            independent-ir-program boxed-restart-abi-emitter boxed-compiler-source-pack; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$integrated/boxed-condition-profile.lxs" "$integrated/boxed-condition-profile-build.lxs" \
            "$integrated/boxed-restart-link-plan.lxs" "$integrated/boxed-restart-text-words.lxs" \
            "$managed/arm64-studio-condition-compiler-object.lxs" "$managed/arm64-studio-condition-objects.lxs"
    } > "$work/compiler.lxs"
    pending=$(mktemp --tmpdir="$(dirname -- "$out")" .laxis-condition-XXXXXXXX)
    runtime="$root/android-runtime"
    if [[ $1 == --condition-metadata-object || $1 == --condition-activation-object ]]; then
        "$bootstrap" call-task "$work/compiler.lxs" emit-condition-profile-build-helpers \
            "$integrated/boxed-restart-link-plan.lxs" "$managed/arm64-boxed-restart-abi-emitter.lxs" \
            > "$work/qualified.lxs"
        cat -- "$work/qualified.lxs" >> "$work/compiler.lxs"
    fi
    case "$1" in
      --condition-compiler-object)
        "$bootstrap" call-task "$work/compiler.lxs" emit-studio-condition-compiler-object \
            "$runtime/studio_boxed_selection_catalogue.lxd" "$managed" \
            "$integrated/boxed-condition-profile.lxs" > "$pending" ;;
      --condition-metadata-object)
        "$bootstrap" call-task "$work/compiler.lxs" emit-studio-condition-metadata-object \
            "$integrated/boxed-restart-link-plan.lxs" "$integrated/boxed-condition-profile-build.lxs" \
            "$work/qualified.lxs" "$runtime/native_boxed_condition_producer.lxs" \
            "$integrated/boxed-condition-profile.lxs" "$managed" > "$pending" ;;
      --condition-activation-object)
        "$bootstrap" call-task "$work/compiler.lxs" emit-studio-condition-activation-object \
            "$runtime/native_boxed_restart_image.lxs" "$runtime/native_boxed_restart_imports.lxs" \
            "$runtime/native_boxed_condition_owner.lxs" > "$pending" ;;
      --condition-runtime-object)
        "$bootstrap" call-task "$work/compiler.lxs" emit-studio-condition-runtime-object "$runtime" > "$pending" ;;
    esac
    test -s "$pending"
    mv -fT -- "$pending" "$out"
    pending=
    exit 0
fi
# Build only the opt-in, directly linked starter runner. The explicitly chosen
# offline bootstrap executes the LAXIS compiler sources for this generation;
# it is not linked into, nor invoked by, the resulting executable.
if [[ ${1:-} == --build-starter-template-native-leaf ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --build-starter-template-native-leaf OFFLINE_BOOTSTRAP NDK_CLANG ASSEMBLY_RUNTIME_DIR OUTPUT" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    clang=$(realpath -- "$3")
    runtime=$(realpath -- "$4")
    out=$(realpath -- "$(dirname -- "$5")")/$(basename -- "$5")
    [[ -x "$bootstrap" && -x "$clang" && ! -L "$out" && ( ! -e "$out" || -f "$out" ) ]] || exit 2
    work=$(mktemp -d)
    pending=
    trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -f -- "$pending"; fi' EXIT
    archives=()
    for name in liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a; do
        source="$runtime/$name"
        [[ -f "$source" && ! -L "$source" ]] || exit 2
        install -m 0444 -- "$source" "$work/$name"
        mapfile -t members < <("$(dirname "$clang")/llvm-ar" t "$work/$name")
        (( ${#members[@]} > 0 )) || exit 2
        for member in "${members[@]}"; do
            [[ "$member" =~ ^[[:alnum:]_-]+\.S\.o$ ]] ||
                { echo "Starter leaf requires assembly-only release archives: $name" >&2; exit 2; }
        done
        archives+=("$work/$name")
    done
    managed="$root/integrated/managed"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
            standalone-reader-backend closed-source-units closed-callbacks closed-startup closed-boxed-startup; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/studio_starter_template_native_emitter.lxs"
    } > "$work/compiler.lxs"
    "$bootstrap" call-task "$work/compiler.lxs" emit-direct "$root/studio_starter_template_source.lxs" > "$work/owner"
    "$bootstrap" call-task "$work/compiler.lxs" emit-adapter "$root/studio_starter_template_native_cli.lxs" > "$work/platform"
    for unit in owner platform; do
        "$clang" --target=aarch64-linux-android26 -x assembler -c "$work/$unit" -o "$work/$unit.o"
    done
    pending=$(mktemp --tmpdir="$(dirname -- "$out")" .laxis-starter-leaf-XXXXXXXX)
    "$clang" --target=aarch64-linux-android26 -static -nostdlib++ -Wl,--gc-sections -s \
        "$work/platform.o" "$work/owner.o" -Wl,--start-group "${archives[@]}" -Wl,--end-group -o "$pending"
    chmod 0555 -- "$pending"
    mv -T -- "$pending" "$out"
    pending=
    exit
fi
# Generate the optional, build-owned Counter provider without compiling a
# full Studio seed. Use one pinned commit for both files, not loose assets.
if [[ ${1:-} == --starter-template-source || ${1:-} == --starter-template-source-native ]]; then
    native=false
    if [[ $1 == --starter-template-source-native ]]; then
        (( $# == 4 || $# == 5 )) || { echo "Usage: $0 --starter-template-source-native VERIFIED_ARM64_LEAF SHA256 OUTPUT.lxs [QEMU]" >&2; exit 2; }
        native=true
        export GIT_NO_REPLACE_OBJECTS=1
    else
        (( $# == 3 )) || { echo "Usage: $0 --starter-template-source LAXIS_BOOTSTRAP OUTPUT.lxs" >&2; exit 2; }
    fi
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    repo=$(git -C "$root" rev-parse --show-toplevel)
    commit=$(git -C "$repo" rev-parse --verify HEAD^{commit})
    [[ "$commit" =~ ^[0-9a-f]{64}$ ]] || { echo "Invalid starter build provenance" >&2; exit 2; }
    bootstrap=$(realpath -- "$2")
    output=$3
    if [[ $native == true ]]; then output=$4; fi
    out=$(realpath -- "$(dirname -- "$output")")/$(basename -- "$output")
    [[ "$out" == *.lxs && ! -L "$out" && ( ! -e "$out" || -f "$out" ) ]] || exit 2
    work=$(mktemp -d)
    pending=
    trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -f -- "$pending"; fi' EXIT
    capture() {
        local path=$1 destination=$2 metadata object
        metadata=$(git -C "$repo" ls-tree --format='%(objectmode) %(objecttype)' "$commit" -- "$path")
        [[ "$metadata" == '100644 blob' ]] || { echo "Invalid build-owned starter blob: $path" >&2; return 1; }
        [[ -f "$repo/$path" && ! -L "$repo/$path" ]] || {
            echo "Missing or linked starter input: $path" >&2; return 1;
        }
        object=$(git -C "$repo" rev-parse --verify "$commit:$path")
        git -C "$repo" cat-file blob "$object" > "$destination"
        [[ $(git -C "$repo" hash-object --stdin < "$destination") == "$object" ]] || {
            echo "Invalid starter blob content: $path" >&2; return 1;
        }
        cmp -s -- "$destination" "$repo/$path" || { echo "Starter input differs from selected commit: $path" >&2; return 1; }
    }
    capture examples/standalone-counter/src/counter.lxs "$work/counter.lxs"
    capture examples/standalone-counter/tests/counter-tests.lxs "$work/tests.lxs"
    pending=$(mktemp --tmpdir="$(dirname -- "$out")" .laxis-starter-provider-XXXXXXXX.lxs)
    if [[ $native == true ]]; then
        [[ $3 =~ ^[0-9a-f]{64}$ && -f "$bootstrap" && -x "$bootstrap" ]] || exit 2
        install -m 0500 -- "$bootstrap" "$work/starter-leaf"
        digest=$(sha256sum -- "$work/starter-leaf")
        [[ ${digest%% *} == "$3" ]] || { echo "Starter leaf digest mismatch" >&2; exit 2; }
        runner=()
        if (( $# == 5 )); then runner+=("$(realpath -- "$5")"); fi
        export LC_ALL=C
        (( $(wc -c < "$work/counter.lxs") <= 4096 && $(wc -c < "$work/tests.lxs") <= 4096 )) ||
            { echo "Native starter inputs exceed the argv limit" >&2; exit 2; }
        # Bash writes all bytes through EOF, including trailing LF. A
        # successful NUL-delimited read means the blob is not argv-safe.
        if IFS= read -r -d '' counter < "$work/counter.lxs" ||
           IFS= read -r -d '' tests < "$work/tests.lxs"; then
            echo "Starter sources may not contain NUL" >&2
            exit 2
        fi
        "${runner[@]}" "$work/starter-leaf" "$counter" "$tests" "$commit" > "$pending"
    else
        "$bootstrap" call-task "$root/studio_starter_template_source.lxs" emit-starter-template-source \
            "$work/counter.lxs" "$work/tests.lxs" "$commit" > "$pending"
    fi
    mv -T -- "$pending" "$out"
    pending=
    exit
fi
if [[ ${1:-} == --starter-journal-companion ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --starter-journal-companion LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY OUTPUT_ABI_ASSEMBLY" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    repo=$(git -C "$root" rev-parse --show-toplevel)
    commit=$(git -C "$repo" rev-parse --verify HEAD^{commit})
    [[ "$commit" =~ ^[0-9a-f]{64}$ ]] || exit 2
    bootstrap=$(realpath -- "$2")
    out=$(realpath -- "$(dirname -- "$3")")/$(basename -- "$3")
    abi=$(realpath -- "$(dirname -- "$4")")/$(basename -- "$4")
    [[ "$out" != "$abi" && ! -L "$out" && ( ! -e "$out" || -f "$out" ) &&
        ! -L "$abi" && ( ! -e "$abi" || -f "$abi" ) ]] || exit 2
    work=$(mktemp -d)
    pending=
    pending_abi=
    trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -f -- "$pending"; fi; if [[ -n "$pending_abi" ]]; then rm -f -- "$pending_abi"; fi' EXIT
    pin_starter_source() {
        local path=$1 destination="$work/repo/$1" type
        type=$(git -C "$repo" ls-tree --format='%(objectmode) %(objecttype)' "$commit" -- "$path")
        [[ "$type" == '100644 blob' && -f "$repo/$path" && ! -L "$repo/$path" ]] || {
            echo "Invalid build-owned starter companion source: $path" >&2; return 1;
        }
        mkdir -p -- "$(dirname -- "$destination")"
        git -C "$repo" cat-file blob "$commit:$path" > "$destination"
        cmp -s -- "$destination" "$repo/$path" || {
            echo "Starter companion source differs from selected commit: $path" >&2; return 1;
        }
    }
    entry=examples/standalone-counter/src/counter.lxs
    checks=examples/standalone-counter/tests/counter-tests.lxs
    emitter=compiler/laxis/studio_starter_template_source.lxs
    abi_source=compiler/laxis/standalone-runtime/studio-boot-io.S
    for path in "$entry" "$checks" "$emitter" "$abi_source"; do
        pin_starter_source "$path"
    done
    "$bootstrap" call-task "$work/repo/$emitter" emit-starter-template-source \
        "$work/repo/$entry" "$work/repo/$checks" "$commit" > "$work/provider.lxs"
    for path in lib/sequence.lxs android/app/src/main/assets/studio.lxs ide/project-system.lxs \
        android/app/src/main/assets/docs/standalone-app-plan.lxs \
        compiler/laxis/studio_starter_companion_source.lxs \
        compiler/laxis/android-runtime/native_request_sha256.lxs \
        compiler/laxis/android-runtime/studio_starter_live_workspace.lxs \
        compiler/laxis/android-runtime/studio_starter_wire.lxs; do
        pin_starter_source "$path"
    done
    for unit in project_dependency project_export android_starter starter_owner_plan starter_owned_request \
        starter_journal starter_issuance starter_exact_intent starter_owner_service starter_companion; do
        pin_starter_source "compiler/laxis/android-runtime/studio_$unit.lxs"
    done
    managed=compiler/laxis/integrated/managed
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
            standalone-reader-backend closed-source-units closed-callbacks closed-startup \
            closed-boxed-startup workspace-seed-producer; do
            pin_starter_source "$managed/arm64-$unit.lxs"
            cat -- "$work/repo/$managed/arm64-$unit.lxs"; printf '\n'
        done
        for unit in arm64_real_power_kernel arm64_worker_platform; do
            pin_starter_source "compiler/laxis/android-runtime/$unit.lxs"
            cat -- "$work/repo/compiler/laxis/android-runtime/$unit.lxs"; printf '\n'
        done
        cat -- "$work/repo/compiler/laxis/studio_starter_companion_source.lxs"; printf '\n'
    } > "$work/compiler.lxs"
    cd "$work"
    pending=$(mktemp --tmpdir="$(dirname -- "$out")" .laxis-starter-companion-XXXXXXXX)
    "$bootstrap" call-task "$work/compiler.lxs" emit-starter-companion > "$pending"
    pending_abi=$(mktemp --tmpdir="$(dirname -- "$abi")" .laxis-starter-abi-XXXXXXXX)
    cat -- "$work/repo/$abi_source" > "$pending_abi"
    if ! cmp -s -- "$pending_abi" "$abi"; then mv -T -- "$pending_abi" "$abi"; fi
    if ! cmp -s -- "$pending" "$out"; then mv -T -- "$pending" "$out"; fi
    exit
fi

if [[ ${1:-} == --managed-console-owner-assembly ]]; then
    (( $# == 3 )) || { echo "Expected bootstrap and managed Console owner assembly output" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    managed="$root/integrated/managed"
    bootstrap=$(realpath -- "$2")
    output=$(realpath -- "$(dirname -- "$3")")/$(basename -- "$3")
    [[ ! -L "$output" && ( ! -e "$output" || -f "$output" ) ]] || exit 2
    work=$(mktemp -d)
    pending=
    trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -f -- "$pending"; fi' EXIT
    {
        while IFS= read -r unit; do
            cat -- "$root/integrated/${unit%.lxc}.lxs"
            printf '\n'
        done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$root/integrated/load-compiler.lxs")
        for unit in standalone-reader-backend managed-aot-frame-emitter studio-managed-console-replay \
                    studio-managed-console-named-replay \
                    studio-managed-console-owner-object; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
    } > "$work/owner.lxs"
    pending=$(mktemp --tmpdir="$(dirname -- "$output")" .laxis-console-owner-XXXXXXXX)
    "$bootstrap" call-task "$work/owner.lxs" emit-managed-console-owner-object \
        "$root/android-runtime" | cat > "$pending"
    [[ -s "$pending" ]]
    mv -fT -- "$pending" "$output"
    exit 0
fi

# Independently generated optional Project objects, no Studio seed emitted by
# these commands. The canonical selection and all inputs are build-owned.
if [[ ${1:-} == --project-compile-only-compiler || ${1:-} == --project-named-compile-only-compiler ||
      ${1:-} == --project-compile-only-stage || ${1:-} == --project-named-compile-only-stage ||
      ${1:-} == --project-module-set-compiler || ${1:-} == --managed-console-compact-compiler ||
      ${1:-} == --project-linked-build-compiler || ${1:-} == --project-linked-build-stage ]]; then
    (( $# == 3 )) || { echo "Expected optional Project mode, bootstrap and output" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    managed="$root/integrated/managed"
    bootstrap=$(realpath -- "$2")
    output=$(realpath -- "$(dirname -- "$3")")/$(basename -- "$3")
    [[ ! -L "$output" && ( ! -e "$output" || -f "$output" ) ]] || exit 2
    work=$(mktemp -d)
    pending=
    trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -f -- "$pending"; fi' EXIT
    (
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        if [[ $1 != *-stage ]]; then
            for unit in closed-source-units closed-library-set closed-callbacks closed-startup \
                closed-boxed-startup boxed-compiler-source-pack; do
                cat -- "$managed/arm64-$unit.lxs"; printf '\n'
            done
            # This file provides the build-time exact-declaration helper only.
            # No test function enters the emitted closure or is linked.
            cat -- "$root/tests/aot-compact-owner.lxs" "$managed/arm64-project-compiler-object.lxs"
            if [[ $1 == --project-module-set-compiler ]]; then
                cat -- "$managed/arm64-studio-condition-compiler-object.lxs"
            fi
        else
            cat -- "$managed/arm64-project-compile-only-profile.lxs"
            if [[ $1 == --project-linked-build-stage ]]; then
                cat -- "$managed/arm64-project-linked-build-profile.lxs"
            fi
        fi
    ) > "$work/compiler.lxs"
    # Stream via cat so write failures cannot be hidden by the bootstrap's
    # buffered stdout; pipefail also preserves compilation failures.
    pending=$(mktemp --tmpdir="$(dirname -- "$output")" .laxis-project-XXXXXXXX)
    if [[ $1 == --project-module-set-compiler ]]; then
        "$bootstrap" call-task "$work/compiler.lxs" emit-project-module-set-compiler-object "$managed" | cat > "$pending"
    elif [[ $1 == --project-linked-build-compiler ]]; then
        "$bootstrap" call-task "$work/compiler.lxs" emit-project-linked-build-compiler-object \
            "$root/tests/aot-compact-owner-catalogue.lxd" "$root/integrated" | cat > "$pending"
    elif [[ $1 == --managed-console-compact-compiler ]]; then
        "$bootstrap" call-task "$work/compiler.lxs" emit-managed-console-compiler-object \
            "$root/tests/aot-compact-owner-catalogue.lxd" "$root/integrated" \
            "$managed/arm64-aot-owned-event-packet.lxs" "$managed/arm64-studio-managed-console-compile.lxs" | cat > "$pending"
    elif [[ $1 == --project-compile-only-compiler ]]; then
        "$bootstrap" call-task "$work/compiler.lxs" emit-project-compiler-object \
            "$root/tests/aot-compact-owner-catalogue.lxd" "$root/integrated" \
            "$managed/arm64-aot-owned-event-packet.lxs" "$managed/arm64-studio-project-compile-pair.lxs" | cat > "$pending"
    elif [[ $1 == --project-named-compile-only-compiler ]]; then
        "$bootstrap" call-task "$work/compiler.lxs" emit-project-named-compiler-object \
            "$root/tests/aot-compact-owner-catalogue.lxd" "$root/integrated" \
            "$managed/arm64-project-ordinary-compiler-catalogue.lxd" \
            "$managed/arm64-project-named-compiler-catalogue.lxd" | cat > "$pending"
    else
        runtime="$root/android-runtime"
        cat -- "$runtime"/native_project_compiler_{transfer,pair,child,retained,stage}.lxs > "$work/stage.lxs"
        task=emit-project-compile-only-native
        envelope='()'
        if [[ $1 == --project-named-compile-only-stage ]]; then
            cat -- "$runtime"/native_project_named_{child_argument,stage,lease,packet}.lxs >> "$work/stage.lxs"
            task=emit-project-named-compile-only-native
            envelope="($(cat -- "$runtime"/native_project_named_{forward_frame,run}.lxs))"
        elif [[ $1 == --project-linked-build-stage ]]; then
            cat -- "$runtime/native_project_linked_catalogue_child.lxs" \
                 "$runtime/native_project_linked_build_stage.lxs" \
                 "$runtime/native_project_linked_build_boxed.lxs" >> "$work/stage.lxs"
            task=emit-project-linked-build-native
        else
            cat -- "$runtime"/native_managed_aot_{action,set}.lxs \
                 "$runtime/native_project_compiler_events.lxs" >> "$work/stage.lxs"
            envelope="($(cat -- "$root/standalone-runtime/studio-aot-envelope.lxs"))"
        fi
        "$bootstrap" call-task "$work/compiler.lxs" "$task" \
            "($(cat -- "$runtime/native_project_compiler_controller.lxs"))" \
            "($(cat -- "$work/stage.lxs"))" \
            "$envelope" | cat > "$pending"
    fi
    test -s "$pending"
    mv -T -- "$pending" "$output"
    pending=
    exit
fi
profile=0
project_compile_only=false
project_named_native_run=false
project_linked_build=false
condition_selected_run=false
assets=false
owned_console_assets=false
sparse_queue=false
sparse_audit=false
owned_services=false
mixed_retention=false
mixed_worker_only=false
joint_run=false
joint_call_task=false
if [[ ${1:-} == --native-launch ]]; then
    profile=2
    [[ $# == 5 ]] || { echo "Native launch requires an explicit build-owned entry source" >&2; exit 2; }
    entry=$(realpath -- "$2")
    shift 2
elif [[ ${1:-} == --production-console-assets ]]; then
    profile=3
    assets=true
    shift
elif [[ ${1:-} == --production-sparse-queue-silent ]]; then
    profile=3
    sparse_queue=true
    sparse_audit=3
    shift
elif [[ ${1:-} == --production-sparse-queue-retire ]]; then
    profile=3
    sparse_queue=true
    sparse_audit=2
    shift
elif [[ ${1:-} == --production-sparse-queue-audit ]]; then
    profile=3
    sparse_queue=true
    sparse_audit=true
    shift
elif [[ ${1:-} == --production-sparse-queue ]]; then
    profile=3
    sparse_queue=true
    shift
elif [[ ${1:-} == --production-joint-run || ${1:-} == --production-joint-run-and-tasks ]]; then
    profile=3
    owned_services=true
    mixed_retention=true
    joint_run=true
    if [[ $1 == --production-joint-run-and-tasks ]]; then joint_call_task=true; fi
    shift
    if [[ ${1:-} == --with-owned-console-assets ]]; then
        assets=true
        owned_console_assets=true
        shift
    elif [[ ${1:-} == --with-console-assets ]]; then
        assets=true
        shift
    fi
    if [[ ${1:-} == --with-project-compile-only ]]; then
        [[ $joint_call_task == false && $assets == false ]] ||
            { echo "Project compile-only requires the regular joint profile alone" >&2; exit 2; }
        project_compile_only=true
        shift
    elif [[ ${1:-} == --with-project-named-native-run ]]; then
        [[ $joint_call_task == false && $assets == false ]] ||
            { echo "Named Project native Run requires the regular joint profile alone" >&2; exit 2; }
        project_named_native_run=true
        shift
    elif [[ ${1:-} == --with-project-linked-build ]]; then
        [[ $joint_call_task == false && $assets == false ]] ||
            { echo "Linked Build requires the regular joint profile alone" >&2; exit 2; }
        project_linked_build=true
        shift
    fi
    if [[ ${1:-} == --with-project-compile-only || ${1:-} == --with-project-named-native-run || ${1:-} == --with-project-linked-build ]]; then
        echo "Choose one experimental Project profile" >&2
        exit 2
    fi
elif [[ ${1:-} == --production-mixed-retention || ${1:-} == --production-mixed-retention-worker-assembly ]]; then
    profile=3
    owned_services=true
    mixed_retention=true
    if [[ $1 == --production-mixed-retention-worker-assembly ]]; then mixed_worker_only=true; fi
    shift
elif [[ ${1:-} == --production-owned-services ]]; then
    profile=3
    owned_services=true
    shift
elif [[ ${1:-} == --production-launch ]]; then
    profile=3
    shift
elif [[ ${1:-} == --first-stage ]]; then
    profile=1
    shift
fi
stock_project_module_set=false
if [[ ${1:-} == --with-stock-project-module-set ]]; then
    if [[ $joint_run != true || $assets == true || $project_compile_only == true || $project_named_native_run == true ]]; then
        echo "Stock Project Module Set requires the normal retained joint Run profile" >&2
        exit 2
    fi
    stock_project_module_set=true
    shift
fi
if [[ ${1:-} == --with-condition-selected-run ]]; then
    if [[ $joint_run != true || $assets == true || $project_compile_only == true || $project_named_native_run == true ]]; then
        echo "Selected Conditions requires the normal retained joint Run profile" >&2
        exit 2
    fi
    condition_selected_run=true
    shift
fi
window_preview_owner=false
if [[ ${1:-} == --with-window-preview-owner ]]; then
    if [[ $joint_call_task != true || $assets == true || $project_compile_only == true || $project_named_native_run == true ]]; then
        echo "Window Preview owner requires the separate plain retained joint/tasks profile" >&2
        exit 2
    fi
    window_preview_owner=true
    shift
fi
native_random=false
if [[ ${1:-} == --with-native-random ]]; then
    if [[ $mixed_retention != true || $owned_services != true || $mixed_worker_only == true ]]; then
        echo "Native random requires the linked retained Studio owner" >&2
        exit 2
    fi
    native_random=true
    shift
fi
retained_console_roots=false
if [[ ${1:-} == --with-retained-console-roots ]]; then
    if [[ $joint_call_task != true || $assets == true || $project_compile_only == true || $project_named_native_run == true ]]; then
        echo "Retained Console roots require the plain retained joint/tasks profile" >&2
        exit 2
    fi
    retained_console_roots=true
    shift
fi
retained_console_collect=false
if [[ ${1:-} == --with-retained-console-collect ]]; then
    [[ $retained_console_roots == true ]] || {
        echo "Retained Console collection requires --with-retained-console-roots" >&2; exit 2;
    }
    retained_console_collect=true
    shift
fi
move_preview_replay=false
if [[ ${1:-} == --with-move-preview-replay ]]; then
    [[ $stock_project_module_set == true && $joint_call_task == true && $assets == false ]] ||
        { echo "Move preview replay requires the normal stock project owner" >&2; exit 2; }
    move_preview_replay=true
    shift
fi
debug_compile_only=false
debug_compile_close_latch=false
debug_compile_fixture=false
if [[ ${1:-} == --with-debug-compile-only-admission-replay ||
      ${1:-} == --with-debug-compile-only-close-latch-replay ||
      ${1:-} == --with-debug-compile-fixture-data-replay ]]; then
    [[ $joint_call_task == true && $mixed_retention == true && $assets == false ]] ||
        { echo "Debug compile-only admission replay requires the plain retained joint/tasks profile" >&2; exit 2; }
    debug_compile_only=true
    if [[ $1 == --with-debug-compile-only-close-latch-replay ]]; then debug_compile_close_latch=true; fi
    if [[ $1 == --with-debug-compile-fixture-data-replay ]]; then debug_compile_fixture=true; fi
    shift
fi
debug_verified_activation=false
if [[ ${1:-} == --with-debug-verified-activation-replay ]]; then
    [[ $joint_call_task == true && $mixed_retention == true && $assets == false &&
       $debug_compile_only == false && $move_preview_replay == false ]] ||
        { echo "Verified Debug replay requires the retained joint/tasks profile without another Debug or Move replay" >&2; exit 2; }
    debug_verified_activation=true
    shift
fi
if (( $# != 3 )); then echo "Usage: $0 [--first-stage | --native-launch ENTRY_SOURCE | --production-launch | --production-owned-services | --production-mixed-retention | --production-mixed-retention-worker-assembly | --production-joint-run [--with-console-assets | --with-owned-console-assets | --with-project-compile-only | --with-project-named-native-run | --with-project-linked-build | --with-condition-selected-run] | --production-joint-run-and-tasks [--with-console-assets | --with-owned-console-assets] | --production-console-assets | --production-sparse-queue | --production-sparse-queue-audit | --production-sparse-queue-retire | --production-sparse-queue-silent] [--with-stock-project-module-set] [--with-window-preview-owner] [--with-native-random] [--with-retained-console-roots [--with-retained-console-collect]] [--with-move-preview-replay] [--with-debug-compile-only-admission-replay | --with-debug-compile-only-close-latch-replay | --with-debug-compile-fixture-data-replay | --with-debug-verified-activation-replay] LAXIS_BOOTSTRAP STUDIO_SOURCE OUTPUT_ASSEMBLY" >&2; exit 2; fi
# The stock retained Console owns Window resources. Borrowed and
# asset-enabled session families keep their existing interpreter layout.
window_console=false
if [[ $joint_call_task == true && $assets == false ]]; then window_console=true; fi
bootstrap=$(realpath -- "$1")
source=$(realpath -- "$2")
out=$(realpath -- "$(dirname -- "$3")")/$(basename -- "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
work=$(mktemp -d)
pending=
trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -f -- "$pending"; fi' EXIT
[[ ! -L "$out" && ( ! -e "$out" || -f "$out" ) ]] || exit 2
cd "$work"
if [[ $assets == true ]]; then
    cp "$root/android-runtime/studio_console_compact_root.lxs" console-compact-root.lxs
    cp "$root/android-runtime/studio_project_switch_cache.lxs" project-switch-cache.lxs
    cp "$root/android-runtime/studio_canvas_asset_scope.lxs" console-asset-scope.lxs
    cp "$root/android-runtime/studio_console_asset_worker.lxs" console-asset-worker.lxs
    if [[ $owned_console_assets == true ]]; then
        cp "$root/android-runtime/studio_console_owned_asset_route.lxs" owned-asset-route.lxs
    fi
    bash "$root/build-standalone-ppm-assembly.sh" --canvas-decoder "$bootstrap" "$work/console-asset-decoder.S"
    bash "$root/build-standalone-ppm-assembly.sh" --canvas-image-asset "$bootstrap" "$work/console-asset-reader.S"
fi
head -c 1048577 -- "$source" > studio.lxs
size=$(wc -c < studio.lxs)
(( size > 0 && size <= 1048576 )) || { echo "Studio seed source size limit" >&2; exit 2; }
cp "$root/android-runtime/workspace_seed_policy.lxs" policy.lxs
cp "$root/android-runtime/workspace_seed_scan.lxs" seed_scan.lxs
cp "$root/android-runtime/workspace_seed_publish.lxs" seed_publish.lxs
if (( profile )); then cp "$root/android-runtime/studio_first_stage.lxs" first_stage.lxs; fi
if (( profile>=2 )); then
    cp "$root/android-runtime/studio_launch.lxs" launch.lxs
    cp "$root/android-runtime/studio_owner_storage.lxs" studio-owner-storage.lxs
fi
if (( profile>=2 )); then
    { cat "$root/circular_index_policy.lxs"; printf '\n'
      cat "$root/native_circular_cons.lxs"; printf '\n'
      cat "$root/android-runtime/native_circular_cons_calls.lxs"; printf '\n'
      cat "$root/android-runtime/native_deque.lxs"; } > circular-cons.lxs
    cp "$root/android-runtime/native_linear_sequences.lxs" linear-sequences.lxs
    cp "$root/android-runtime/native_priority_queue.lxs" priority-queue.lxs
    cp "$root/android-runtime/native_ordered_tree.lxs" ordered-tree.lxs
    cp "$root/android-runtime/native_set.lxs" set.lxs
    cp "$root/android-runtime/native_text_lines.lxs" text-lines.lxs
    cp "$root/android-runtime/native_stack_trace.lxs" stack-trace.lxs
    cp "$root/android-runtime/native_trie.lxs" trie.lxs
    cp "$root/android-runtime/native_value_introspection.lxs" value-introspection.lxs
    cp "$root/android-runtime/native_resource_types.lxs" resource-types.lxs
    cp "$root/../../lib/collections.lxs" promise-library.lxs
    cp "$root/android-runtime/native_semaphore.lxs" semaphore.lxs
    cp "$root/android-runtime/studio_lazy_builder.lxs" lazy-builder.lxs
    cp "$root/android-runtime/studio_lazy_sequences.lxs" lazy-sequences.lxs
    cp "$root/android-runtime/native_shared_lazy_array.lxs" shared-lazy-array.lxs
    if [[ $native_random == true ]]; then
        cp "$root/android-runtime/native_studio_random_lazy.lxs" native-studio-random-lazy.lxs
    fi
    cp "$root/android-runtime/native_canvas.lxs" canvas.lxs
    cp "$root/standalone-runtime/ppm-codec.lxs" ppm-codec.lxs
    cp "$root/android-runtime/studio_canvas_conditions.lxs" canvas-conditions.lxs
    cp "$root/android-runtime/native_scalar_math.lxs" scalar-math.lxs
    cp "$root/android-runtime/native_sequence_primitives.lxs" sequence-primitives.lxs
    cp "$root/android-runtime/native_text_values.lxs" text-values.lxs
    cat "$root/android-runtime/native_request_sha256.lxs"         "$root/android-runtime/native_debug_source_fingerprint.lxs" > debug-source-fingerprint.lxs
    cp "$root/android-runtime/native_debug_source_fingerprint_owner.lxs" debug-source-fingerprint-owner.lxs
    cp "$root/android-runtime/native_function_metadata.lxs" function-metadata.lxs
    cp "$root/android-runtime/native_record_apply.lxs" record-apply.lxs
    cp "$root/android-runtime/native_restart_transfer.lxs" restart-transfer.lxs
    cp "$root/android-runtime/native_test.lxs" native-test.lxs
    cp "$root/android-runtime/native_grapheme_ranges.lxd" grapheme-ranges.lxd
    cp "$root/android-runtime/native_graph.lxs" graph.lxs
    cp "$root/android-runtime/native_doubly_linked_list.lxs" doubly-linked.lxs
    cp "$root/android-runtime/native_dictionary_pairs.lxs" dictionary-pairs.lxs
    cat "$managed"/arm64-{control-name-member?,control-syntax-name?,control-global-name?,closed-phase,independent-ir-program,independent-ir-assembly,studio-scalar-tree,studio-scalar-machine}.lxs > scalar-ir.lxs
    cp "$root/android-runtime/studio_scalar_file_build.lxs" scalar-file-build.lxs
    cp "$root/android-runtime/studio_scalar_inspect.lxs" scalar-inspect.lxs
    if (( profile == 3 )); then
        cat "$root/android-runtime/studio_project_run_inputs.lxs" \
            "$root/android-runtime/studio_scalar_run.lxs" \
            "$root/android-runtime/studio_boxed_run_source.lxs" > scalar-run.lxs
    else
        cat "$root/android-runtime/studio_project_run_inputs.lxs" \
            "$root/android-runtime/studio_scalar_run.lxs" > scalar-run.lxs
        cat >> scalar-run.lxs <<'LXS'

(defn studio-native-run-source (source)
    (let ((parsed (host-layout-read source)))
        (if (car parsed) (studio-scalar-run-form (at parsed 1))
            (list false "Native Run expects one plain scalar expression."))))
LXS
    fi
    if [[ $project_linked_build == true ]]; then
        cp "$root/../../ide/project-linked-build.lxs" linked-build-menu.lxs
        cp "$root/android-runtime/studio_project_linked_build_route.lxs" linked-build-route.lxs
    fi
    cp "$root/android-runtime/studio_native_task.lxs" native-task.lxs
    cp "$root/android-runtime/studio_project_test.lxs" project-test.lxs
    if [[ $stock_project_module_set == true ]]; then
        cp "$root/android-runtime/studio_project_linked_test.lxs" project-linked-test.lxs
    fi
    cp "$root/android-runtime/studio-test-explorer-discovery.lxs" test-explorer-discovery.lxs
    cp "$root/android-runtime/studio-test-explorer-run.lxs" test-explorer-run.lxs
    cp "$root/android-runtime/studio-test-explorer-named.lxs" test-explorer-named.lxs
    cp "$root/android-runtime/studio-test-explorer-wire.lxs" test-explorer-wire.lxs
    cp "$root/../../android/app/src/main/assets/docs/editor-test-explorer-native.lxs" test-explorer-policy.lxs
    cp "$root/android-runtime/studio_project_export.lxs" project-export.lxs
    cp "$root/android-runtime/studio_live_source_inputs.lxs" live-source-inputs.lxs
    cp "$root/../../android/app/src/main/assets/docs/standalone-app-plan.lxs" standalone-app-plan.lxs
    cp "$root/android-runtime/studio_project_dependency.lxs" project-dependency.lxs
    cp "$root/../../lib/laxon.lxs" laxon.lxs
    cp "$root/android-runtime/studio-layout-designer.lxs" studio-layout-designer.lxs
    cp "$root/android-runtime/studio-layout-edits.lxs" studio-layout-edits.lxs
    cp "$root/android-runtime/studio-device-actions.lxs" studio-device-actions.lxs
    if (( profile == 3 )); then
        { cat "$root/android-runtime/native_worker_coordinator.lxs"; printf '\n'
          cat "$root/android-runtime/native_worker_transport.lxs"; printf '\n'
          cat "$root/android-runtime/native_worker_result.lxs"; printf '\n'
          cat "$root/android-runtime/studio_wiki_result_transfer.lxs"; printf '\n'
          if [[ $sparse_queue == false ]]; then
              cat "$root/android-runtime/studio_wiki_catalogue_owner.lxs"; printf '\n'
          fi
          cat "$root/android-runtime/native_worker_call.lxs"; printf '\n'
          cat "$root/android-runtime/native_worker_bindings.lxs"; printf '\n'
          cat "$root/android-runtime/native_worker_environment.lxs"; printf '\n'
          cat "$root/android-runtime/native_worker_batch.lxs"; printf '\n'
          cat "$root/android-runtime/native_worker_program.lxs"; printf '\n'
          cat "$root/android-runtime/native_studio_console_owner.lxs"; printf '\n'
          if [[ $stock_project_module_set == true ]]; then
              for unit in native_managed_console_selection native_studio_console_compiled_load; do
                  cat "$root/android-runtime/$unit.lxs"; printf '\n'
              done
          fi
          if [[ $owned_console_assets == true ]]; then
              for unit in studio_console_asset_lease studio_console_owned_assets native_studio_console_asset_owner; do
                  cat "$root/android-runtime/$unit.lxs"; printf '\n'
              done
          fi
          if [[ $owned_services == false ]]; then
              cat "$root/android-runtime/native_timer_event_layout.lxs"; printf '\n'
          fi
          for unit in native_checkpoint_owned native_checkpoint_conditions native_checkpoint_dispatch \
              native_checkpoint_serial_guard native_checkpoint_shared native_checkpoint_worker_receipt \
              native_checkpoint_worker_capture native_checkpoint_worker_prepare native_checkpoint_worker_collect \
              native_checkpoint_worker_dispatch native_checkpoint_parent native_checkpoint_batch \
              native_checkpoint_console; do
              cat "$root/android-runtime/${unit}.lxs"; printf '\n'
          done
          for unit in native_heap_mark native_heap_roots native_heap_temporary_ledger; do
              cat "$root/android-runtime/${unit}.lxs"; printf '\n'
          done
          if [[ $sparse_queue == true ]]; then
              for unit in owner_storage queue_ranges queue_boxes worker_transfer worker_graph live_owner; do
                  cat "$root/android-runtime/studio_sparse_${unit}.lxs"; printf '\n'
              done
              if [[ $sparse_audit != false ]]; then
                  for unit in native_heap_sparse_mark studio_sparse_reachability; do
                      cat "$root/android-runtime/${unit}.lxs"; printf '\n'
                  done
              fi
          else
              cat "$root/android-runtime/studio_sparse_runtime_disabled.lxs"
          fi; } > worker-runtime.lxs
        if [[ $mixed_retention == true ]]; then
            cp "$root/android-runtime/studio_sparse_owner_storage.lxs" mixed-owner-storage.lxs
            cp "$root/android-runtime/studio_sparse_live_owner.lxs" mixed-sparse-env.lxs
            for unit in reservation retained_row cleanup_handoff cleanup_pump cleanup_admission cleanup_pool mixed_retention; do
                cat "$root/android-runtime/native_worker_${unit}.lxs"; printf '
'
            done > mixed-worker-retention.lxs
        fi
        cp "$root/android-runtime/studio_runtime_worker.lxs" studio-runtime-worker.lxs
        if [[ $debug_compile_close_latch == true ]]; then
            cp "$root/android-runtime/studio_debug_compile_close_latch_route.lxs" debug-compile-only-owner-route.lxs
        elif [[ $debug_compile_only == true ]]; then
            cp "$root/android-runtime/studio_debug_compile_only_owner_route.lxs" debug-compile-only-owner-route.lxs
            if [[ $debug_compile_fixture == true ]]; then
                cat "$root/android-runtime/studio_debug_compile_handoff.lxs" \
                    "$root/android-runtime/studio_debug_compile_fixture_route.lxs" > debug-fixture-route.lxs
            fi
        fi
        if [[ $debug_verified_activation == true ]]; then
            cat "$root/android-runtime/studio_debug_proof_coordinator.lxs" \
                "$root/android-runtime/studio_debug_verified_owner_route.lxs" \
                "$root/android-runtime/studio_debug_verified_live.lxs" > debug-verified-route.lxs
        fi
        cp "$root/android-runtime/studio_runtime_worker.lxd" studio-runtime-worker.lxd
        cp "$root/android-runtime/studio_runtime_output.lxs" studio-runtime-output.lxs
        cp "$root/android-runtime/studio_runtime_test.lxs" studio-runtime-test.lxs
        cat "$root/android-runtime/studio_debug_breakpoint_store.lxs"             "$root/android-runtime/studio_runtime_debug.lxs" > studio-runtime-debug.lxs
        cp "$root/../../interpreter/laxis-interpreter.lxs" macro-interpreter.lxs
        cp "$root/phase-expansion.lxs" macro-phase.lxs
        cp "$root/android-runtime/studio_macro_worker.lxd" macro-worker.lxd
        cp "$root/android-runtime/studio_macro_inspect.lxs" macro-inspect.lxs
        cp "$root/android-runtime/studio_boxed_selection_preview.lxs" boxed-selection.lxs
        cp "$root/android-runtime/studio_boxed_selection_catalogue.lxd" boxed-selection.lxd
        for unit in bits lane standalone-reader-backend closed-source-units closed-startup closed-boxed-startup; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done > boxed-selection-backend.lxs
        cp "$managed/arm64-closed-class-module.lxs" boxed-class-module.lxs
        cp "$root/android-runtime/studio_refactor_refresh.lxs" refactor-refresh.lxs
        cp "$root/../../ide/editor-refactor.lxs" refactor-function-reference.lxs
        cp "$root/../../android/app/src/main/assets/docs/editor-refactor-native.lxs" refactor-function-formatter.lxs
        cp "$root/../../ide/editor-refactor-method.lxs" refactor-method-reference.lxs
        cp "$root/../../android/app/src/main/assets/docs/editor-refactor-method-native.lxs" refactor-method-formatter.lxs
        cp "$root/android-runtime/studio_refactor_method_scope.lxs" refactor-method-scope.lxs
        cp "$root/../../ide/editor-refactor-class.lxs" refactor-class-reference.lxs
        cp "$root/../../android/app/src/main/assets/docs/editor-refactor-class-native.lxs" refactor-class-formatter.lxs
        cp "$root/android-runtime/studio_refactor_class_scope.lxs" refactor-class-scope.lxs
        for unit in lease authority wire; do
            cp "$root/android-runtime/studio_refactor_function_$unit.lxs" "refactor-function-$unit.lxs"
        done
        for unit in 'control-syntax-name?' 'control-global-name?' 'checked-fold?' 'closed-builtin?' closed-boxed-startup; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done > refactor-compiler-vocabulary.lxs
        cp "$root/android-runtime/studio_voice_words.lxs" voice-words.lxs
        cp "$root/android-runtime/studio_voice_preview.lxs" voice-preview.lxs
        cp "$root/android-runtime/studio_structure_selection.lxs" structure-selection.lxs
        cp "$root/android-runtime/studio_structure_wrap.lxs" structure-wrap.lxs
        cp "$root/android-runtime/studio_structure_move.lxs" structure-move.lxs
        for unit in facts bindings calls expressions ranges document snapshot route; do
            cp "$root/android-runtime/studio_diagnostic_$unit.lxs" "diagnostic-$unit.lxs"
        done
        cp "$root/android-runtime/studio_active_membership.lxs" active-membership.lxs
        cp "$root/../../android/app/src/main/assets/docs/editor-voice-code-native.lxs" voice-policy.lxs
        cp "$root/../../lib/alien-git.lxs" alien-git.lxs
        cp "$root/../../ide/alien-git-scoped-merge.lxs" alien-git-scoped-merge.lxs
        cp "$root/android-runtime/studio-alien-native.lxs" studio-alien-native.lxs
    fi
fi
if (( profile==2 )); then
    head -c 262145 -- "$entry" > entry.lxs
    (( $(wc -c < entry.lxs) <= 262144 )) || { echo "Studio entry source size limit" >&2; exit 2; }
fi
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
        standalone-reader-backend closed-source-units closed-callbacks closed-startup closed-boxed-startup workspace-seed-producer; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    cat "$managed/arm64-studio-first-stage-emitter.lxs"; printf '\n'
    cat "$managed/arm64-studio-refactor-emitter.lxs"; printf '\n'
    if [[ $move_preview_replay == true ]]; then
        cp "$root/../../ide/editor-refactor-move.lxs" refactor-move-reference.lxs
        cp "$root/android-runtime/studio_refactor_move_scope.lxs" refactor-move-scope.lxs
        cp "$root/android-runtime/studio_refactor_move_wire.lxs" refactor-move-wire.lxs
        printf '%s\n' '(defn launch-move-preview-replay? () true)'
    else
        printf '%s\n' '(defn launch-move-preview-replay? () false)'
    fi
    cat "$managed/arm64-studio-console-transcript-abi.lxs"; printf '\n'
    cat "$root/android-runtime/studio-console-transcript-policy.lxs"; printf '\n'
    # Output ownership is independent of permission to read project assets.
    # Preserve existing asset-only proofs; only normal joint production
    # enables the retained transcript without opting into file capability.
    if [[ $joint_run == true || $assets == true ]]; then
        cp "$root/android-runtime/studio-console-transcript-adapter.lxs" transcript-adapter.lxs
        printf '%s\n' '(defn launch-console-transcript? () true)'
    else
        printf '%s\n' '(defn launch-console-transcript? () false)'
    fi
    cat "$managed/arm64-studio-method-bindings.lxs"; printf '\n'
    cat "$managed/arm64-graph-runtime-emitter.lxs"; printf '\n'
    if [[ $project_compile_only == true || $project_named_native_run == true ]]; then
        cat -- "$managed/arm64-project-compile-only-profile.lxs"; printf '\n'
    fi
    if [[ $project_compile_only == true ]]; then
        printf '%s\n' '(defn launch-project-compile-only? () true)'
    else
        printf '%s\n' '(defn launch-project-compile-only? () false)'
    fi
    if [[ $project_named_native_run == true ]]; then
        printf '%s\n' '(defn launch-project-named-native-run? () true)'
    else
        printf '%s\n' '(defn launch-project-named-native-run? () false)'
    fi
    if [[ $project_linked_build == true ]]; then
        printf '%s\n' '(defn launch-project-linked-build? () true)'
    else
        printf '%s\n' '(defn launch-project-linked-build? () false)'
    fi
    if [[ $stock_project_module_set == true ]]; then
        printf '%s\n' '(defn launch-stock-project-module-set? () true)'
    else
        printf '%s\n' '(defn launch-stock-project-module-set? () false)'
    fi
    if [[ $condition_selected_run == true ]]; then
        cp "$root/integrated/boxed-condition-profile.lxs" condition-profile.lxs
        cp "$root/android-runtime/studio_condition_selected_source.lxs" condition-selected-source.lxs
        printf '%s\n' '(defn launch-condition-selected-run? () true)'
    else
        printf '%s\n' '(defn launch-condition-selected-run? () false)'
    fi
    cat "$root/android-runtime/arm64_real_power_kernel.lxs"; printf '\n'
    cat "$root/android-runtime/arm64_worker_platform.lxs"; printf '\n'
    if (( profile == 3 )); then
        cat -- "$managed/arm64-studio-console-window-emitter.lxs"; printf '\n'
        for unit in native-checkpoint-emitter checkpoint-mark-profile worker-reservation-abi; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/android-runtime/timer_condition_literals.lxs" \
            "$root/android-runtime/checkpoint_condition_literals.lxs"; printf '\n'
    fi
    if [[ $window_preview_owner == true ]]; then
        for unit in layout lifecycle selected ingress-shims; do
            cat -- "$managed/arm64-studio-window-preview-$unit.lxs"; printf '\n'
        done
        printf '%s\n' '(defn launch-window-preview-owner? () true)'
    else
        printf '%s\n' '(defn launch-window-preview-owner? () false)'
    fi
    if [[ $window_console == true ]]; then
        { cat "$root/android-runtime/studio_console_window_bindings.lxs"; printf '\n'
          cat "$root/android-runtime/studio_console_window_fifo.lxs"; printf '\n'
          cat "$root/android-runtime/studio_console_window_buttons.lxs"; printf '\n'
          cat "$root/android-runtime/studio_console_window_input.lxs"; printf '\n'
        } > console-window-bindings.lxs
        { cat "$root/android-runtime/native_console_window_state.lxs"; printf '\n'
          cat "$root/android-runtime/native_console_window_resource.lxs"; printf '\n'
          cat "$root/android-runtime/native_console_window_calls.lxs"; printf '\n'
          cat "$root/android-runtime/native_console_window_poll.lxs"; printf '\n'
          cat "$root/android-runtime/native_console_window_input.lxs"; printf '\n'
          cat "$root/standalone-runtime/mobile-window-dispatch.lxs"; printf '\n'
        } > console-window-worker.lxs
        printf '%s\n' '(defn launch-window-console? () true)'
    else
        printf '%s\n' '(defn launch-window-console? () false)'
    fi
    if [[ $debug_compile_fixture == true ]]; then
        printf '%s\n' '(defn launch-debug-compile-fixture? () true)'
    else
        printf '%s\n' '(defn launch-debug-compile-fixture? () false)'
    fi
    if [[ $debug_verified_activation == true ]]; then
        cat -- "$managed/arm64-debug-compile-boxed-bridge-emitter.lxs"; printf '\n'
        printf '%s\n' '(defn launch-debug-verified-activation? () true)'
    else
        printf '%s\n' '(defn launch-debug-verified-activation? () false)'
    fi
    if [[ $debug_compile_only == true ]]; then
        cat -- "$managed/arm64-debug-compile-boxed-bridge-emitter.lxs"; printf '
'
        printf '%s
' '(defn launch-debug-compile-only? () true)'
    else
        printf '%s
' '(defn launch-debug-compile-only? () false)'
    fi
    if [[ $debug_compile_close_latch == true ]]; then
        cat -- "$managed/arm64-debug-compile-boxed-close-latch-emitter.lxs"; printf '\n'
        printf '%s\n' '(defn launch-debug-compile-close-latch? () true)'
    else
        printf '%s\n' '(defn launch-debug-compile-close-latch? () false)'
    fi
    if [[ $owned_console_assets == true ]]; then
        cat -- "$root/android-runtime/arm64_studio_owned_console_assets.lxs"; printf '\n'
        printf '%s\n' '(defn launch-owned-console-assets? () true)'
    else
        printf '%s\n' '(defn launch-owned-console-assets? () false)'
    fi
    if [[ $mixed_retention == true ]]; then
        cat -- "$managed/arm64-worker-cleanup-pump-abi.lxs" \
            "$root/studio_mixed_worker_retention_emitter.lxs"
        printf '%s\n' '(defn launch-mixed-worker-forms (stock) (studio-mixed-worker-forms stock))'
        printf '%s\n' '(defn launch-mixed-worker-imports () (studio-mixed-worker-imports))'
        printf '%s\n' '(defn launch-mixed-worker-platform () (text+ (arm64-worker-cleanup-phase-abi) (arm64-worker-cleanup-pump-abi) (studio-mixed-worker-private-assembly)))'
    else
        printf '%s\n' '(defn launch-mixed-worker-forms (stock) stock)'
        printf '%s\n' '(defn launch-mixed-worker-imports () nil)'
        printf '%s\n' '(defn launch-mixed-worker-platform () "")'
    fi
    if [[ $owned_services == true ]]; then
        printf '%s\n' '(defn launch-owned-service-bindings () (quote (("%studio-live-owned-services-capability" 12))))'
    else
        printf '%s\n' '(defn launch-owned-service-bindings () nil)'
    fi
    if [[ $native_random == true ]]; then
        printf '%s\n' '(defn launch-native-random? () true)'
    else
        printf '%s\n' '(defn launch-native-random? () false)'
    fi
    printf '(defn launch-retained-console-roots? () %s)\n' "$retained_console_roots"
    printf '(defn launch-retained-console-collect? () %s)\n' "$retained_console_collect"
    if [[ $retained_console_collect == true ]]; then
        cp -- "$root/android-runtime/studio_retained_heap_input.lxs" retained-heap-input.lxs
    fi
    if [[ $joint_run == true ]]; then
        printf '%s\n' '(defn launch-joint-run-bindings () (quote (("%studio-joint-run-owner-capability" 12))))'
    else
        printf '%s\n' '(defn launch-joint-run-bindings () nil)'
    fi
    if [[ $joint_call_task == true ]]; then
        printf '%s\n' '(defn launch-joint-call-task? () true)'
    else
        printf '%s\n' '(defn launch-joint-call-task? () false)'
    fi
    cat <<'LXS'
(defn launch-grapheme-range-table (key rows)
    (let ((entry (text+ "laxis_text_" key "_address"))
          (table (text+ ".Ltext_" key "_ranges")))
        (text+ ".text\n.p2align 2\n.hidden " entry "\n" entry ":\n"
            "    adrp x0, " table "\n    add x0, x0, :lo12:" table "\n    ret\n"
            ".pushsection .rodata,\"a\",%progbits\n.p2align 3\n" table ":\n    .quad " (length rows) "\n"
            (apply text+ (map (fn (row) (text+ "    .quad " (car row) ", " (at row 1) ", " (at row 2) "\n")) rows))
            ".popsection\n")))

(defn launch-grapheme-ranges ()
    (let ((data (read (read-text-file "grapheme-ranges.lxd"))))
        (text+ (launch-grapheme-range-table "gcb" (cdr (car data)))
               (launch-grapheme-range-table "incb" (cdr (at data 1)))
               (launch-grapheme-range-table "ep" (cdr (at data 2))))))

(defn launch-circular-descriptor (spec)
    (let ((name (car spec)) (arity (at spec 1)))
        (let ((descriptor (text+ "laxis_circular_descriptor_" name)))
            (text+ ".pushsection .data.rel.ro.local,\"aw\",%progbits\n.p2align 3\n"
                ".global " descriptor "\n.hidden " descriptor "\n" descriptor ":\n"
                "    .quad " arity ", 0, "
                (if (= (length spec) 3) (at spec 2) (text+ "laxis_reader_circular_session_" name))
                "\n.popsection\n"))))

(defn launch-trace-label (label data)
    (let ((entry (text+ "laxis_stack_trace_" label "_address"))
          (bytes (text+ ".Lstack_trace_" label)))
        (text+ ".text\n.p2align 2\n.hidden " entry "\n" entry ":\n"
            "    adrp x0, " bytes "\n    add x0, x0, :lo12:" bytes "\n    ret\n"
            ".pushsection .rodata,\"a\",%progbits\n" bytes ":\n"
            (arm64-reader-lexeme-bytes (text->codepoints data)) ".popsection\n")))

(defn launch-type-name-entry (names index)
    (if (null? names) ""
        (let ((name (car names)) (label (text+ ".Lnative_type_" index)))
            (text+ (if (= (text-length name) 0) "    .quad 0, 0\n"
                        (text+ "    .quad " (text-length name) ", " label "\n"
                            ".pushsection .rodata,\"a\",%progbits\n" label ":\n"
                            (arm64-reader-lexeme-bytes (text->codepoints name)) ".popsection\n"))
                (launch-type-name-entry (cdr names) (+ index 1))))))

(defn launch-trie-literal (label text entry)
    (let ((data (text+ label "_bytes")))
        (text+ label ":\n    adrp x1, " data "\n    add x1, x1, :lo12:" data
               "\n    mov x2, #" (text-length text) "\n    b " entry "\n"
               ".pushsection .rodata\n" data ":\n"
               (arm64-reader-lexeme-bytes (text->codepoints text)) ".popsection\n")))

(defn launch-trie-conditions ()
    (text+ ".text\n.p2align 2\n.hidden laxis_trie_error_type\n"
        (launch-trie-literal "laxis_trie_error_type" "error" "laxis_native_intern_build_symbol")
        ".p2align 2\n.hidden laxis_trie_error_text\nlaxis_trie_error_text:\n"
        "    cmp x1, #0\n    b.eq .Ltrie_type\n    cmp x1, #1\n    b.eq .Ltrie_key\n    mov x0, #-52\n    ret\n"
        (launch-trie-literal ".Ltrie_type" "expected trie" "laxis_native_startup_literal_text")
        (launch-trie-literal ".Ltrie_key" "trie key must be text" "laxis_native_startup_literal_text")))

(defn launch-graph-vertex-unit (forms)
    (text+ (launch-graph-vertex-conditions)
        (arm64-standalone-reader-unit forms
            '((native_buffer_capability 0 "")
              (cc_field 4 "laxis_reader_cc_field") (cc_cons 4 "laxis_reader_cc_cons")
              (cc_kind 3 "laxis_reader_cc_kind") (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (pairs_key_hash 3 "laxis_reader_pairs_key_hash") (pairs_key_equal 4 "laxis_reader_pairs_key_equal")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              (graph_error_type 1 "laxis_graph_error_type")
              (graph_vertex_error_text 2 "laxis_graph_vertex_error_text")
              (graph_raise 3 "laxis_reader_native_raise_error_value")))))

(defn launch-canvas-conditions ()
    (text+ ".text\n.p2align 2\n.hidden laxis_canvas_error_type\n"
        (launch-trie-literal "laxis_canvas_error_type" "error"
            "laxis_native_intern_build_symbol")
        ".p2align 2\n.hidden laxis_canvas_error_text\n"
        (launch-trie-literal "laxis_canvas_error_text"
            "canvas dimensions must be 1..4096" "laxis_native_startup_literal_text")
        ".p2align 2\n.hidden laxis_canvas_pixel_outside_text\n"
        (launch-trie-literal "laxis_canvas_pixel_outside_text"
            "pixel outside canvas" "laxis_native_startup_literal_text")))

(defn launch-type-names ()
    (let ((names '(":nil" ":string" ":cons" ":i64" ":bool" ":function" ":function" ":symbol"
                   ":function" ":f64" ":bigint" ":function" "" ":cons" ":unit" ":text-line-index"
                   ":class" ":object" "" ":dictionary" "" "" ":vector" ":array" ":array-list" ":bounded-queue"
                   ":circular-list" "" ":deque" ":doubly-linked-list" "" ":graph" ":queue" ":stack" ":tuple"
                   ":set" ":sorted-set" ":sorted-dictionary" "" "" ":priority-queue" "" "" ":trie" "" "" ":socket" ":window" ":shared-lazy-array" ":semaphore" "" "" ":canvas")))
        (text+ ".text\n.p2align 2\n.hidden laxis_introspect_name_record\nlaxis_introspect_name_record:\n"
            "    cmp x0, #" (length names) "\n    b.hs 1f\n"
            "    adrp x9, .Lintrospect_type_names\n    add x9, x9, :lo12:.Lintrospect_type_names\n"
            "    add x0, x9, x0, lsl #4\n    ret\n1:\n    mov x0, #0\n    ret\n"
            ".pushsection .data.rel.ro.local,\"aw\",%progbits\n.p2align 3\n.Lintrospect_type_names:\n"
            (launch-type-name-entry names 0) ".popsection\n")))

(defn launch-semaphore-kernel ()
    ; Linux arm64: CLOCK_MONOTONIC, private futex WAIT_BITSET and WAKE.
    ; The first attempt is atomic and never parks for a zero timeout.
    (text+
        ".text\n.p2align 2\n.hidden laxis_semaphore_wait_word\nlaxis_semaphore_wait_word:\n"
        "    stp x19, x20, [sp, #-32]!\n    mov x19, x0\n    mov x20, x1\n"
        ".Lsem_try:\n    ldaxr w9, [x19]\n    cbz w9, .Lsem_empty\n"
        "    sub w9, w9, #1\n    stlxr w10, w9, [x19]\n    cbnz w10, .Lsem_try\n"
        "    mov x0, #1\n    b .Lsem_done\n"
        ".Lsem_empty:\n    clrex\n    cbz x20, .Lsem_timeout\n"
        "    tbnz x20, #63, .Lsem_wait\n    mov x0, #1\n    add x1, sp, #16\n    mov x8, #113\n    svc #0\n"
        "    cbnz x0, .Lsem_error\n    ldp x9, x10, [sp, #16]\n    mov x11, #1000\n"
        "    udiv x12, x20, x11\n    msub x20, x12, x11, x20\n    add x9, x9, x12\n"
        "    mov x11, #0x4240\n    movk x11, #0xf, lsl #16\n    madd x10, x20, x11, x10\n"
        "    mov x11, #0xca00\n    movk x11, #0x3b9a, lsl #16\n"
        "    cmp x10, x11\n    b.lo .Lsem_store_deadline\n    sub x10, x10, x11\n    add x9, x9, #1\n"
        ".Lsem_store_deadline:\n    stp x9, x10, [sp, #16]\n    mov x20, #-1\n"
        ".Lsem_wait:\n    mov x0, x19\n    mov x1, #137\n    mov x2, #0\n"
        "    add x3, sp, #16\n    mov x4, #0\n    mov w5, #-1\n    mov x8, #98\n    svc #0\n"
        "    cbz x0, .Lsem_try\n    cmn x0, #11\n    b.eq .Lsem_try\n    cmn x0, #4\n    b.eq .Lsem_try\n"
        "    cmn x0, #110\n    b.eq .Lsem_timeout\n"
        ".Lsem_error:\n    mov x0, #-50\n    b .Lsem_done\n"
        ".Lsem_timeout:\n    mov x0, #0\n"
        ".Lsem_done:\n    ldp x19, x20, [sp], #32\n    ret\n"
        ".p2align 2\n.hidden laxis_semaphore_wake_word\nlaxis_semaphore_wake_word:\n"
        ".Lsem_release:\n    ldaxr w9, [x0]\n    cmp w9, w1\n    b.hs .Lsem_full\n"
        "    add w9, w9, #1\n    stlxr w10, w9, [x0]\n    cbnz w10, .Lsem_release\n"
        "    mov x1, #129\n    mov x2, #1\n    mov x8, #98\n    svc #0\n    mov x0, #0\n    ret\n"
        ".Lsem_full:\n    clrex\n    mov x0, #-52\n    ret\n"))

(defn launch-shared-lazy-random-imports ()
    (if (launch-native-random?)
        '((shared_random_real_bound 1 "laxis_native_studio_random_real_bound")
          (shared_random_positive_size 2 "laxis_reader_big_random_positive_size")
          (shared_random_stage_memo 4 "laxis_reader_big_random_stage_memo")
          (shared_random_scalar 3 "laxis_native_random_scalar"))
        '((shared_mask_byte 3 "laxis_shared_mask_byte")
          (shared_fill_random 2 "laxis_shared_fill_random")
          (shared_draw_word 3 "laxis_shared_draw_word"))))

(defn launch-shared-lazy-forms ()
    (let ((stock (read (text+ "(" (read-text-file "shared-lazy-array.lxs") "\n)"))))
        (if (launch-native-random?)
            (append (filter (fn (form) (not (arm64-control-name-member? (at form 1)
                        '(shared_big_top shared_random_bound shared_big_mask shared_big_less
                          shared_draw_big shared_big_result shared_random_result)))) stock)
                (read (text+ "(" (read-text-file "native-studio-random-lazy.lxs") "\n)")))
            stock)))

(defn launch-shared-lazy-kernel ()
    (text+
        (launch-trace-label "literal" "literal")
        (launch-trace-label "random" "random")
        (if (launch-native-random?) "" (text+
        ".text\n.p2align 2\n.hidden laxis_shared_fill_random\nlaxis_shared_fill_random:\n"
        "    mov x3, x0\n    mov x4, x1\n.Lshared_random_fill:\n    cbz x4, .Lshared_fill_ok\n"
        "    mov x0, x3\n    mov x1, x4\n    mov x2, #0\n    mov x8, #278\n    svc #0\n"
        "    cmn x0, #4\n    b.eq .Lshared_random_fill\n    cmp x0, #0\n    b.le .Lshared_random_fail\n"
        "    add x3, x3, x0\n    sub x4, x4, x0\n    b .Lshared_random_fill\n"
        ".Lshared_fill_ok:\n    mov x0, #0\n    ret\n.Lshared_random_fail:\n    mov x0, #-50\n    ret\n"
        ".p2align 2\n.hidden laxis_shared_mask_byte\nlaxis_shared_mask_byte:\n"
        "    ldrb w9, [x0, x1]\n    and w9, w9, w2\n    strb w9, [x0, x1]\n    mov x0, #0\n    ret\n"
        ".p2align 2\n.hidden laxis_shared_draw_word\nlaxis_shared_draw_word:\n"
        "    stp x19, x20, [sp, #-48]!\n    stp x21, x30, [sp, #16]\n"
        "    mov x19, x0\n    mov x20, x1\n    mov x21, x2\n"
        ".Lshared_word_draw:\n    add x0, sp, #32\n    mov x1, #8\n    bl laxis_shared_fill_random\n"
        "    tbnz x0, #63, .Lshared_word_end\n    ldr x9, [sp, #32]\n    cmp x21, #9\n    b.eq .Lshared_real\n"
        "    neg x10, x20\n    udiv x11, x10, x20\n    msub x10, x11, x20, x10\n"
        "    cmp x9, x10\n    b.lo .Lshared_word_draw\n"
        "    udiv x11, x9, x20\n    msub x9, x11, x20, x9\n    b .Lshared_word_store\n"
        ".Lshared_real:\n    lsr x9, x9, #11\n    ucvtf d0, x9\n"
        "    movz x10, #0x3ca0, lsl #48\n    fmov d1, x10\n    fmov d2, x20\n"
        "    fmul d0, d0, d1\n    fmul d0, d0, d2\n    fcmp d0, d2\n"
        "    fmov x9, d0\n    b.lt .Lshared_word_store\n    sub x9, x20, #1\n"
        ".Lshared_word_store:\n    str x9, [x19]\n    mov x0, #0\n"
        ".Lshared_word_end:\n    ldp x21, x30, [sp, #16]\n    ldp x19, x20, [sp], #48\n    ret\n"))
        ".p2align 2\n.hidden laxis_shared_claim_state\nlaxis_shared_claim_state:\n"
        "    mov x3, x0\n.Lshared_claim_retry:\n    ldaxr w9, [x3]\n    cbnz w9, .Lshared_claim_busy\n"
        "    mov w9, #1\n    stlxr w10, w9, [x3]\n    cbnz w10, .Lshared_claim_retry\n"
        "    mov x0, #1\n    ret\n.Lshared_claim_busy:\n    clrex\n    cmp w9, #2\n    b.eq .Lshared_claim_cached\n"
        "    cmp w9, #1\n    b.ne .Lshared_claim_bad\n"
        "    stp x3, xzr, [sp, #-16]!\n    mov x0, x3\n    mov x1, #128\n    mov x2, #1\n"
        "    mov x3, #0\n    mov x4, #0\n    mov x5, #0\n    mov x8, #98\n    svc #0\n"
        "    ldp x3, xzr, [sp], #16\n    cbz x0, .Lshared_claim_retry\n"
        "    cmn x0, #11\n    b.eq .Lshared_claim_retry\n    cmn x0, #4\n    b.eq .Lshared_claim_retry\n"
        ".Lshared_claim_bad:\n    mov x0, #-50\n    ret\n.Lshared_claim_cached:\n    mov x0, #0\n    ret\n"
        ".p2align 2\n.hidden laxis_shared_publish_state\nlaxis_shared_publish_state:\n"
        "    stlr w1, [x0]\n    mov x1, #129\n    mov w2, #0x7fffffff\n    mov x8, #98\n    svc #0\n"
        "    mov x0, #0\n    ret\n"))

(defn launch-scalar-math-kernel ()
    (text+
        ".text\n.p2align 2\n.hidden laxis_math_pow_bits\nlaxis_math_pow_bits:\n"
        "    cmp x1, #9\n    b.ne 1f\n    fmov d0, x0\n    b 2f\n1:\n    scvtf d0, x0\n"
        "2:\n    cmp x3, #9\n    b.ne 3f\n    fmov d1, x2\n    b 4f\n3:\n    scvtf d1, x2\n"
        "4:\n    str x30, [sp, #-16]!\n    bl laxis_pow_scalar\n    ldr x30, [sp], #16\n    fmov x0, d0\n    ret\n"
        ".text\n.p2align 2\n.hidden laxis_math_word_sqrt\nlaxis_math_word_sqrt:\n"
        "    scvtf d0, x0\n    fsqrt d0, d0\n    fmov x0, d0\n    ret\n"
        ".p2align 2\n.hidden laxis_math_real_sqrt\nlaxis_math_real_sqrt:\n"
        "    fmov d0, x0\n    fsqrt d0, d0\n    fmov x0, d0\n    ret\n"))

(defn launch-circular-cons (assets?)
    (text+
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "circular-cons.lxs") "\n)"))
            '((native_buffer_capability 0 "") (native_sparse_queue_observe 2 "laxis_native_sparse_queue_observe")))
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "dictionary-pairs.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (cc_field 4 "laxis_reader_cc_field") (cc_cons 4 "laxis_reader_cc_cons") (cc_box_scalar 4 "laxis_reader_cc_box_scalar") (cc_kind 3 "laxis_reader_cc_kind")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok") (cc_count_list 4 "laxis_reader_cc_count_list")
              (cc_immutable 5 "laxis_reader_cc_immutable")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")))
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "doubly-linked.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (cc_field 4 "laxis_reader_cc_field") (cc_cons 4 "laxis_reader_cc_cons")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar") (cc_kind 3 "laxis_reader_cc_kind")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok") (cc_count_list 4 "laxis_reader_cc_count_list")
              (cc_validate_items 4 "laxis_reader_cc_validate_items") (cc_immutable 5 "laxis_reader_cc_immutable")
              (circular_check_arguments 6 "laxis_reader_circular_check_arguments")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")))
        (launch-graph-vertex-unit (read (text+ "(" (read-text-file "graph.lxs") "\n)")))
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "linear-sequences.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (cc_field 4 "laxis_reader_cc_field") (cc_cons 4 "laxis_reader_cc_cons")
              (cc_kind 3 "laxis_reader_cc_kind") (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar") (cc_count_list 4 "laxis_reader_cc_count_list")
              (cc_validate_items 4 "laxis_reader_cc_validate_items") (cc_immutable 5 "laxis_reader_cc_immutable")
              (deque_room 3 "laxis_reader_deque_room") (deque_cons_arguments 5 "laxis_reader_deque_cons_arguments")
              (deque_drop 4 "laxis_reader_deque_drop") (deque_copy_prefix 5 "laxis_reader_deque_copy_prefix")
              (deque_get_valid_index 4 "laxis_reader_deque_get_valid_index")
              (circular_check_arguments 6 "laxis_reader_circular_check_arguments")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")))
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "set.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (cc_count_list 4 "laxis_reader_cc_count_list")
              (pairs_row_word 3 "laxis_reader_pairs_row_word")
              (pairs_key_hash 3 "laxis_reader_pairs_key_hash")
              (pairs_key_equal 4 "laxis_reader_pairs_key_equal")
              (pairs_table_capacity 2 "laxis_reader_pairs_table_capacity")
              (pairs_text_base 2 "laxis_reader_pairs_text_base")
              (pairs_table_clear 3 "laxis_reader_pairs_table_clear")
              (pairs_publish_tag 5 "laxis_reader_pairs_publish_tag")
              (pairs_width_tag 4 "laxis_reader_pairs_width_tag")
              (pairs_count_rows 4 "laxis_reader_pairs_count_rows")
              (pairs_address 3 "laxis_reader_pairs_address")
              (pairs_collect_rows 8 "laxis_reader_pairs_collect_rows")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              ))
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "ordered-tree.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_kind 3 "laxis_reader_cc_kind")
              (pairs_text_base 2 "laxis_reader_pairs_text_base")
              (pairs_text_valid 3 "laxis_reader_pairs_text_valid")
              (cc_count_list 4 "laxis_reader_cc_count_list")
              (cc_immutable 5 "laxis_reader_cc_immutable")
              (cc_cons 4 "laxis_reader_cc_cons")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              ))
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "priority-queue.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (cc_immutable 5 "laxis_reader_cc_immutable")
              (cc_cons 4 "laxis_reader_cc_cons")
              (ordered_store_slot 7 "laxis_reader_ordered_store_slot")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              ))
        (launch-trace-label "omission" "older frames omitted")
        (launch-trace-label "truncated" "truncated")
        (launch-trace-label "unknown" "<unknown>")
        (launch-trace-label "function" "function")
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "stack-trace.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (cc_cons 4 "laxis_reader_cc_cons")
              (pairs_text_base 2 "laxis_reader_pairs_text_base")
              (ordered_store_slot 7 "laxis_reader_ordered_store_slot")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              (trace_omission_address 0 "laxis_stack_trace_omission_address")
              (trace_truncated_address 0 "laxis_stack_trace_truncated_address")
              (trace_unknown_address 0 "laxis_stack_trace_unknown_address")
              (trace_function_address 0 "laxis_stack_trace_function_address")
              (native_signal_expected_condition 1 "laxis_reader_native_signal_expected_condition")
              ))
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "text-lines.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (pairs_text_base 2 "laxis_reader_pairs_text_base")
              (pairs_text_valid 3 "laxis_reader_pairs_text_valid")
              (ordered_store_slot 7 "laxis_reader_ordered_store_slot")
              (stack_trace_box_text 4 "laxis_reader_stack_trace_box_text")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              ))
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "trie.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (trie_error_type 1 "laxis_trie_error_type")
              (trie_error_text 2 "laxis_trie_error_text")
              (trie_raise 3 "laxis_reader_native_raise_error_value")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_immutable 5 "laxis_reader_cc_immutable")
              (cc_cons 4 "laxis_reader_cc_cons")
              (pairs_text_base 2 "laxis_reader_pairs_text_base")
              (pairs_text_valid 3 "laxis_reader_pairs_text_valid")
              (ordered_store_slot 7 "laxis_reader_ordered_store_slot")
              (priority_rollback 4 "laxis_reader_priority_rollback")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              ))
        (launch-trie-conditions)
        (launch-canvas-conditions)
        (launch-type-names)
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "value-introspection.lxs") "\n)"))
            '((native_buffer_capability 0 "") (native_sparse_queue_observe 2 "laxis_native_sparse_queue_observe") (introspect_name_record 1 "laxis_introspect_name_record")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (pairs_equal_bytes 4 "laxis_reader_pairs_equal_bytes")
              (pairs_text_base 2 "laxis_reader_pairs_text_base")
              (stack_trace_box_text 4 "laxis_reader_stack_trace_box_text")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              ))
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "resource-types.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (cc_cons 4 "laxis_reader_cc_cons")
              (cc_count_list 4 "laxis_reader_cc_count_list")
              (ordered_store_slot 7 "laxis_reader_ordered_store_slot")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              (pairs_text_valid 3 "laxis_reader_pairs_text_valid") (pairs_address 3 "laxis_reader_pairs_address")
              (pairs_row_word 3 "laxis_reader_pairs_row_word") (linear_tuple_ref 4 "laxis_reader_linear_tuple_ref")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_immutable 5 "laxis_reader_cc_immutable")
              ))
        (launch-semaphore-kernel)
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "semaphore.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (semaphore_wait_word 2 "laxis_semaphore_wait_word") (semaphore_wake_word 2 "laxis_semaphore_wake_word")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (ordered_store_slot 7 "laxis_reader_ordered_store_slot")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              ))
        (launch-shared-lazy-kernel)
        (arm64-standalone-reader-unit
            (launch-shared-lazy-forms)
            (append '((native_buffer_capability 0 "")
              (shared_literal_address 0 "laxis_stack_trace_literal_address")
              (shared_random_address 0 "laxis_stack_trace_random_address")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (cc_count_list 4 "laxis_reader_cc_count_list")
              (ordered_store_slot 7 "laxis_reader_ordered_store_slot")
              (pairs_text_base 2 "laxis_reader_pairs_text_base")
              (pairs_text_valid 3 "laxis_reader_pairs_text_valid")
              (pairs_equal_bytes 4 "laxis_reader_pairs_equal_bytes")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              (shared_claim_state 1 "laxis_shared_claim_state")
              (shared_publish_state 2 "laxis_shared_publish_state"))
                (launch-shared-lazy-random-imports)))
        (launch-trace-label "software" "software")
        (arm64-standalone-reader-unit
            (append
             (filter (fn (form) (if (arm64-source-head? form 'defn)
                 (eq? (at form 1) 'ppm_encode_rgb) false))
                 (read (text+ "(" (read-text-file "ppm-codec.lxs") "\n)")))
             (filter (fn (form)
                         (if assets? true
                             (not (arm64-control-name-member? (at form 1) '(canvas_ppm_digit_count canvas_ppm_put
                               canvas_ppm_decimal canvas_ppm_header canvas_release_result
                               canvas_encode_and_write canvas_save_ppm_asset)))))
                (read (text+ "(" (read-text-file "canvas.lxs") "\n"
                         (read-text-file "canvas-conditions.lxs") "\n)"))))
            '((native_buffer_capability 0 "")
              (canvas_allocate 1 "malloc")
              (canvas_release 1 "free")
              (canvas_asset_path_ok 3 "laxis_reader_canvas_asset_path_ok")
              (canvas_workspace_write_bytes 4 "laxis_native_studio_workspace_write_asset_bytes")
              (native_text_size 2 "laxis_native_text_size")
              (native_text_byte 3 "laxis_native_text_byte")
              (ppm_byte 2 "laxis_canvas_raw_byte")
              (ppm_store_byte 3 "laxis_canvas_store_byte")
              (canvas_error_type 1 "laxis_canvas_error_type")
              (canvas_error_text 1 "laxis_canvas_error_text")
              (canvas_pixel_outside_text 1 "laxis_canvas_pixel_outside_text")
              (canvas_raise 3 "laxis_reader_native_raise_error_value")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (cc_cons 4 "laxis_reader_cc_cons")
              (pairs_text_base 2 "laxis_reader_pairs_text_base")
              (ordered_store_slot 7 "laxis_reader_ordered_store_slot")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")

              (introspect_intern 4 "laxis_reader_introspect_intern")
              (canvas_software_address 0 "laxis_stack_trace_software_address")
              ))
        (text+ ".text\n.p2align 2\n.hidden laxis_canvas_raw_byte\nlaxis_canvas_raw_byte:\n"
               "    ldrb w0,[x0,x1]\n    ret\n"
               ".p2align 2\n.hidden laxis_canvas_store_byte\nlaxis_canvas_store_byte:\n"
               "    strb w2,[x0,x1]\n    mov x0,#0\n    ret\n")
        (launch-real-power-kernel)
        (launch-scalar-math-kernel)
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "scalar-math.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (math_pow_bits 4 "laxis_math_pow_bits")
              (math_word_sqrt 1 "laxis_math_word_sqrt") (math_real_sqrt 1 "laxis_math_real_sqrt")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              ))
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "sequence-primitives.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (cc_cons 4 "laxis_reader_cc_cons")
              (cc_count_list 4 "laxis_reader_cc_count_list")
              (deque_room 3 "laxis_reader_deque_room")
              (deque_drop 4 "laxis_reader_deque_drop")
              (deque_get_valid_index 4 "laxis_reader_deque_get_valid_index")
              (deque_copy_prefix 5 "laxis_reader_deque_copy_prefix")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              ))
        (launch-trace-label "native_fn_kind" "native")
        ".text\n.p2align 2\n.hidden laxis_function_meta_materialize\nlaxis_function_meta_materialize:\n    br x1\n"
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "function-metadata.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (introspect_intern 4 "laxis_reader_introspect_intern")
              (stack_trace_box_text 4 "laxis_reader_stack_trace_box_text")
              (function_meta_native_label 0 "laxis_stack_trace_native_fn_kind_address")
              (function_meta_materialize 2 "laxis_function_meta_materialize")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_cons 4 "laxis_reader_cc_cons")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")))
        (arm64-standalone-reader-unit-with-labels
            (read (text+ "(" (read-text-file "debug-source-fingerprint.lxs") "\n)"))
            '((native_buffer_capability 0 "") (debug_fingerprint_copy 3 "memcpy"))
            "laxis_debug_reader_")
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "debug-source-fingerprint-owner.lxs") "\n)"))
            '((debug_fingerprint_bytes 4 "laxis_debug_reader_debug_fingerprint_bytes")
              (debug_fingerprint_alloc 1 "malloc") (debug_fingerprint_release 1 "free")
              (debug_fingerprint_arena 1 "laxis_reader_circular_session_arena")
              (debug_fingerprint_arena_words 1 "laxis_reader_circular_session_words")
              (debug_fingerprint_text_valid 3 "laxis_reader_text_value_ok")
              (debug_fingerprint_text_base 3 "laxis_reader_text_value_base")
              (debug_fingerprint_text_size 3 "laxis_reader_text_value_size")
              (debug_fingerprint_text_box 4 "laxis_reader_stack_trace_box_text")
              (debug_fingerprint_bool 2 "laxis_native_startup_bool")))
        (launch-grapheme-ranges)
        ".text\n.p2align 2\n.hidden laxis_text_put_byte\nlaxis_text_put_byte:\n    strb w2, [x0, x1]\n    mov x0, #0\n    ret\n"
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "text-values.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (text_put_byte 3 "laxis_text_put_byte")
              (text_gcb_address 0 "laxis_text_gcb_address")
              (text_incb_address 0 "laxis_text_incb_address")
              (text_ep_address 0 "laxis_text_ep_address")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (cc_cons 4 "laxis_reader_cc_cons")
              (cc_count_list 4 "laxis_reader_cc_count_list")
              (pairs_text_base 2 "laxis_reader_pairs_text_base")
              (pairs_text_valid 3 "laxis_reader_pairs_text_valid")
              (pairs_equal_bytes 4 "laxis_reader_pairs_equal_bytes")
              (ordered_store_slot 7 "laxis_reader_ordered_store_slot")
              (stack_trace_box_text 4 "laxis_reader_stack_trace_box_text")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              ))
        (apply text+
            (map (fn (name) (launch-circular-descriptor (arm64-boxed-circular-primitive name)))
                '(circular-list list->circular-list circular-list->list circular-list-ref circular-list-append circular-list-insert
                  circular-list-front circular-list-back circular-list-size circular-list-empty? circular-list?
                  circular-list-pop-back circular-list-pop-front circular-list-prepend circular-list-remove
                  circular-list-reverse circular-list-rotate circular-list-set collection?
                  deque list->deque deque->list deque? deque-size deque-empty? deque-front deque-back
                  deque-ref deque-append deque-appendleft deque-pop deque-popleft deque-set deque-rotate
                  dictionary-from-pairs dictionary-items dictionary-keys dictionary-values
                  dictionary-size dictionary? dictionary-remove
                  doubly-linked-list list->doubly-linked-list doubly-linked-list->list doubly-linked-list? doubly-linked-list-size
                  doubly-linked-list-empty? doubly-linked-list-front doubly-linked-list-back doubly-linked-list-ref doubly-linked-list-set
                  doubly-linked-list-append doubly-linked-list-prepend doubly-linked-list-pop-back doubly-linked-list-pop-front doubly-linked-list-insert doubly-linked-list-remove doubly-linked-list-reverse
                  graph graph-add-vertex graph-add-edge graph-neighbors
                  queue list->queue queue->list queue? queue-size queue-empty? queue-peek
                  queue-enqueue queue-dequeue stack list->stack stack->list stack? stack-size
                  stack-empty? stack-peek stack-push stack-pop tuple list->tuple tuple->list
                  tuple? tuple-size tuple-empty? tuple-ref
                  make-set list->set set->list set? set-size set-empty? set-contains?
                  set-add set-remove set-subset? set-subset-step? set-union set-intersection set-difference
                  set-symmetric-difference
                  sorted-set list->sorted-set sorted-set? sorted-set-size sorted-set-empty? sorted-set-valid? sorted-set-min
                  sorted-set-max sorted-set-contains? sorted-set-remove sorted-set->list sorted-set-add sorted-dictionary sorted-dictionary-from-pairs
                  sorted-dictionary? sorted-dictionary-size sorted-dictionary-empty? sorted-dictionary-valid? sorted-dictionary-min sorted-dictionary-max sorted-dictionary-contains?
                  sorted-dictionary-remove sorted-dictionary-get sorted-dictionary-set sorted-dictionary-items sorted-dictionary-keys sorted-dictionary-values
                  priority-queue priority-queue-push priority-queue-peek priority-queue-pop priority-queue->list priority-queue? priority-queue-size
                  priority-queue-empty? stack-trace
                  text-line-index text-line-index? text-line-count text-line-at
                  trie trie-insert trie-lookup trie-prefix type-of value-size class-info function-info socket? window? %shared-lazy-array? semaphore semaphore-acquire! semaphore-release! shared-lazy-array
                  canvas canvas? canvas-size rgb pixel clear draw-pixel draw-rect draw-line draw-circle draw-image anchor center graphics-capabilities sqrt bit-not bit-and bit-or bit-xor real-pow range with-at
                  text-length text-prefix? text-contains? text-find text-slice text-utf8-slice text-valid-utf8? text-codepoint-length text-codepoint-ref text-codepoint-slice text->codepoints codepoints->text
                  text-grapheme-length text-grapheme-slice)))))

(defn launch-bindings (defs)
    (map (fn (definition) (list (text+ (at definition 1)) 11)) defs))
(defn launch-defaults-match? (forms expected)
    (if (null? forms) false
        (let ((form (car forms)))
            (if (if (arm64-phase-form? form 'def 3)
                    (eq? (at form 1) (at expected 1)) false)
                (eq? (text+ (at form 2)) (text+ (at expected 2)))
                (launch-defaults-match? (cdr forms) expected)))))
(defn launch-has-dispatch? (definitions)
    (if (null? definitions) false
        (if (if (arm64-source-head? (car definitions) 'defn)
                (eq? (at (car definitions) 1) 'studio-dispatch) false) true
            (launch-has-dispatch? (cdr definitions)))))
; Only the launcher may select a closed group from the deployed source.
; Ordinary overlay helpers still see earlier definitions only.
(defn launch-native-assertion ()
    ; Use the existing LAXIS implementation so a first-class reference reports
    ; the same typed condition and original operands as the native Test runner.
    (launch-renderer-declarations
        (read (text+ "(" (read-text-file "native-test.lxs") "\n)"))
        '(assert-equal) "native assertions"))

(defn launch-promise-root-names ()
    '(%promise-class %lazy-builder-class %lazy-vector-class %lazy-tuple-class))

(defn launch-promise-helpers ()
    '(make-promise %forward-next %forward-cycle? %force-promise force))

(defn launch-promise-library ()
    (read (text+ "(" (read-text-file "promise-library.lxs") "\n)")))

(defn launch-promise-root-declarations ()
    (let ((roots (filter
                    (fn (form) (if (arm64-phase-form? form 'def 3)
                        (arm64-startup-symbol-in? (at form 1) (launch-promise-root-names)) false))
                    (launch-promise-library))))
        (arm64-require (= (map (fn (form) (at form 1)) roots) (launch-promise-root-names))
            "Missing or out-of-order stock promise classes")
        roots))

(defn launch-promise-budget-declaration ()
    (let ((matches (filter (fn (form) (if (arm64-phase-form? form 'def 3)
                        (eq? (at form 1) 'force-with-budget) false)) (launch-promise-library))))
        (arm64-require (= matches
            '((def force-with-budget
                (let ((try-acquire semaphore-acquire!) (release semaphore-release!)
                      (canonical-force force) (result-values values))
                    (fn (permit promise)
                        (if (try-acquire permit 0)
                            (try (result-values true (canonical-force promise))
                                (finally (release permit)))
                            (result-values false unit)))))))
            "Stock force-with-budget capture contract changed")
        ; A closed native entry calls the same four canonical bindings as
        ; the authenticated lexical captures. The finally path is unchanged.
        '(defn force-with-budget (permit promise)
            (if (semaphore-acquire! permit 0)
                (try (values true (force promise)) (finally (semaphore-release! permit)))
                (values false unit)))))

(defn launch-lazy-class-binding (name initializer public-fields private-fields)
    (arm64-require (if (arm64-phase-form? initializer 'class 4)
        (if (null? (at initializer 2)) (= (at initializer 3) (list 'quote public-fields)) false)
        false) "Unexpected stock lazy collection class")
    (list 'set name (list 'class (at initializer 1) nil (list 'quote (append public-fields private-fields)))))

(defn launch-promise-bindings ()
    (map (fn (form)
        (let ((name (at form 1)) (initializer (at form 2)))
            (cond
                ((arm64-startup-symbol-in? name '(%lazy-vector-class %lazy-tuple-class))
                    (launch-lazy-class-binding name initializer '(size force) '(promises)))
                ((eq? name '%lazy-builder-class)
                    (launch-lazy-class-binding name initializer '(size count sealed) '(transforms inputs running results)))
                (else (list 'set name initializer)))))
        (launch-promise-root-declarations)))

(defn launch-helper-name? (name)
    (if (arm64-independent-ir-typed-name? name) true
        (if (symbol? name)
            (if (syntax-contextual? name) false
                (arm64-control-name-member? name
                    '(%forward-next %forward-cycle? %force-promise %adaptive-set-dimensions %layout-lxd-read %g-wiki-open? %g-wiki-field %g-wiki-topic-strip %g-wiki-markup-text %g-wiki-view
                      %g-wiki-open-resolved %g-wiki-close %g-wiki-back %g-wiki-topic %g-wiki-dispatch %wiki-result %wiki-require %wiki-field? %wiki-payload %wiki-key-set %wiki-check-keys %wiki-check-entry %wiki-check-term %wiki-load! %wiki-lower %wiki-bounded-keys %wiki-visit %wiki-unique %wiki-words %wiki-join %wiki-intersect %wiki-root-keys)))
            false)))
(defn launch-debug-fixture-owner-route (definitions)
    (if (launch-debug-compile-fixture?)
        ; Apply an exact checked rewrite to the private owner constructor,
        ; not the Stop/close body or the stock Debug source.
        (append (read (text+ "(" (read-text-file "debug-fixture-route.lxs") "\n)"))
            (map (fn (form)
                (if (eq? (at form 1) 'studio-debug-compile-owner-runtime)
                    (let ((binding (at form 3)))
                        (let ((attach (at binding 2)))
                            (let ((backend (at attach 2)))
                                (arm64-require (if (eq? (car binding) 'let)
                                                   (if (eq? (car attach) '%studio-debug-runtime-with-native-backend)
                                                       (if (eq? (car backend) '%studio-debug-compile-only-backend)
                                                           (= (length backend) 5) false) false) false)
                                    "Compile-only Debug fixture constructor changed")
                                (launch-rewrite-exact form backend
                                    (cons 'studio-debug-fixture-backend
                                        (append (cdr backend) '((fn () generation))))))))
                    form))
                definitions))
        definitions))

(defn launch-debug-fixture-helpers ()
    (if (launch-debug-compile-fixture?)
        '(%studio-compile-handoff-same? %studio-compile-handoff-current? %studio-compile-handoff-read
          %studio-compile-handoff-reader %studio-debug-compile-only-data-backend
          studio-debug-fixture-canonical studio-debug-fixture-copy studio-debug-fixture-receive
          studio-debug-fixture-backend)
        nil))

(defn launch-debug-verified-worker-names ()
    '(%studio-debug-native-entry-cache %studio-debug-compile-same-key?
      %studio-debug-compile-reply-data %studio-debug-compile-ready-entry
      %studio-debug-compile-reply-state %studio-debug-compile-outcome
      %studio-debug-compile-finish %studio-debug-compile-lane
      %studio-debug-compile-backend %studio-debug-runtime-with-native-backend))

(defn launch-debug-verified-route-declarations ()
    (read (text+ "(" (read-text-file "debug-verified-route.lxs") "\n)")))

(defn launch-debug-verified-helpers ()
    (if (launch-debug-verified-activation?)
        (append (launch-debug-verified-worker-names)
            '(%li-debug-native-i64?)
            (map (fn (form) (at form 1)) (launch-debug-verified-route-declarations)))
        nil))

(defn launch-debug-verified-targets ()
    '((studio-debug-verified-native-candidate-open 0 2176)
      (studio-debug-verified-native-candidate-submit 2 2177)
      (studio-debug-verified-native-candidate-poll 2 2178)
      (studio-debug-verified-native-candidate-stop 2 2179)
      (studio-debug-verified-native-candidate-close 1 2180)
      (studio-debug-verified-native-canonical-open 0 2181)
      (studio-debug-verified-native-canonical-submit 2 2182)
      (studio-debug-verified-native-canonical-poll 2 2183)
      (studio-debug-verified-native-canonical-stop 2 2184)
      (studio-debug-verified-native-canonical-close 1 2185)
      (studio-debug-verified-native-scope 0 2186)
      (studio-debug-verified-native-prepare 5 2187)
      (studio-debug-verified-native-retry 1 2188)
      (studio-debug-verified-native-retire 1 2189)
      (studio-debug-verified-native-invoke-0 3 2190)
      (studio-debug-verified-native-invoke-1 4 2191)
      (studio-debug-verified-native-invoke-2 5 2192)
      (studio-debug-verified-native-invoke-3 6 2193)
      (studio-debug-verified-native-invoke-4 7 2194)
      (studio-debug-verified-native-invoke-5 8 2195)
      (studio-debug-verified-native-invoke-6 9 2196)
      (studio-debug-verified-native-invoke-7 10 2197)
      (studio-debug-verified-native-invoke-8 11 2198)))

(defn launch-private-debug-helpers ()
    '(%studio-debug-run-with-native-cache %studio-debug-compile-same-key? %studio-debug-run-with-compile-lane
      %studio-debug-run-with-compile-only %studio-debug-reset-frame-with
      %studio-debug-runtime-with-native-backend %studio-debug-compile-only-backend
      %studio-debug-stop-native-backend %studio-debug-run-with-backend
      %studio-debug-runtime-native-backend %studio-debug-open-direct
      %studio-debug-remember-direct-name %studio-debug-direct-run %studio-debug-direct-top))

; Only the build-owned phase unit may request private interpreter names.
; The caller must give an exact allowlist and a Studio capability; overlay
; helpers continue to use the original name policy.
(defn launch-private-helper-name? (name bindings private)
    (if (symbol? name)
        (if (syntax-contextual? name) false
            (if (= (arm64-startup-binding-op "%studio-workspace-capability" bindings) 12)
                (if (arm64-startup-symbol-in? name private)
                    (if (if (eq? name '%li-compiler-syntax=?) true
                            (arm64-startup-symbol-in? name (append (launch-private-debug-helpers) (launch-debug-fixture-helpers)
                                (launch-debug-verified-helpers)))) true
                        (arm64-boxed-interpreter-root? name (list (list (text+ name) 11)))) false)
                false))
        false))

; New class compiler helpers use a disjoint code-label range. Keep all
; existing startup code labels and the runtime callback slot allocator.
(defn launch-class-chain-helper-names ()
    '(arm64-class-chain-shape? arm64-class-chain-projection arm64-class-chain-prefix
      arm64-class-chain-rows arm64-class-chain-environment arm64-class-chain-method-prefix
      arm64-class-chain-policy-prefix arm64-class-chain-policy-rows arm64-class-chain-nearest-method arm64-class-chain-shares-parent-method?
      arm64-class-chain-method-body arm64-class-chain-method arm64-class-chain-checked
          arm64-class-binary-shape? arm64-class-binary-before? arm64-class-binary-insert
          arm64-class-binary-position arm64-class-binary-parameter? arm64-class-binary-method-prefix
          arm64-class-binary-dispatch-entries arm64-class-binary-dispatch arm64-class-binary-generic?
          arm64-class-binary-identity-operand arm64-class-binary-expression
          arm64-class-trinary-shape? arm64-class-trinary-before? arm64-class-trinary-insert
          arm64-class-trinary-specialized-row arm64-class-trinary-method-prefix
          arm64-class-trinary-dispatch-entries arm64-class-trinary-dispatch arm64-class-trinary-generic?))

(defn launch-class-chain-helper? (form start limit)
    (if (if (= start 2) (= limit 2048) false)
        (if (if (cons? form) (cons? (cdr form)) false)
            (arm64-startup-symbol-in? (at form 1) (launch-class-chain-helper-names))
            false)
        false))

; Keep the compile-only debug replay out of the regular launcher range.
(defn launch-debug-admission-helper? (form start limit)
    (if (if (= start 2) (= limit 2048) false)
        (if (if (cons? form) (cons? (cdr form)) false)
            (if (launch-debug-verified-activation?)
                (arm64-startup-symbol-in? (at form 1) (launch-debug-verified-helpers))
                (if (launch-debug-compile-only?)
                    (arm64-startup-symbol-in? (at form 1)
                        (append '(%studio-debug-compile-only-backend %studio-debug-runtime-with-native-backend
                            studio-debug-compile-owner-retry-close studio-debug-compile-owner-open-new
                            studio-debug-compile-owner-runtime studio-debug-compile-owner-reset)
                            (launch-debug-fixture-helpers))) false))
            false)
        false))

; These exact compiler-only helpers use fixed direct labels. Include them
; without shifting the linked startup entries or the normal helper budget.
(defn launch-scoped-compiler-helper-index (form start limit)
    (if (if (= start 2) (= limit 2048) false)
        (if (if (cons? form) (cons? (cdr form)) false)
            (let ((name (at form 1)))
                (cond ((eq? name 'arm64-boxed-direct-entry) 4160)
                      ((eq? name 'arm64-boxed-standalone-graph-entry) 4161)
                      ((eq? name 'ps-field-scan) 4162)
                      ((eq? name 'ps-manifest-key-once?) 4163)
                      ((eq? name 'studio-debug-do-span-node) 4164)
                      ((eq? name 'studio-debug-do-span-tree) 4165)
                      ((eq? name 'studio-debug-do-tree-site) 4166)
                      ((eq? name 'studio-project-test-task-by) 4167)
                      ((eq? name 'studio-project-linked-test-capture) 4168)
                      ((eq? name 'studio-project-linked-test-pair?) 4169)
                      ((eq? name 'studio-project-linked-test-assertion) 4170)
                      ((eq? name 'studio-project-linked-test-next) 4171)
                      ((eq? name 'studio-project-linked-test-file) 4172)
                      ((eq? name 'studio-project-linked-test-task) 4173)
                      ((eq? name 'studio-project-run-read-plan) 4174)
                      ((eq? name 'studio-project-run-use-plan) 4175)
                      ((eq? name 'studio-project-stock-read-plan) 4176)
                      (else -1)))
            -1)
        -1))

; Move replay has direct-call-only helpers. Allocate them outside stock
; labels and the published callable-value range, without shifting stock.
(defn launch-move-preview-helper? (form start limit)
    (if (if (= start 2) (if (= limit 2048) (launch-move-preview-replay?) false) false)
        (if (if (cons? form) (cons? (cdr form)) false)
            (let ((name (text+ (at form 1))))
                (if (text-prefix? name "rf-move-") true
                    (if (text-prefix? name "studio-refactor-move-") true
                        (if (eq? name "studio-move-stock-reserved") true
                            (if (eq? name "rf-unreserved?") true (eq? name "rf-stable-operator?"))))))
            false)
        false))

(defn launch-helper-plan-lane (definitions bindings private start limit first-slot slot-limit)
    ; Helper labels 2..2047 are distinct from the fixed startup labels.
    ; Direct calls never reserve runtime slots. A function used as a value
    ; receives one lazy, canonical slot during assembly emission.
    (arm64-require (if (list? definitions)
        (< (length (filter (fn (form)
                (cond ((launch-class-chain-helper? form start limit) false)
                      ((launch-debug-admission-helper? form start limit) false)
                      ((launch-move-preview-helper? form start limit) false)
                      ; The emitter assigns these fixed entry points separately.
                      ((if (cons? form) (cons? (cdr form)) false)
                          (let ((name (at form 1)))
                              (cond ((eq? name 'studio-entry) false)
                                    ((eq? name 'studio-dispatch) false)
                                    (else (< (launch-scoped-compiler-helper-index form start limit) 0)))))
                      (else true))) definitions))
            (+ (- limit start) 1)) false)
        "Native launch unit overlaps the reserved startup label range")
    (let ((plan nil) (seen nil) (index start) (chain-index 4096) (debug-index (if (launch-debug-verified-activation?) 4400 4128))
          (move-index 4200) (next-callable first-slot))
        (for/list ((form definitions))
            (arm64-require (if (list? form)
                    (if (arm64-source-head? form 'defn) (< 3 (length form)) false) false)
                "Native launch unit requires function declarations")
            (let ((name (at form 1)) (params (at form 2)))
                (arm64-require (if (if (launch-helper-name? name) true
                        (launch-private-helper-name? name bindings private))
                    (if (< (text-length (text+ name)) 129)
                        (not (arm64-boxed-primitive-name? name)) false) false)
                    "Invalid or reserved native launch function name")
                (arm64-require (if (null? (arm64-boxed-target name seen))
                    (if (eq? name 'studio-entry) true
                        (if (eq? name 'studio-launch-entry) false
                            (< (arm64-startup-binding-op (text+ name) bindings) 0))) false)
                    (text+ "Duplicate or conflicting native launch function: " name))
                (set seen (cons (list name) seen))
                (if (if (eq? name 'studio-entry) false (not (eq? name 'studio-dispatch)))
                    (let ((slot nil) (chain? (launch-class-chain-helper? form start limit))
                          (debug? (launch-debug-admission-helper? form start limit))
                          (move? (launch-move-preview-helper? form start limit))
                          (scoped (launch-scoped-compiler-helper-index form start limit)))
                        (arm64-require (cond (chain? (< chain-index 4128))
                                            (debug? (< debug-index (if (launch-debug-verified-activation?) 4480 4160)))
                                            (move? (< move-index 4288))
                                            ((< 0 scoped) true)
                                            (else (< index limit)))
                            "Native helper overlaps a reserved startup label")
                        (let ((assign (fn ()
                            (if (null? slot)
                                (do
                                    (arm64-require (< next-callable slot-limit)
                                        "Native Studio callback lane exhausted")
                                    (set slot next-callable)
                                    (set next-callable (+ next-callable 1)))
                                unit)
                            slot)))
                            (set plan (cons (list (list name (length params)
                                (cond (chain? chain-index) (debug? debug-index) (move? move-index)
                                      ((< 0 scoped) scoped) (else index))
                                assign) form) plan))
                            (cond (chain? (set chain-index (+ chain-index 1)))
                                  (debug? (set debug-index (+ debug-index 1)))
                                  (move? (set move-index (+ move-index 1)))
                                  ((< 0 scoped) unit)
                                  (else (set index (+ index 1))))))
                    unit)))
        (reverse plan)))
(defn launch-helper-plan-with-private (definitions bindings private)
    (launch-helper-plan-lane definitions bindings private 2 2048 0 768))
(defn launch-helper-plan (definitions bindings)
    (launch-helper-plan-with-private definitions bindings nil))
(defn launch-helpers-in-lane (plan bindings groups)
    (let ((grouped nil)
          (targets nil) (chunks nil))
        (let ((catalogue (map car plan)))
            (let ((remaining catalogue))
            (for/list ((group groups))
                (arm64-require (if (list? group) (< 1 (length group)) false)
                    "Invalid native launch group")
                (for/list ((name group))
                    (let ((target (arm64-boxed-target name catalogue)))
                        (arm64-require (if (null? target) false
                            (not (arm64-startup-symbol-in? name grouped)))
                            (text+ "Unknown or repeated native launch group member: " name))
                        (set grouped (cons name grouped)))))
            (for/list ((row plan))
                (let ((target (car row)) (form (at row 1)))
                    (set remaining (cdr remaining))
                    (let ((name (car target)) (params (at form 2)) (index (at target 2)))
                        (let ((group (car (filter (fn (members)
                                    (arm64-startup-symbol-in? name members)) groups))))
                            (let ((future (filter (fn (entry)
                                    (arm64-startup-symbol-in? (car entry) group))
                                remaining)))
                                (set chunks (cons (text+
                                    (arm64-boxed-linked-entry-with-state form index
                                        (cons target
                                            (append future targets
                                                (cond
                                                    ((if (launch-project-compile-only?)
                                                         (eq? name 'studio-project-compile-only-result) false)
                                                        (list (project-compile-only-bridge-target)))
                                                    ((if (launch-project-named-native-run?)
                                                         (eq? name 'studio-project-named-native-run-result) false)
                                                        (list (project-named-native-run-bridge-target)))
                                                    ((if (launch-condition-selected-run?)
                                                         (eq? name 'studio-condition-selected-source) false)
                                                        '((studio-condition-selected-native 0 2162)))
                                                    ((if (launch-stock-project-module-set?)
                                                         (eq? name 'studio-project-stock-linked-run) false)
                                                        '((studio-project-compile-stock-linked 2 2163)))
                                                    ((if (launch-stock-project-module-set?)
                                                         (eq? name 'studio-project-run-plan) false)
                                                        '((studio-project-stock-read-plan-scoped 1 2174)))
                                                    ((if (launch-stock-project-module-set?)
                                                         (eq? name 'arm64-class-module-listing-body) false)
                                                        '((studio-class-entry-scoped 5 2175)))
                                                    ((if (launch-stock-project-module-set?)
                                                         (eq? name 'studio-project-test-task) false)
                                                        '((studio-project-compile-stock-assertion 3 2173)))
                                                    ((if (launch-project-linked-build?)
                                                         (eq? name 'studio-linked-build-result) false)
                                                        '((studio-linked-build-native 2 2166)))
                                                    ((eq? name 'arm64-boxed-big-bytes)
                                                        '((studio-compiler-bigint-octets 1 2164)))
                                                    ((eq? name 'arm64-boxed-float)
                                                        '((studio-compiler-float-bits 1 2165)))
                                                    ((if (launch-debug-verified-activation?)
                                                         (arm64-startup-symbol-in? name
                                                            '(studio-debug-verified-candidate studio-debug-verified-canonical
                                                              studio-debug-verified-owner studio-debug-verified-invoke)) false)
                                                        (launch-debug-verified-targets))
                                                    ((if (launch-debug-compile-only?)
                                                         (arm64-startup-symbol-in? name
                                                             '(studio-debug-compile-owner-retry-close
                                                               studio-debug-compile-owner-open-new
                                                               studio-debug-compile-owner-runtime)) false)
                                                        (if (launch-debug-compile-close-latch?)
                                                            '((studio-debug-compile-native-open 0 2167)
                                                              (studio-debug-compile-native-submit 2 2168)
                                                              (studio-debug-compile-native-post-close 1 2170))
                                                            '((studio-debug-compile-native-open 0 2167)
                                                              (studio-debug-compile-native-submit 2 2168)
                                                              (studio-debug-compile-native-stop 2 2169)
                                                              (studio-debug-compile-native-close 1 2170))))
                                                    ((if (launch-debug-compile-fixture?)
                                                         (arm64-startup-symbol-in? name
                                                             '(studio-debug-fixture-backend studio-debug-fixture-copy)) false)
                                                        '((studio-debug-fixture-native-poll 2 2171)
                                                          (studio-debug-fixture-native-copy 3 2172)))
                                                    ((eq? name 'studio-console-native-load-asset)
                                                        '((studio-console-raw-load-asset 2 2099)))
                                                    ((eq? name 'studio-console-native-save-asset)
                                                        '((studio-console-raw-save-asset 3 2101)))
                                                    ((eq? name 'studio-console-assets)
                                                        (if (launch-owned-console-assets?)
                                                            '((studio-console-owned-child-eval 4 2102))
                                                            '((studio-console-open-compact 3 2100))))
                                                    (else nil))))
                                        bindings)
                                    (arm64-boxed-named-info form index)
                                    ".pushsection .data.rel.ro.laxis_closure,\"aw\",%progbits\n.p2align 3\n"
                                    ".Lstudiocall_" index ":\n"
                                    "    .quad " (length params) ", 0, .Llinked_boxed_" index "\n.popsection\n") chunks))
                                (set targets (cons target targets))))))))
        (list targets (apply text+ (reverse chunks))))))
(defn launch-helpers-with-private (definitions bindings groups private)
    (launch-helpers-in-lane (launch-helper-plan-with-private definitions bindings private) bindings groups))
(defn launch-helpers (definitions bindings groups)
    (launch-helpers-with-private definitions bindings groups nil))

(defn launch-dispatch (definitions bindings targets)
    (if (launch-has-dispatch? definitions)
        (let ((form (arm64-boxed-entry-definition definitions "studio-dispatch" nil)))
            (arm64-require (if (list? (at form 2)) (= (length (at form 2)) 3) false)
                "studio-dispatch must take event, argument and edited buffer")
            (text+ (arm64-boxed-linked-entry-with-state form 1 targets bindings)
                ".text\n.global laxis_aot_studio_dispatch\n.hidden laxis_aot_studio_dispatch\n"
                ".type laxis_aot_studio_dispatch,%function\n.set laxis_aot_studio_dispatch,.Llinked_boxed_1\n"))
        ""))
; Extract only declarations whose initializers are independent pure values.
; Retain the package's declaration order; computed roots own their own stages.
; Only build-owned layout bindings are selected here. The stock and legacy
; documents keep their exact bytes; they are data, never evaluated as source.
(defn launch-layout-text-roots ()
    '(layout-path layout-active-path layout-default-source layout-default-origin
      layout-bundled-path layout-source-origin layout-adaptive-migration-path
      layout-v12-source layout-v13-source layout-v15-source layout-v21-source
      layout-v221-source layout-v222-source layout-v238-source layout-v239-stock-source))
(defn launch-rewrite-exact (form original replacement)
    (if (= form original) replacement
        (if (cons? form)
            (if (arm64-source-head? form 'quote) form
                (cons (launch-rewrite-exact (car form) original replacement)
                      (launch-rewrite-exact (cdr form) original replacement)))
            form)))

; Only rewrite the trusted listing call in the installed native Run route.
; The verified source lane chooses the producer; the checked native import
; rows, not a listing header, determine which disposable services may open.
(defn launch-joint-run-route (form)
    (if (eq? (at form 1) 'studio-native-run-form)
        (let ((updated (launch-rewrite-exact form
                          '(studio-run-owned-restart-listing listing)
                          '(if (if (text-prefix? listing
                                       "// LAXIS unlinked boxed virtual timer assembly\n// LAXIS unlinked boxed restart, timer and event assembly\n")
                                   true
                                   (if timer
                                       (if (studio-native-run-has-restart? form 0)
                                           (if (text-prefix? listing
                                                   "// LAXIS unlinked boxed virtual timer assembly\n// LAXIS unlinked boxed restart and timer assembly\n")
                                               true
                                               (text-prefix? listing
                                                   "// LAXIS unlinked boxed virtual timer assembly\n// LAXIS unlinked boxed restart and event assembly\n"))
                                           (text-prefix? listing
                                               "// LAXIS unlinked boxed virtual timer assembly\n// Requires a verified disposable Studio virtual timer owner.\n"))
                                       false))
                               (studio-run-owned-joint-listing listing)
                               (studio-run-owned-restart-listing listing)))))
            (arm64-require (not (= form updated)) "Studio native Run listing call changed")
            updated)
        form))

(defn launch-layout-validation (forms)
    (let ((comparisons (launch-renderer-declarations forms '(layout-stock-legacy? layout-load-bundled)
                            "layout migration comparisons")))
        (let ((bundled (launch-rewrite-exact (at comparisons 1)
                  '(layout-data-equal? (host-layout-read (host-read layout-bundled-path)) (host-layout-read layout-embedded-source))
                  '(studio-layout-matches? (host-read layout-bundled-path) layout-embedded-source false))))
            (arm64-require (not (= bundled (at comparisons 1))) "Bundled layout comparison changed")
            (arm64-require (= (car comparisons)
                '(defn layout-stock-legacy? (source)
                  (let ((parsed (lxd-read source)))
                    (if (if (car parsed) (eq? (at parsed 1) 'layout) false)
                      (not (null? (filter (fn (known) (let ((other (host-layout-read known)))
                        (if (car other) (layout-data-equal? (at parsed 3) (at other 1)) false)))
                        (list layout-v12-source layout-v13-source layout-v15-source layout-v21-source
                              layout-v221-source layout-v222-source layout-v238-source layout-v239-stock-source)))) false))))
                "Stock layout migration comparison changed")
            (append
                '((defn layout-validate (source)
                      (if (if (null? layout-validation-cache) false
                              (eq? source (car layout-validation-cache)))
                          (at layout-validation-cache 1)
                          (let ((result (studio-layout-validate source)))
                              (if (car result) (set layout-validation-cache (list source result)) unit)
                              result)))
                  (defn layout-stock-legacy? (source)
                    (if (eq? source layout-embedded-source) false
                        (sequence-any? (fn (known) (studio-layout-matches? source known true))
                            (list layout-v12-source layout-v13-source layout-v15-source layout-v21-source
                                  layout-v221-source layout-v222-source layout-v238-source layout-v239-stock-source)))))
                (launch-renderer-declarations forms '(layout-migrate-stock) "layout migration")
                (list bundled)
                (launch-renderer-declarations forms
                    '(layout-start layout-reset layout-backup-slot layout-switch-adaptive layout-upgrade-adaptive)
                    "layout migration")
                '((defn studio-layout-initialize () (layout-start)))))))
(defn launch-layout-preference-save (forms)
    (let ((fn (car (launch-renderer-declarations forms '(layout-save-preferences) "layout preference writer"))))
        (arm64-require (= fn
            '(defn layout-save-preferences ()
                (host-write layout-preferences-path
                    (text+ (list 'lxd '(kind layout-preferences) '(name "layout-preferences")
                        (list 'payload (list layout-mode-override layout-accessory-enabled))) "\n"))))
            "Stock layout preference writer changed")
        '((defn layout-save-preferences ()
            (host-write layout-preferences-path
                (text+ (studio-data-repr (list 'lxd '(kind layout-preferences) '(name "layout-preferences")
                    (list 'payload (list layout-mode-override layout-accessory-enabled)))) "\n"))))))

(defn launch-post-seed-forms (forms)
    (let ((text-roots (append (launch-layout-text-roots) '(alien-session-conflict alien-session-root alien-session-project alien-session-name
                       alien-session-base alien-session-expected alien-session-position alien-session-tip
                       alien-session-base-oid alien-session-file-path alien-session-reading
                       alien-session-kind alien-session-command adaptive-destination adaptive-prefer chat-model git-target-path git-diff-tab git-watch-notice git-operation-notice git-pending
                       ide-live-entry ide-live-modules ide-live-active ide-live-previous
                       ide-release runtime-identity layout-message
                       storage-state chat-state chat-usage chat-draft chat-attachment-label ps-build-profile-path selected-module property-owner chat-access-path chat-answer chat-agent-edit chat-agent-new chat-agent-command-name
                       chat-agents-path chat-agent-selection-path chat-budget-path chat-optimization-path chat-budget-expanded-path
                       editor-last-find editor-find-path editor-replace-needle
                       terminal-output changes-output debug-log layout-preferences-path layout-panel-sizes-path
                       git-conflict-path git-conflict-base git-conflict-ours git-conflict-theirs
                       git-conflict-worktree git-conflict-view-mode
                       git-editor-active git-editor-buffer git-editor-markers git-editor-blame git-editor-notice git-editor-prefix
                       git-file git-compare-kind git-compare-left git-compare-right git-diff-mode
                       git-patch git-output git-diff-style git-file-filter git-history-mode git-report-kind
                       git-conflict-hash git-admin-kind git-admin-source git-admin-root git-admin-command
                       git-admin-description git-admin-target git-history-ref git-history-filter git-history-filter-value
                       git-history-latest git-rebase-base git-rebase-head git-rebase-branch git-bisect-head
                       git-partial-op git-partial-path git-partial-root git-partial-tab git-partial-hash
                       git-partial-selected git-partial-whole-command
                       git-bisect-branch git-bisect-fingerprint git-bisect-good git-stash-selected-ref
                       git-stash-selected-sha github-repository github-mode github-request github-selected github-head
                       github-active-request)))
          (bool-roots '(observer-dirty layout-preview debug-active debug-paused adaptive-chat-pinned git-ready git-auto-refresh chat-working chat-focused git-diff-focused git-conflict-active ide-initialized
                        %g-wiki-show-markup git-files-visible git-change-view git-history-more
                        git-editor-enabled git-editor-mapped git-editor-blame-enabled chat-opened chat-shell))
          (nil-roots '(ide-last-condition alien-session-edits alien-session-edit-ids alien-session-paths
                       alien-session-selected alien-session-queue alien-session-graph alien-session-scopes
                       alien-session-scope-queue alien-session-scope-current alien-session-scope-bases
                       alien-session-scope-side-queue alien-session-scope-side-current alien-session-scope-sides
                       alien-session-scope-entries alien-session-scope-comparison alien-session-scope-preview
                       alien-session-files alien-session-projected git-deferred git-compare-options chat-models property-key editor-undo-list editor-redo-list %wiki-tables git-editor-status git-admin-choices git-partial-header git-partial-hunks git-partial-hunk git-conflict-stages git-rebase-rows git-stash-entries github-entries github-draft github-confirmation debug-forms debug-breaks debug-watches debug-timings chat-history chat-agent-proposal layout-panel-sizes git-diff-tabs layout-current %g-wiki-current %g-wiki-history git-files git-report-items git-history-selection git-history-targets))
          (word-roots '(editor-find-offset debug-index window-width window-height git-history-page git-diff-next git-rebase-selected github-page github-request-sequence))
          (seeded false) (seen nil) (selected nil))
        (let ((wanted (append text-roots bool-roots nil-roots word-roots)))
            (for/list ((form forms))
                (cond
                    ((arm64-phase-form? form 'seed 1) (set seeded true))
                    ((if (arm64-source-head? form 'def)
                            (if (cons? (cdr form))
                                (arm64-startup-symbol-in? (at form 1) wanted) false)
                            false)
                        (let ((name (at form 1)))
                            (arm64-require (if seeded
                                (not (arm64-startup-symbol-in? name seen)) false)
                                (text+ "Repeated or pre-seed Studio literal: " name))
                            (arm64-require (arm64-phase-form? form 'def 3)
                                (text+ "Malformed Studio literal declaration: " name))
                            (let ((value (at form 2)))
                                (arm64-require (if (arm64-startup-symbol-in? name text-roots)
                                    (if (string? value)
                                        (if (arm64-startup-symbol-in? name
                                                '(ide-live-entry ide-live-modules ide-live-active ide-live-previous))
                                            (< 0 (text-length value)) true) false)
                                    (if (arm64-startup-symbol-in? name bool-roots)
                                        (if (eq? value true) true (eq? value false))
                                        (if (arm64-startup-symbol-in? name nil-roots)
                                            (null? value) (arm64-phase-i64? value))))
                                    (text+ "Unexpected Studio literal initializer: " name)))
                            (set seen (cons name seen))
                            (set selected (cons form selected))))
                    (true unit)))
            (arm64-require (= (length selected) (length wanted)) "Missing Studio literal declaration")
            (reverse selected))))
(defn launch-post-seed-assembly (forms)
    (let ((rows (append
                    (map (fn (form)
                        (if (arm64-startup-symbol-in? (at form 1) (launch-layout-text-roots))
                            (let ((bytes (arm64-startup-text-bytes (text->codepoints (at form 2)))))
                                (arm64-require (< (length bytes) 32769) "Oversized layout source")
                                (list (text+ (at form 1)) 5 0 bytes ""))
                            (if (if (arm64-startup-symbol-in? (at form 1) (launch-promise-root-names)) true
                                    (arm64-boxed-interpreter-root? (at form 1) (launch-bindings (list form))))
                                (do (arm64-require (null? (at form 2)) "Expected reserved native root")
                                    (list (text+ (at form 1)) 2 0 nil ""))
                                (arm64-startup-row form nil 0 nil)))) forms)
                    (list (list "layout-embedded-source" 6 0 (text->codepoints "layout-default-source") ""))))
          (label "laxis_aot_activate_studio_post_seed"))
        (text+ ".pushsection .data.rel.ro.local,\"aw\",%progbits\n"
            ".p2align 3\n.Lstudio_post_seed_rows:\n.popsection\n.text\n"
            (arm64-callback-prologue label)
            "    mov x3, #0\n"
            "    adrp x1, .Lstudio_post_seed_rows\n"
            "    add x1, x1, :lo12:.Lstudio_post_seed_rows\n"
            "    mov x2, #" (length rows) "\n    b laxis_activate_verified_data\n"
            ".size " label ", .-" label "\n"
            (arm64-startup-rows rows 0 nil ".Lstudio_post_seed_data_"))))
(defn launch-origin-forms (forms)
    (let ((previous nil) (selected nil))
        (for/list ((form forms))
            (if (if (arm64-source-head? form 'def)
                    (if (cons? (cdr form)) (eq? (at form 1) 'studio-entry) false) false)
                (do
                    (arm64-require (null? selected) "Duplicate Studio source path initializer")
                    (arm64-require (arm64-phase-form? form 'def 3) "Invalid Studio source path initializer")
                    (arm64-require (arm64-source-head? previous 'if) "Studio source seeding guard missing")
                    (set selected (list previous (at form 2))))
                (if (if (null? selected) false (= (length selected) 2))
                    (do
                        (arm64-require (if (arm64-phase-form? form 'if 4)
                            (if (arm64-phase-form? (at form 1) 'host-staging? 1)
                                (unit? (at form 2)) false) false)
                            "Unexpected Studio alternate source guard")
                        ; This stage runs only on cold launch. A verified
                        ; staging environment must not run this copy.
                        (set selected (append selected (list (at form 3)))))
                    unit))
            (set previous form))
        (arm64-require (= (length selected) 3) "Incomplete Studio source path initialization")
        selected))
(defn launch-origin-source-comparison (origin)
    (let ((match '(eq? (host-read "ide/studio.lxs") (host-ide-source))))
        (launch-rewrite-exact origin match '(studio-workspace-bundled-source-matches? "ide/studio.lxs"))))

(defn launch-origin-assembly (forms bindings)
    (let ((member (at forms (length (arm64-workspace-first-defs forms))))
          (origin (launch-origin-forms forms)))
        (arm64-require (if (arm64-source-head? member 'defn)
            (if (eq? (at member 1) 'member?) (= (length (at member 2)) 2) false) false)
            "Expected Studio membership helper before workspace seed")
        (let ((targets '((member? 2 2048 nil))))
            (text+
                (arm64-boxed-linked-entry-with-state member 2048 nil bindings)
                (arm64-boxed-linked-entry-with-state
                    (list 'defn 'studio-origin-path-value nil (car origin)
                        (launch-origin-source-comparison (at origin 1))) 2049 targets bindings)
                ".global laxis_aot_studio_origin_path_value\n.hidden laxis_aot_studio_origin_path_value\n"
                ".type laxis_aot_studio_origin_path_value,%function\n.set laxis_aot_studio_origin_path_value,.Llinked_boxed_2049\n"
                (arm64-boxed-linked-entry-with-state
                    (list 'defn 'studio-origin-copy-alternate nil (at origin 2)) 2050 targets bindings)
                ".global laxis_aot_studio_origin_copy_alternate\n.hidden laxis_aot_studio_origin_copy_alternate\n"
                ".type laxis_aot_studio_origin_copy_alternate,%function\n.set laxis_aot_studio_origin_copy_alternate,.Llinked_boxed_2050\n"))))
; Use the deployed source of the computed Git root, not an empty
; placeholder. The reader runs with the workspace service attached.
(defn launch-git-target-assembly (forms bindings)
    (let ((selected (filter (fn (form)
                (if (arm64-phase-form? form 'def 3)
                    (eq? (at form 1) 'git-target) false)) forms)))
        (arm64-require (= (length selected) 1) "Missing or duplicate Studio Git target initializer")
        (text+
            (arm64-boxed-linked-entry-with-state
                (list 'defn 'studio-git-target-value nil (at (car selected) 2))
                2052 '((member? 2 2048 nil)) bindings)
            ".global laxis_aot_studio_git_target_value\n.hidden laxis_aot_studio_git_target_value\n"
            ".type laxis_aot_studio_git_target_value,%function\n.set laxis_aot_studio_git_target_value,.Llinked_boxed_2052\n")))
; Lexical POSIX path components, matching the old filesystem iterator:
; one root slash, no repeated separators, and a final empty component
; only when a non-root component is followed by trailing slashes.
(defn launch-posix-path-declarations ()
    '((defn host-relative (path prefix)
        (if (text-prefix? path prefix)
            (if (eq? prefix "") path (text-slice path (text-length prefix) (text-length path)))
            (throw (condition ':error "path outside project"))))
      (defn studio-path-last (parts)
        (if (null? (cdr parts)) (car parts) (studio-path-last (cdr parts))))
      (defn file-name (path)
        (let ((parts (host-path-parts path)))
            (if (null? parts) ""
                (let ((last (studio-path-last parts)))
                    (if (eq? last "/") "" last)))))))

(defn launch-ui-library-text (forms)
    (let ((source nil) (loaded false))
        (for/list ((form forms))
            (if (arm64-phase-form? form 'if 4)
                (let ((write (at form 3)))
                    (if (if (arm64-phase-form? write 'host-write 3)
                            (eq? (at write 1) "src/lib/ui.lxs") false)
                        (do
                            (arm64-require (if (null? source) (not loaded) false)
                                "Repeated or late Studio UI library seed")
                            (arm64-require (arm64-companion-present? (at form 1) "src/lib/ui.lxs")
                                "Unexpected Studio UI seed guard")
                            (arm64-require (if (unit? (at form 2)) (string? (at write 2)) false)
                                "Unsupported Studio UI seed initializer")
                            (set source (at write 2)))
                        unit))
                (if (if (arm64-phase-form? form 'load 2)
                        (eq? (at form 1) "src/lib/ui.lxs") false)
                    (do
                        (arm64-require (if (not loaded) (not (null? source)) false)
                            "Unexpected Studio UI load")
                        (set loaded true))
                    unit)))
        (arm64-require loaded "Missing Studio UI library")
        source))
; Closed quasiquote expansion: substitute only the two literal operands.
; No guest evaluation, splice, nested quasiquote or callback at build time.
(defn launch-ui-template (template name kind)
    (if (cons? template)
        (if (arm64-phase-form? template 'unquote 2)
            (if (eq? (at template 1) 'name) name
                (if (eq? (at template 1) 'kind) kind
                    (error "Unbound Studio container template parameter")))
            (do
                (arm64-require (not (arm64-startup-symbol-in? (car template)
                    '(unquote unquote-splicing quasiquote)))
                    "Unsupported Studio container template form")
                (cons (launch-ui-template (car template) name kind)
                    (launch-ui-template (cdr template) name kind))))
        template))
(defn launch-ui-declarations (forms)
    (let ((unit-forms (read (text+ "(" (launch-ui-library-text forms) "\n)")))
          (template nil) (seen nil) (result nil)
          (widgets '(node col row scroll hscroll label button field ui-selection-button)))
        (for/list ((form unit-forms))
            (cond
                ((if (arm64-phase-form? form 'defmacro 4)
                        (eq? (at form 1) 'define-container) false)
                    (arm64-require (if (null? template)
                        (if (= (at form 2) '(name kind))
                            (arm64-phase-form? (at form 3) 'quasiquote 2) false) false)
                        "Unsupported Studio define-container macro")
                    (set template (at (at form 3) 1)))
                ((arm64-source-head? form 'define-container)
                    (arm64-require (if (arm64-phase-form? form 'define-container 3)
                        (if (symbol? (at form 1)) (string? (at form 2)) false) false)
                        "Invalid Studio container declaration")
                    (arm64-require (not (null? template)) "Studio container macro is unavailable")
                    (let ((name (at form 1)))
                        (arm64-require (if (arm64-startup-symbol-in? name widgets)
                            (not (arm64-startup-symbol-in? name seen)) false)
                            "Unexpected or repeated Studio container")
                        (let ((lowered (launch-ui-template template name (at form 2))))
                            (arm64-require (if (arm64-source-head? lowered 'defn)
                                (eq? (at lowered 1) name) false)
                                "Studio container template must create the declared function")
                            (set seen (cons name seen))
                            (set result (cons lowered result)))))
                ((if (arm64-source-head? form 'defn)
                        (arm64-startup-symbol-in? (at form 1) widgets) false)
                    (let ((name (at form 1)))
                        (arm64-require (not (arm64-startup-symbol-in? name seen))
                            "Repeated Studio widget declaration")
                        (set seen (cons name seen))
                        (set result (cons form result))))
                (true unit)))
        (arm64-require (= (length result) (length widgets)) "Incomplete Studio UI constructor set")
        (reverse result)))
(defn launch-ui-request-declarations (forms)
    (let ((unit-forms (read (text+ "(" (launch-ui-library-text forms) "\n)"))))
        (let ((requests (filter (fn (form)
                    (if (cons? form)
                        (arm64-startup-symbol-in? (at form 1)
                            '(UiRequest UiChoiceRequest UiPromptRequest ui-request-data ui-choice ui-prompt define-menu))
                        false)) unit-forms)))
            ; These constructors immediately project a fixed known class and
            ; its slots to data. No request object escapes to user code.
            (arm64-require (= requests
                '((defclass UiRequest () (title event))
                  (defclass UiChoiceRequest (UiRequest) (choices))
                  (defclass UiPromptRequest (UiRequest) (hint initial))
                  (defgeneric ui-request-data (request))
                  (defmethod ui-request-data ((request UiChoiceRequest))
                    (list "choose" (slot request 'title) (slot request 'event) (slot request 'choices)))
                  (defmethod ui-request-data ((request UiPromptRequest))
                    (list "prompt" (slot request 'title) (slot request 'hint)
                        (slot request 'event) (slot request 'initial)))
                  (defn ui-choice (title event choices)
                    (ui-request-data (new UiChoiceRequest title event choices)))
                  (defn ui-prompt (title hint event initial)
                    (ui-request-data (new UiPromptRequest title event hint initial)))
                  (defmacro define-menu (name title event &body choices)
                    `(defn ,name () (choose-action ,title ,event ',choices)))))
                "Stock Studio UI request schema changed")
            '((defn ui-choice (title event choices) (list "choose" title event choices))
              (defn ui-prompt (title hint event initial) (list "prompt" title hint event initial))))))

(defn launch-ui-menu (forms name)
    (let ((matches (filter (fn (form)
                (if (arm64-source-head? form 'define-menu) (eq? (at form 1) name) false)) forms)))
        (arm64-require (= (length matches) 1) (text+ "Missing or duplicate Studio menu: " name))
        (let ((form (car matches)))
            (arm64-require (if (list? form) (if (< 4 (length form))
                    (if (string? (at form 2)) (string? (at form 3)) false) false) false)
                (text+ "Invalid Studio menu: " name))
            (let ((choices (cdr (cdr (cdr (cdr form))))))
                (for/list ((choice choices))
                    (arm64-require (if (list? choice) (if (= (length choice) 2)
                            (if (string? (car choice)) (string? (at choice 1)) false) false) false)
                        (text+ "Invalid Studio menu choice: " name)))
                (list (list 'defn name nil
                    (list 'choose-action (at form 2) (at form 3) (list 'quote choices))))))))

(defn launch-editor-library (companions)
    (let ((forms (launch-stock-companion-declarations companions "editor.lxs"
                        '(editor-find editor-line-range editor-replace-step editor-replace-all
                          editor-history-add editor-history-find editor-history-remove))))
        (let ((replace (launch-rewrite-exact (at forms 2)
                         '(reduce text+ (reverse (cons (text-slice source offset (text-length source)) chunks)) "")
                         '(apply text+ (reverse (cons (text-slice source offset (text-length source)) chunks))))))
            (arm64-require (not (= replace (at forms 2))) "Stock editor replace concatenation changed")
            (arm64-require (= (at forms 6) '(defn editor-history-remove (history record)
                (if (null? history) nil (if (eq? (car history) record) (cdr history)
                    (cons (car history) (editor-history-remove (cdr history) record))))))
                "Stock editor history removal changed")
            (append (list (car forms) (at forms 1)
                        (launch-rewrite-exact replace
                            '(error "Replacement limit (10000 matches)")
                            '(throw (condition ':error "Replacement limit (10000 matches)")))
                        (at forms 3) (at forms 4) (at forms 5))
                '((defn studio-editor-history-drop (history record prefix)
                    (if (null? history) (reverse prefix)
                        (if (eq? (car history) record) (append (reverse prefix) (cdr history))
                            (studio-editor-history-drop (cdr history) record (cons (car history) prefix)))))
                  (defn editor-history-remove (history record) (studio-editor-history-drop history record nil)))))))

(defn launch-ui-actions (forms)
    (append
        (launch-renderer-declarations forms '(prompt-action choose-action path-options) "editor request actions")
        (launch-renderer-declarations forms '(open-file) "editor file open")
        (launch-renderer-declarations forms '(close-tab) "editor tab close")
        (launch-renderer-declarations forms '(save-buffer save-all) "native editor save")
        (launch-renderer-declarations forms '(project-files project-path) "active project paths")
        '((defn create-file (name)
            (if (studio-create-empty-file name) (open-file name)
                (set status "File already exists"))))
        (list (launch-rewrite-exact (launch-scalar-definition forms 'project-create-file)
                    '(error "Invalid project file path")
                    '(throw (condition ':error "Invalid project file path"))))
        (launch-renderer-declarations forms '(import-source) "Android document import")
        (launch-renderer-declarations forms '(choose-file choose-entry choose-test choose-library)
            "source selection actions")
        (launch-ui-menu forms 'file-menu)
        (launch-ui-menu forms 'compile-menu)
        '((defn host-debug-index (source)
            (let ((parsed (host-layout-read source)))
                (if (car parsed)
                    (let ((value (at parsed 1)))
                        (if (if (integer? value) (< 0 value) false) value false))
                    false))))))
; Use the shipped project manifest grammar and picker. Resolve the constant
; from the bundled source rather than duplicating its schema in the bridge.
(defn launch-project-picker-bind (form keys)
    (if (eq? form 'ps-keys) keys
        (if (= form '(ps-all? symbol? exports))
            '(ps-all? (fn (value) (symbol? value)) exports)
            (if (list? form)
                (if (null? form) form
                    (if (eq? (car form) 'quote) form
                        (map (fn (child) (launch-project-picker-bind child keys)) form)))
                form))))
(defn launch-project-path-filter (forms)
    (let ((stock (car (launch-renderer-declarations forms '(ps-project-paths-in) "project path rule"))))
        (let ((body (at stock 3)))
            (arm64-require (if (= (at stock 2) '(files))
                (if (arm64-phase-form? body 'filter 3) (eq? (at body 2) 'files) false) false)
                "Unexpected project path filter")
            ; Only candidates that can satisfy the original component rule.
            (list (list 'defn 'ps-project-paths-in '(files)
                (list 'filter (at body 1)
                    '(filter (fn (path) (if (text-prefix? path "projects/")
                        (text-suffix? path ".lxp") false)) files)))))))
(defn launch-project-manifests (forms)
    (let ((stock (car (launch-renderer-declarations forms '(project-manifests) "project manifest listing"))))
        (arm64-require (= stock
            '(defn project-manifests ()
                (filter (fn (path) (car (ps-read path))) (ps-project-paths))))
            "Stock project manifest listing changed")
        ; A single workspace snapshot scopes the whole read-only operation.
        '((defn project-manifests ()
            (let ((files (host-files)))
                (filter (fn (path) (car (ps-read-in path files))) (ps-project-paths-in files)))))))
; The dependency writer validates the bytes it captured, not a second
; read. Specialize the stock reader so path and document rules stay shared.
(defn launch-project-captured-manifest (forms keys)
    (let ((stock (car (launch-renderer-declarations forms '(ps-read-in) "captured manifest reader"))))
        (let ((body (at stock 3)))
            (arm64-require (if (= (at stock 2) '(path files))
                (arm64-boxed-tree-has? body 'host-read true) false)
                "Unexpected project manifest reader")
            (let ((captured (launch-rewrite-exact body '(host-read path) 'captured-source)))
                (arm64-require (not (arm64-boxed-tree-has? captured 'host-read true))
                    "Captured manifest reader must not read the file")
                (list (launch-project-picker-bind
                    (list 'defn 'studio-project-read-captured-manifest '(path files captured-source) captured)
                    keys))))))

; Keep the stock path checks; hand only text to the manifest parser.
(defn launch-project-manifest-status-tree (form)
    (if (cons? form)
        (cond
            ((arm64-source-head? form 'quote) form)
            ((if (arm64-phase-form? form 'let 3)
                 (= (at form 1) '((source (host-read path)))) false)
                (list 'let '((source (studio-workspace-read-status path)))
                    (list 'cond
                        '((eq? source -64) (list false (text+ path ": Manifest exceeds the workspace read limit.")))
                        '((not (string? source)) (list false (text+ path ": Could not read manifest.")))
                        (list 'else (at form 2)))))
            (else (cons (launch-project-manifest-status-tree (car form))
                        (launch-project-manifest-status-tree (cdr form)))))
        form))

(defn launch-project-manifest-with-status (stock)
    (let ((body (launch-project-manifest-status-tree (at stock 3))))
        (arm64-require (if (= (at stock 2) '(path files))
            (if (arm64-boxed-tree-has? body 'studio-workspace-read-status true)
                (not (arm64-boxed-tree-has? body 'host-read true)) false) false)
            "Expected checked stock manifest reader")
        (list 'defn 'ps-read-in '(path files) body)))

(defn launch-project-manifest-scan-forms ()
    '((defn ps-field-scan (fields key fallback seen found)
        (if (null? fields)
            (if seen (if (= (length found) 2) (at found 1) fallback) fallback)
            (let ((field (car fields)) (rest (cdr fields)))
                (if (if (list? field) (if (null? field) false (eq? (car field) key)) false)
                    (if seen fallback (ps-field-scan rest key fallback true field))
                    (ps-field-scan rest key fallback seen found)))))
      (defn ps-manifest-key-once? (keys wanted seen)
        (if (null? keys) seen
            (if (eq? (car keys) wanted)
                (if seen false (ps-manifest-key-once? (cdr keys) wanted true))
                (ps-manifest-key-once? (cdr keys) wanted seen))))))

(defn launch-project-manifest-with-field-scan (stock)
    (arm64-require (= stock
        '(defn ps-field (doc key fallback)
            (let ((matches (filter (fn (x) (if (list? x)
                                (if (null? x) false (eq? (car x) key)) false)) (cdr doc))))
                (if (= (length matches) 1)
                    (if (= (length (car matches)) 2) (at (car matches) 1) fallback)
                    fallback))))
        "Unexpected project manifest field lookup")
    (list 'defn 'ps-field (at stock 2)
        (list 'let '((fields (cdr doc)))
            (list 'if '(list? fields)
                '(ps-field-scan fields key fallback false nil)
                (launch-rewrite-exact (at stock 3) '(cdr doc) 'fields)))))

(defn launch-project-manifest-with-key-scan (stock)
    (let ((prior '(= (length (filter (fn (v) (eq? v k)) keys)) 1))
          (body (at stock 3)))
        (let ((updated (launch-rewrite-exact body prior '(ps-manifest-key-once? keys k false))))
            (arm64-require (if (= (at stock 2) '(doc)) (not (= body updated)) false)
                "Expected checked stock manifest key validation")
            (list 'defn 'ps-valid-doc? '(doc) updated))))

(defn launch-project-picker (forms)
    (let ((key-defs (filter (fn (form)
                (if (arm64-phase-form? form 'def 3)
                    (eq? (at form 1) 'ps-keys) false)) forms)))
        (arm64-require (= (length key-defs) 1) "Missing or duplicate manifest keys")
        (let ((keys (at (car key-defs) 2)))
            (arm64-require (arm64-phase-form? keys 'quote 2) "Manifest keys must be quoted")
            (append
                '((defn host-project-from-manifest (path)
                    (let ((parts (host-path-parts path)))
                        (if (= (length parts) 3)
                            (let ((name (at parts 1)))
                                (if (if (host-project-name? name)
                                        (eq? path (text+ "projects/" name "/" name ".lxp")) false)
                                    name (throw (condition ':error "invalid manifest path"))))
                            (throw (condition ':error "invalid manifest path"))))))
                (launch-project-path-filter forms)
                (launch-project-manifest-scan-forms)
                (map (fn (form)
                    (launch-project-picker-bind
                        (cond ((eq? (at form 1) 'ps-read-in) (launch-project-manifest-with-status form))
                              ((eq? (at form 1) 'ps-field) (launch-project-manifest-with-field-scan form))
                              ((eq? (at form 1) 'ps-valid-doc?) (launch-project-manifest-with-key-scan form))
                              (else form)) keys))
                    (launch-renderer-declarations forms
                        '(ps-field ps-module-name ps-project-paths
                          ps-valid-version? ps-valid-dep? ps-all? ps-profile? ps-key
                          ps-source-name? ps-valid-fields? ps-valid-doc? ps-read-in ps-read)
                        "production manifest checks"))
                (launch-project-captured-manifest forms keys)
                (launch-project-manifests forms)
                (launch-renderer-declarations forms
                    '(project-name-from-manifest choose-project)
                    "production project chooser")))))
(defn launch-scalar-definition (forms wanted)
    (let ((found (filter (fn (form)
                (if (arm64-source-head? form 'defn) (eq? (at form 1) wanted) false)) forms)))
        (arm64-require (= (length found) 1) (text+ "Missing scalar IR declaration: " wanted))
        (car found)))

(defn launch-scalar-rewrite (form)
    (cond
        ((symbol? form) (if (eq? form 'boolean?) 'studio-scalar-boolean? form))
        ((cons? form)
            (cond
                ((arm64-source-head? form 'quote) form)
                ; Plain interned symbols in the boxed arena do not carry
                ; syntax contexts. This lane cannot expand contextual input.
                ((arm64-phase-form? form 'syntax-contextual? 2) false)
                ((arm64-phase-form? form 'error 2)
                    (list 'throw (list 'condition '(quote :error) (launch-scalar-rewrite (at form 1)))))
                (else (cons (launch-scalar-rewrite (car form)) (launch-scalar-rewrite (cdr form))))))
        (else form)))

; Link the repo's independent IR stages for ordinary, non-contextual scalar
; input. This is not a fallback for unsupported full-compiler forms.
(defn launch-scalar-groups ()
    '((arm64-scalar-source-binary arm64-scalar-source-node)
      (arm64-scalar-emit-binary arm64-scalar-emit-node)
      (arm64-scalar-machine-binary arm64-scalar-machine-node)))
(defn launch-scalar-ir (studio)
    (let ((forms (read (text+ "(" (read-text-file "scalar-ir.lxs") "\n)"))))
        (append
            '((defn studio-scalar-boolean? (value)
                (if (eq? value true) true (eq? value false)))
              (defn arm64-require (test message)
                (if test true (throw (condition ':error message))))
              (defn arm64-phase-i64? (value) (integer? value))
              (defn arm64-independent-ir-i64? (value) (integer? value))
              (defn arm64-independent-ir-constant-assembly (number)
                (let ((lane 1) (out (text+ "    movz x0, #" (studio-i64-lane number 0) "\n")))
                    (loop (< lane 4)
                        (let ((next (studio-i64-lane number lane)))
                            (if (= next 0) unit
                                (set out (text+ out "    movk x0, #" next ", lsl #" (* lane 16) "\n"))))
                        (set lane (+ lane 1)))
                    out)))
            (map (fn (name) (launch-scalar-rewrite (launch-scalar-definition forms name)))
                '(arm64-control-name-member? arm64-control-syntax-name? arm64-control-global-name?
                  arm64-phase-form? arm64-independent-ir-constant arm64-independent-ir-plus
                  arm64-independent-ir-literal-plus? arm64-independent-ir-typed-name?
                  arm64-independent-ir-unary-add? arm64-independent-native-ir
                  arm64-independent-ir-symbol? arm64-independent-ir-tag?
                  arm64-independent-ir-list-size? arm64-independent-ir-i64-node?
                  arm64-independent-ir-function-name? arm64-independent-ir-constant?
                  arm64-independent-ir-zero-argument? arm64-independent-ir-single-parameter?
                  arm64-independent-ir-unary-add-node? arm64-independent-ir-literal-add-node?
                  arm64-independent-ir-fold-literal-plus arm64-independent-ir-add-assembly
                  arm64-independent-ir-assembly-body arm64-independent-native-emit-ir
                  arm64-scalar-operator? arm64-scalar-signature arm64-scalar-argument
                  arm64-scalar-source-binary arm64-scalar-source-node arm64-scalar-native-ir
                  arm64-scalar-save-params arm64-scalar-binary-instruction
                  arm64-scalar-emit-binary arm64-scalar-emit-node arm64-scalar-emit-ir
                  arm64-scalar-machine-lanes arm64-scalar-machine-word arm64-scalar-machine-binary
                  arm64-scalar-machine-node arm64-scalar-machine-ir))
            (list (launch-rewrite-exact
                (launch-rewrite-exact
                    (launch-rewrite-exact (launch-scalar-definition studio 'bootstrap-compile)
                        'bootstrap-compile 'studio-scalar-preview)
                    'native-ir 'arm64-scalar-native-ir)
                'native-emit-ir 'arm64-scalar-emit-ir))
            '((defn studio-scalar-preview-source (source)
                (let ((parsed (host-layout-read source)))
                    (if (car parsed) (studio-scalar-preview (at parsed 1))
                        (list false "Expected one plain scalar expression or typed function" ""))))))))

(defn launch-project-branch (command key)
    (let ((matches (filter (fn (form)
                (if (arm64-phase-form? form 'if 4)
                    (= (at form 1) (list 'eq? 'event key)) false))
                (cdr (cdr (cdr command))))))
        (arm64-require (= (length matches) 1) (text+ "Missing or duplicate Studio project action: " key))
        (car matches)))

(defn launch-project-profile-roots (forms)
    (let ((command (launch-scalar-definition forms 'ps-command)))
        (let ((choose (launch-project-branch command "choose-profile"))
              (change (launch-project-branch command "set-profile"))
              (load-form (launch-scalar-definition forms 'ps-load-profile)))
            (arm64-require (= load-form
                '(defn ps-load-profile ()
                    (if (member? ps-build-profile-path (host-files))
                        (let ((r (lxd-read (host-read ps-build-profile-path))))
                            (if (car r)
                                (let ((selected (at r 3)))
                                    (if (if (eq? (at r 1) 'build-profile)
                                            (member? selected '(Debug Release)) false)
                                        (set profile selected) unit))
                                unit)) unit)))
                "Stock build profile loader changed")
            (arm64-require (= (at change 2)
                '(if (member? arg '("Debug" "Release"))
                    (do (set profile (if (eq? arg "Release") 'Release 'Debug))
                        (host-write ps-build-profile-path
                            (text+ (list 'lxd '(kind build-profile) '(name "build-profile") (list 'payload profile))))
                        (set status (text+ "Profile: " profile))) unit))
                "Stock build profile action changed")
            (cons (list 'defn 'studio-profile-choose nil (at choose 2))
                '((defn studio-profile-saved (fallback)
                    (if (if (host-safe-path? ps-build-profile-path)
                            (host-file-present? ps-build-profile-path) false)
                        (let ((r (lxd-read (host-read ps-build-profile-path))))
                            (if (car r)
                                (let ((selected (at r 3)))
                                    (if (if (eq? (at r 1) 'build-profile)
                                            (member? selected '(Debug Release)) false)
                                        selected fallback))
                                fallback))
                        fallback))
                  (defn ps-load-profile () (set profile (studio-profile-saved profile)))
                  (defn studio-profile-set (arg)
                    (if (member? arg '("Debug" "Release"))
                        (let ((next (if (eq? arg "Release") 'Release 'Debug)))
                            (host-write ps-build-profile-path
                                (studio-data-repr (list 'lxd '(kind build-profile)
                                    '(name "build-profile") (list 'payload next))))
                            (set profile next)
                            (set status (text+ "Profile: " profile))) unit)))))))

(defn launch-project-data-actions (forms)
    (append
        (launch-renderer-declarations forms '(ps-workspace-read ps-solution-projects) "workspace descriptor")
        (list (launch-rewrite-exact (launch-scalar-definition forms 'ps-root)
                    '(error "Select a named project")
                    '(throw (condition ':error "Select a named project"))))
        (launch-renderer-declarations forms '(ps-modules-in ps-modules ps-owner-prefix) "project module paths")
        (let ((menus (launch-renderer-declarations forms
                       '(ps-toggle-folder ps-menu ps-all-manifests ps-module-menu ps-choose-dependency)
                       "project menus")))
            (if (launch-project-linked-build?)
                (cons (launch-scalar-definition
                          (read (text+ "(" (read-text-file "linked-build-menu.lxs") "\n)"))
                          'ps-linked-build-commands)
                    (map (fn (form)
                        (if (eq? (at form 1) 'ps-menu)
                            (let ((command (at form 3)))
                                (arm64-require (eq? (car command) 'choose-action) "Linked Build expects Project menu")
                                (list 'defn 'ps-menu nil
                                    (list 'choose-action (at command 1) (at command 2)
                                        (list 'ps-linked-build-commands (at command 3) true))))
                            form)) menus))
                menus))
        (launch-project-profile-roots forms)))

(defn launch-project-profile-assembly (forms bindings targets)
    (arm64-require (launch-defaults-match? forms '(def profile (quote Debug)))
        "Studio default build profile changed")
    (launch-agent-root-callback '(studio-profile-saved 'Debug)
        2059 "laxis_aot_studio_profile_value" bindings targets))

(defn launch-project-plan-rewrite (form)
    (if (cons? form)
        (cond
            ((arm64-source-head? form 'quote) form)
            ((arm64-phase-form? form 'list->sorted-set 2)
                (list 'studio-project-path-set (launch-project-plan-rewrite (at form 1))))
            ((arm64-phase-form? form 'sorted-set-contains? 3)
                (cons 'dictionary-contains? (launch-project-plan-rewrite (cdr form))))
            ((if (arm64-phase-form? form 'apply 3) (eq? (at form 1) 'append) false)
                (list 'reduce 'append (launch-project-plan-rewrite (at form 2)) nil))
            ((= form '(text+ "Circular dependency: " trail " -> " path))
                '(text+ "Circular dependency: " (studio-data-repr trail) " -> " path))
            (else (cons (launch-project-plan-rewrite (car form))
                        (launch-project-plan-rewrite (cdr form)))))
        form))

(defn launch-project-plan (forms)
    (append
        (launch-renderer-declarations forms '(ps-module-relative-path) "owned module path")
        '((defn studio-project-path-set (paths)
            (dictionary-from-pairs (map (fn (path) (list path true)) (ps-unique paths)))))
        (map launch-project-plan-rewrite
            (launch-renderer-declarations forms
                '(ps-listed-sources-in ps-listed-sources ps-entry-path ps-source-paths-in
                  ps-deps-in ps-record-in ps-order-deps-in ps-visit-in)
                "validated project plan"))
        (let ((stock (launch-scalar-definition forms 'ps-plan)))
            (arm64-require (if (= (at stock 2) '(path))
                (arm64-boxed-tree-has? (at stock 3) 'host-files true) false)
                "Unexpected project-plan snapshot")
            (list (list 'defn 'ps-plan-in '(path files)
                        (launch-rewrite-exact (at stock 3) '(host-files) 'files))
                '(defn ps-plan (path) (ps-plan-in path (host-files)))))))

(defn launch-project-candidate-name (name)
    (cond
        ((eq? name 'ps-read-in) 'studio-project-candidate-read)
        ((eq? name 'ps-listed-sources-in) 'studio-project-candidate-listed-sources)
        ((eq? name 'ps-source-paths-in) 'studio-project-candidate-source-paths)
        ((eq? name 'ps-deps-in) 'studio-project-candidate-deps)
        ((eq? name 'ps-record-in) 'studio-project-candidate-record)
        ((eq? name 'ps-order-deps-in) 'studio-project-candidate-order)
        ((eq? name 'ps-visit-in) 'studio-project-candidate-visit)
        ((eq? name 'ps-plan-in) 'studio-project-candidate-plan)
        (else nil)))

(defn launch-project-candidate-rewrite (form)
    (if (cons? form)
        (if (arm64-source-head? form 'quote) form
            (let ((name (launch-project-candidate-name (car form))))
                (if name (cons name (append (map launch-project-candidate-rewrite (cdr form))
                                        '(candidate-doc)))
                    (cons (launch-project-candidate-rewrite (car form))
                          (launch-project-candidate-rewrite (cdr form))))))
        form))

(defn launch-project-candidate-declarations (plan)
    (map (fn (form)
            (cons 'defn (cons (launch-project-candidate-name (at form 1))
                (cons (append (at form 2) '(candidate-doc))
                    (map launch-project-candidate-rewrite (cdr (cdr (cdr form))))))))
        (filter (fn (form) (launch-project-candidate-name (at form 1))) plan)))

(defn launch-app-policy-rewrite (form)
    (if (cons? form)
        (cond
            ((arm64-source-head? form 'quote) form)
            ((= form '(sa-member? (text+ project-root path) files))
                '(studio-app-asset-present? (text+ project-root path)))
            (else (cons (launch-app-policy-rewrite (car form))
                        (launch-app-policy-rewrite (cdr form)))))
        form))

(defn launch-app-policy ()
    (map (fn (form)
        (cond
            ((eq? (at form 1) 'sa-suffix?)
                '(defn sa-suffix? (source suffix) (text-suffix? source suffix)))
            ((eq? (at form 1) 'sa-parts)
                '(defn sa-parts (path) (host-path-parts path)))
            (else (launch-app-policy-rewrite form))))
        (read (text+ "(" (read-text-file "standalone-app-plan.lxs") "\n)"))))

(defn launch-project-property-rewrite (form)
    (if (cons? form)
        (cond
            ((arm64-source-head? form 'quote) form)
            ((= form '(read mode)) '(if (eq? mode "mixed") 'mixed 'interpreted))
            ((= form '(ps-manifest-text next)) '(studio-project-manifest-text next))
            ((= form '(text+ (cons 'workspace (cons (list 'startup-project name)
                    (filter (fn (f) (not (eq? (car f) 'startup-project))) (cdr (at r 1)))))))
                '(studio-data-repr (cons 'workspace (cons (list 'startup-project name)
                    (filter (fn (f) (not (eq? (car f) 'startup-project))) (cdr (at r 1)))))))
            (else (cons (launch-project-property-rewrite (car form))
                        (launch-project-property-rewrite (cdr form)))))
        form))

(defn launch-project-creation-rewrite (form)
    (if (cons? form)
        (cond
            ((arm64-source-head? form 'quote) form)
            ((= form '(host-set-project name)) '(studio-clear-project-watch name))
            ((= form '(member? build-entry (host-files))) '(host-file-present? build-entry))
            ((= form '(member? (text+ prefix name ".lxp") (host-files)))
                '(if (host-file-present? (text+ prefix name ".lxp")) true
                    (if (host-file-present? (text+ prefix "src/project-entry.lxs")) true
                        (host-file-present? (text+ prefix "tests/check-project.lxs")))))
            ((= form '(text+ (ps-project-doc name))) '(studio-project-manifest-text (ps-project-doc name)))
            ((arm64-phase-form? form 'error 2)
                (list 'throw (list 'condition '(quote :error) (at form 1))))
            ((if (arm64-phase-form? form 'text+ 2)
                 (arm64-phase-form? (at form 1) 'cons 3) false)
                (list 'studio-data-repr (at form 1)))
            (else (cons (launch-project-creation-rewrite (car form))
                        (launch-project-creation-rewrite (cdr form)))))
        form))

(defn launch-switch-project-cache (stock)
    (arm64-require (= stock
        '(defn switch-project (name)
            (if (eq? name "") (set status "Select a named project")
                (if (not (host-project-name? name)) (set status "Invalid project name")
                    (let ((r (ps-read (text+ "projects/" name "/" name ".lxp"))))
                        (if (car r) (activate-project name (ps-field (at r 1) 'entry ""))
                            (set status (at r 1))))))))
        "Stock project activation route changed")
    '(defn switch-project (name)
        (let ((selection (studio-switch-entry name studio-project-switch-cache)))
            (if (car selection)
                (do (set studio-project-switch-cache (at selection 2))
                    (activate-project name (at selection 1)))
                (set status (at selection 1))))))

(defn launch-project-creation (forms assets?)
    (map (fn (name)
            (let ((stock (launch-scalar-definition forms name)))
                (if (if assets? (eq? name 'switch-project) false)
                    (launch-switch-project-cache stock)
                    (let ((planned (launch-project-creation-rewrite stock)))
                        (if (if assets? (if (launch-owned-console-assets?) (eq? name 'activate-project) false) (eq? name 'activate-project))
                            (let ((retired (launch-rewrite-exact planned '(studio-clear-project-watch name)
                                    '(do (funcall %studio-owned-console-retire)
                                         (studio-clear-project-watch name)))))
                                (arm64-require (not (= retired planned))
                                    "Stock project activation no longer retires Console state")
                                retired)
                            planned)))))
        '(ps-manifest ps-project-doc ps-sync-project-list activate-project switch-project new-project)))

(defn launch-module-creation-rewrite (form)
    (if (cons? form)
        (cond
            ((arm64-source-head? form 'quote) form)
            ((= form '(if (member? source (host-files)) unit (host-write source "")))
                '(studio-create-empty-file source))
            ((= form '(member? manifest (host-files))) '(host-file-present? manifest))
            ((= form '(ps-manifest-text (ps-module-doc name)))
                '(studio-project-manifest-text (ps-module-doc name)))
            ((= form '(text+ next)) '(studio-project-manifest-text next))
            ((= form '(text+ (list 'load (text+ "src/lib/" name ".lxs"))))
                '(studio-data-repr (list 'load (text+ "src/lib/" name ".lxs"))))
            (else (cons (launch-module-creation-rewrite (car form))
                        (launch-module-creation-rewrite (cdr form)))))
        form))

(defn launch-module-creation (forms)
    (map (fn (name) (launch-module-creation-rewrite (launch-scalar-definition forms name)))
        '(ps-module-path ps-module-doc ps-create-module new-module)))

(defn launch-project-properties (forms)
    (map launch-project-property-rewrite
        (launch-renderer-declarations forms '(ps-replace-field ps-set-field ps-properties
            ps-profile-set ps-property-deps ps-update-pin ps-startup-set ps-properties-command)
            "native project properties")))

(defn launch-chat-local-rewrite (form)
    (if (cons? form)
        (cond
            ((arm64-source-head? form 'quote) form)
            ((= form '(sequence-all? string? v)) '(sequence-all? (fn (value) (string? value)) v))
            ((= form '(drop (- (length chat-history) 120) chat-history))
                '(studio-chat-drop (- (length chat-history) 120) chat-history))
            ((= form '(text+ (chat-access-document (if (eq? mode "remember") (cons project others) others))))
                '(studio-data-repr (chat-access-document (if (eq? mode "remember") (cons project others) others))))
            (else (cons (launch-chat-local-rewrite (car form))
                        (launch-chat-local-rewrite (cdr form)))))
        form))

(defn launch-chat-local-actions (forms)
    (append
        '((defn studio-chat-drop (count items)
            (if (if (= count 0) true (null? items)) items
                (studio-chat-drop (- count 1) (cdr items)))))
        (map launch-chat-local-rewrite
            (launch-renderer-declarations forms '(chat-access-document chat-remembered
                chat-load-access chat-save-access chat-add chat-flush chat-observe chat-open
                chat-model-entry? chat-accept-models)
                "local chat actions"))))

(defn launch-chat-router-rewrite (form)
    (if (cons? form)
        (cond
            ((arm64-source-head? form 'quote) form)
            ((= form '(read arg)) '(studio-chat-budget-choice arg))
            ((= form '(/ n 2)) '(studio-chat-grid-row n 0))
            ((= form '(% n 2)) '(- n (* 2 (studio-chat-grid-row n 0))))
            ((= form '(text+ chat-agents)) '(studio-data-repr chat-agents))
            ((= form '(text+ (chat-access-document nil))) '(studio-data-repr (chat-access-document nil)))
            ((= form '(reduce text+ (cons "" pieces)))
                '(reduce (fn (left right) (text+ left right)) (cons "" pieces)))
            ((if (arm64-phase-form? form 'text+ 2)
                (let ((data (at form 1)))
                    (if (arm64-source-head? data 'list) (= (at data 1) '(quote lxd)) false)) false)
                (list 'studio-data-repr (at form 1)))
            (else (cons (launch-chat-router-rewrite (car form))
                        (launch-chat-router-rewrite (cdr form)))))
        form))

(defn launch-chat-chunk (pending count taken)
    (if (if (= count 0) true (null? pending))
        (list (reverse taken) pending)
        (launch-chat-chunk (cdr pending) (- count 1) (cons (car pending) taken))))

(defn launch-chat-router-body (pending)
    (let ((parts (launch-chat-chunk pending 16 nil)))
        (if (null? (at parts 1)) (car parts)
            (append (car parts) (list (cons 'do (launch-chat-router-body (at parts 1))))))))

(defn launch-chat-router (forms)
    (append
        '((defn studio-ag-take-step (n xs saved)
            (if (if (= n 0) true (null? xs)) (reverse saved)
                (studio-ag-take-step (- n 1) (cdr xs) (cons (car xs) saved))))
          (defn ag-take (n xs) (studio-ag-take-step n xs nil))
          (defn studio-chat-grid-row (n row)
            (if (< n 2) row (studio-chat-grid-row (- n 2) (+ row 1))))
          (defn studio-chat-budget-choice (arg)
            (cond ((eq? arg "25000") 25000) ((eq? arg "100000") 100000)
                  ((eq? arg "250000") 250000) ((eq? arg "500000") 500000) (else 0))))
        (map launch-chat-router-rewrite
            (launch-renderer-declarations forms '(ag-with-profile ag-with-edge ag-without-edge
                ag-without-profile ag-model ag-whitespace? ag-next-token ag-find-mentions ag-address
                ag-command ag-with-commands ag-with-command ag-without-command ag-tail ag-skip-space ag-trim-start
                ag-split-first ag-chat-route ag-move chat-agent-select-id chat-agent-save
                chat-agent-selector chat-agent-flow chat-agent-menu chat-agent-update-field chat-agent-command-menu
                chat-agent-config-result chat-agent-save-report chat-agent-local-command chat-agent-propose chat-agent-command)
                "native chat agent routing"))
        (let ((stock (launch-chat-router-rewrite (launch-scalar-definition forms 'chat-command))))
            (list (cons 'defn (cons 'chat-command (cons (at stock 2)
                (launch-chat-router-body (cdr (cdr (cdr stock)))))))))))

(defn launch-git-tab-actions (forms)
    (let ((keys '(git-file git-files git-files-visible git-change-view git-diff-mode git-diff-style
                  git-patch git-output git-compare-kind git-compare-left git-compare-right
                  git-compare-options git-file-filter git-operation-notice)))
        (arm64-require (launch-defaults-match? forms (list 'def 'git-diff-state-keys (list 'quote keys)))
            "Stock Git diff tab fields changed")
        (append
            (list
                (list 'defn 'studio-git-tab-state nil
                    (cons 'list (map (fn (key) (list 'list (list 'quote key) key)) keys)))
                (list 'defn 'studio-git-tab-restore-field '(entry)
                    (list 'let '((key (car entry)))
                        (cons 'cond
                            (append (map (fn (key)
                                (list (list 'eq? 'key (list 'quote key)) (list 'set key '(at entry 1)))) keys)
                                '((else unit)))))))
            (list
                (launch-rewrite-exact (launch-scalar-definition forms 'git-tab-save)
                    '(map (fn (key) (list key (eval key))) git-diff-state-keys) '(studio-git-tab-state))
                (launch-rewrite-exact (launch-scalar-definition forms 'git-tab-restore)
                    '(map (fn (entry) (eval (list 'set (car entry) (list 'quote (at entry 1))))) (at (car matches) 2))
                    '(map (fn (entry) (studio-git-tab-restore-field entry)) (at (car matches) 2))))
            (let ((tabs (launch-renderer-declarations forms
                    '(git-tab-reset git-tab-new git-tabs-clear git-tab-close git-tab-back) "native Git tab actions")))
                (list (at tabs 0) (at tabs 1) (at tabs 2) (at tabs 4) (at tabs 3))))))

(defn launch-git-repository-actions (forms)
    (append
        (map (fn (name) (launch-scalar-definition forms name))
            '(git-capped? git-shell-ok? git-roots git-repository-choices git-editor-reset
              git-conflict-reset git-rebase-reset git-bisect-reset-state git-stash-reset-state
              github-reset git-admin-reset))
        (let ((accept (launch-scalar-definition forms 'git-accept-root)))
            (let ((body (cdr (cdr (cdr accept)))) (write '(host-write git-target-path root)))
                (arm64-require (= (length (filter (fn (form) (= form write)) body)) 1)
                    "Stock Git root persistence changed")
                (list (append (list 'defn 'git-accept-root (at accept 2) write)
                    (filter (fn (form) (not (= form write))) body)))))
        (list (launch-scalar-definition forms 'git-repository-result))))

(defn launch-git-compare-actions (forms)
    (append
        '((defn git-decode-path (value) (studio-git-decode-path value)))
        (map (fn (name) (launch-scalar-definition forms name))
            '(git-branch-ref? git-history-choices git-history git-history-menu
              git-change-entry git-change-choices git-changes-menu git-diff-flags git-index-diff
              git-working-diff git-combined-diff git-diff-command git-compare-menu git-compare-start
              git-compare-choice-list git-compare-pick git-compare-valid? git-compare-revision-args
              git-compare-status-entry git-compare-path git-compare-refresh git-compare-select
              git-compare-result git-compare-command git-file-diff git-tab-command git-show-commit))))

(defn launch-git-history-actions (forms)
    (map (fn (name) (launch-scalar-definition forms name))
        '(git-report-commit git-history-page-size git-history-visible-commit?
          git-history-index git-history-neighbors git-history-select git-history-diff
          git-history-compare git-history-page-options git-history-browser-command
          git-history-file-command git-reflog-command git-history-load-page
          git-history-browser git-history-page-event git-history-search git-history-filter-select
          git-history-filter-value-event git-history-file git-report-entries git-report-page-step
          git-report-page-result git-reflog-browser git-report-select git-admin-divergence
          git-admin-name? git-admin-short-ref git-admin-ref-list git-admin-result git-file-write
          git-actions git-advanced-menu)))

(defn launch-git-sequencer-actions (forms)
    (map (fn (name) (launch-scalar-definition forms name))
        '(git-admin-clean-guard git-sequencer-idle-guard git-rebase-current? git-rebase-start
          git-rebase-base-selected git-rebase-marker git-rebase-plan-menu git-rebase-plan-result
          git-rebase-swap git-rebase-edit git-rebase-plan-valid? git-rebase-todo
          git-rebase-sequence-editor git-rebase-guard git-rebase-backup-command git-rebase-review
          git-rebase-selection git-admin-confirmed
          git-bisect-current? git-bisect-state-command git-bisect-open git-bisect-state-result
          git-bisect-active? git-bisect-active-guard git-bisect-action
          git-bisect-good-selected git-bisect-bad-selected)))

(defn launch-git-dependency-actions (forms)
    (map (fn (name) (launch-scalar-definition forms name))
        '(git-admin-url? git-admin-parent-guard git-dependency-begin git-dependency-current?
          git-worktree-menu git-worktree-action git-worktree-path git-worktree-list-result
          git-worktree-result git-worktree-directory? git-worktree-directory git-worktree-branch
          git-worktree-guard git-worktree-selected git-submodule-menu git-submodule-path?
          git-submodule-entry git-submodule-action git-submodule-result git-submodule-config-guard
          git-submodule-network-prefix git-submodule-guard git-submodule-idle-guard
          git-submodule-backup-guard git-submodule-clean-guard git-submodule-command
          git-submodule-selected git-submodule-url git-submodule-add-path)))

(defn launch-git-origin-stash-actions (forms)
    (map (fn (name) (launch-scalar-definition forms name))
        '(github-repo-component? github-origin-repository github-current? github-open github-menu
          github-origin-result git-stash-ref? git-stash-entry git-stash-management git-stash-current?
          git-stash-menu git-stash-list-result git-stash-guard git-stash-selection git-stash-path-selected
          git-stash-save-menu git-stash-save-mode git-stash-save-message git-stash-management-action)))

(defn launch-git-admin-actions (forms)
    (map (fn (name) (launch-scalar-definition forms name))
        '(git-admin-branch-list git-admin-branch-menu git-admin-branch-action git-admin-branch-selected
          git-admin-upstream git-admin-remote-menu git-admin-remote-action git-admin-remote-selected
          git-admin-url git-admin-tag-menu git-admin-tag-action git-admin-tag-selected git-admin-name
          git-admin-integration-menu git-admin-integration git-admin-integrate-branch
          git-admin-commit-sha git-admin-amend git-admin-patch-menu git-admin-patch-action
          git-admin-patch-path git-admin-ignore git-report-operation git-admin-action git-history-event
          git-admin-dependency-events git-action git-watch-result)))

(defn launch-github-api-actions (forms)
    (append
        '((defn github-json-parse (source) (laxon-parse source))
          (defn github-json-field (object key fallback) (laxon-get object key fallback))
          (defn github-json-items (value) (laxon-items value))
          (defn github-json-object (fields) (laxon-stringify (list 'json-object fields)))
          (defn github-limit (value maximum)
              (let ((end (text-prefix-codepoint-offset value maximum)))
                  (if (< end (text-length value)) (text+ (text-slice value 0 end) "…") value))))
        (map (fn (name)
            (let ((form (launch-scalar-definition forms name)))
                (if (eq? name 'github-http-result)
                    (launch-rewrite-exact form '(read header) '(git-editor-number header)) form)))
            '(github-api github-endpoint github-list github-positive-id? github-object-id github-text
              github-entry github-list-result github-select-entry github-detail-result github-confirm
              github-confirmed github-detail-action github-review-body github-merge-method github-issue-comment
              github-menu-action github-create-head github-create-base github-create-title github-create-body
              github-report-line github-report github-http-result github-routed-result github-event))))

(defn launch-layout-designer-actions (forms)
    (let ((limits '(def layout-style-limits
                    '((button-radius 24) (tab-radius 24) (window-radius 24) (gap 6)
                      (border 2) (accent 3) (underline 1)))))
        (arm64-require (launch-defaults-match? forms limits) "Studio appearance limits changed")
        (arm64-require (launch-defaults-match? forms '(def layout-style-edit-key 'button-radius))
            "Studio appearance initial edit key changed")
        (append
            (list (list 'defn 'studio-layout-style-limits nil (at limits 2)))
            (map (fn (name)
                (launch-rewrite-exact (launch-scalar-definition forms name)
                    'layout-style-limits '(studio-layout-style-limits)))
                '(layout-style-entry? layout-styles-valid? ld-visual-sections ld-container?
                  ld-children ld-effective-size ld-title))
            (read (text+ "(" (read-text-file "studio-layout-designer.lxs") "\n)"))
            (map (fn (name)
                (let ((form (launch-scalar-definition forms name)))
                    (if (eq? name 'layout-style-choice)
                        (launch-rewrite-exact form 'layout-style-limits '(studio-layout-style-limits)) form)))
                '(ld-designer-controls ld-designer layout-style-write
                  layout-style-current-entries layout-style-choice layout-mode-choice)))))

(defn launch-layout-designer-edits (forms)
    (let ((keys '(def layout-keys '(root files search settings build debug tests console other)))
          (fragments '(def layout-fragment-keys '(toolbar navigation rail editor-workspace
                           tool-launcher tool-launcher-wide))))
        (arm64-require (if (launch-defaults-match? forms keys)
                          (launch-defaults-match? forms fragments) false)
            "Studio designer path keys changed")
        (append
            (map (fn (name)
                (launch-rewrite-exact
                    (launch-rewrite-exact (launch-scalar-definition forms name)
                        'layout-keys (at keys 2))
                    'layout-fragment-keys (at fragments 2)))
                '(layout-size? ld-path? ld-prefix? ld-node-at ld-find))
            (read (text+ "(" (read-text-file "studio-layout-edits.lxs") "\n)"))
            (map (fn (name) (launch-scalar-definition forms name))
                '(ld-conditional-child? ld-drop-target? ld-edit)))))

(defn launch-alien-travel-command (library)
    (let ((form (launch-scalar-definition library 'alien-travel-command)))
        (arm64-require (= (at form 2) '(name old position tip log next before after redo))
            "Unexpected Alien travel command argument order")
        ; The native entry has eight parameter slots. Group the two immutable
        ; commit identities without rewriting the validated command body.
        (list 'defn 'studio-alien-travel-command '(name old position tip log next commits redo)
            (cons 'let (cons '((before (car commits)) (after (at commits 1)))
                (cdr (cdr (cdr form))))))))

(defn launch-alien-predicates (form)
    (launch-rewrite-exact
        (launch-rewrite-exact form 'symbol? 'studio-alien-symbol?)
        'string? 'studio-alien-string?))

(defn launch-alien-library ()
    (let ((library (read (text+ "(" (read-text-file "alien-git.lxs") "\n)")))
          (scoped (read (text+ "(" (read-text-file "alien-git-scoped-merge.lxs") "\n)")))
          (native (read (text+ "(" (read-text-file "studio-alien-native.lxs") "\n)"))))
        (let ((replaced (map (fn (form) (at form 1)) native)))
            (append
                '((defn alien-shell-quote (value) (git-shell-quote value))
                  (defn alien-equal? (left right) (studio-data-equal? left right))
                  (defn studio-alien-symbol? (value) (symbol? value))
                  (defn studio-alien-string? (value) (string? value)))
                native
                (map launch-alien-predicates
                    (filter (fn (form) (not (arm64-startup-symbol-in? (at form 1)
                        (append replaced '(alien-shell-quote alien-equal? alien-travel-command))))) library))
                (list (launch-alien-travel-command library))
                (map (fn (form)
                    (launch-alien-predicates
                        (if (eq? (at form 1) 'alien-scoped-checked-snapshot)
                            (launch-rewrite-exact form '(read size) '(git-editor-number size)) form)))
                    (filter (fn (form) (not (arm64-startup-symbol-in? (at form 1) replaced))) scoped))))))

(defn launch-alien-studio (forms)
    (map (fn (form)
        (let ((decl (launch-rewrite-exact
                       (launch-rewrite-exact (launch-alien-predicates form) '(take 3 lines)
                           '(list (car lines) (at lines 1) (at lines 2)))
                       '(car (host-forms (alien-source-text (at file 2))))
                       '(car (studio-source-spans (alien-source-text (at file 2)))))))
            (launch-rewrite-exact decl
                '(alien-travel-command alien-session-name (car lines)
                     (if (eq? (at lines 1) "absent") "" (at lines 1)) (at lines 2) (at lines 3)
                     (if (eq? (at lines 4) "absent") "" (at lines 4)) (at lines 5) (at lines 6) redo)
                '(studio-alien-travel-command alien-session-name (car lines)
                     (if (eq? (at lines 1) "absent") "" (at lines 1)) (at lines 2) (at lines 3)
                     (if (eq? (at lines 4) "absent") "" (at lines 4)) (list (at lines 5) (at lines 6)) redo))))
        (filter (fn (form)
            (if (arm64-source-head? form 'defn)
                (let ((name (text+ (at form 1))))
                    (if (text-prefix? name "alien-session-") true (text-prefix? name "alien-studio-")))
                false)) forms)))

(defn launch-git-production-entry (forms)
    (let ((command (launch-scalar-definition forms 'git-command)))
        (list (launch-scalar-definition forms 'git-result)
              (let ((admin (launch-scalar-definition forms 'git-admin-event)))
                  (append (list 'defn 'git-admin-event (at admin 2))
                      (launch-chat-router-body (cdr (cdr (cdr admin))))))
              ; Keep every original dispatch branch, in order, within the
              ; native body size bound. Missing handlers remain build errors.
              (append (list 'defn 'git-command (at command 2))
                      (launch-chat-router-body (cdr (cdr (cdr command))))))))

(defn launch-git-editor-actions (forms)
    (append
        '((defn git-editor-number (value) (studio-git-editor-number value))
          (defn studio-git-editor-section-step (lines stop saved)
            (if (null? lines) (reverse saved)
                (if (eq? (car lines) stop) (reverse saved)
                    (studio-git-editor-section-step (cdr lines) stop (cons (car lines) saved)))))
          (defn git-editor-section-lines (lines stop)
            (studio-git-editor-section-step lines stop nil)))
        (map (fn (name) (launch-scalar-definition forms name))
            '(git-editor-watch-enabled? git-editor-watch-command git-editor-first-prefixed
              git-editor-section git-editor-range git-editor-hunk-mark git-editor-marker-text
              git-editor-blame-entry git-editor-blame-step git-editor-watch-result
              git-editor-menu git-editor-event))))

(defn launch-project-command (forms)
    (let ((command (launch-scalar-definition forms 'ps-command)))
        (let ((stock (launch-rewrite-exact
                (launch-rewrite-exact command (launch-project-branch command "choose-profile")
                    '(if (eq? event "choose-profile") (studio-profile-choose) unit))
                (launch-project-branch command "set-profile")
                '(if (eq? event "set-profile") (studio-profile-set arg) unit))))
            (if (launch-project-linked-build?)
                (let ((menu (read (text+ "(" (read-text-file "linked-build-menu.lxs") "\n)"))))
                    (append (launch-renderer-declarations menu '(ps-linked-build-options ps-linked-build-toggle)
                                "Linked Build submenu")
                        (read (text+ "(" (read-text-file "linked-build-route.lxs") "\n)"))
                        (list (append stock '((studio-linked-build-command event))))))
                (list stock)))))
(defn launch-stock-test-action (forms)
    (append
        '((defn host-test (sources)
            (if (if (eq? project "")
                    (if (list? sources) (= (length sources) 1) false) false)
                (let ((file (car sources)))
                    (if (if (list? file) (if (= (length file) 2)
                            (eq? (car file) "tests/core.lxs") false) false)
                        (if (host-file-present? "src/native.lxs")
                            (let ((run (studio-stock-test (at file 1) (host-read "src/native.lxs"))))
                                (if (null? run)
                                    (list false "Bundled native test image is unavailable or out of date." 0)
                                    run))
                            (list false "Missing source dependency: src/native.lxs" 0))
                        (list false "No linked native image for this test." 0)))
                (list false "No linked native image for this project test." 0))))
        (launch-renderer-declarations forms '(run-one-test) "selected test action")))
(defn launch-editor-actions (forms)
        (launch-renderer-declarations forms
            '(editor-record editor-undo-redo editor-select editor-next editor-menu editor-commands)
            "editor command handlers"))
(defn launch-adaptive-keys-assembly (forms)
    (let ((keys nil))
        (for/list ((form forms))
            (if (if (arm64-source-head? form 'def)
                   (if (cons? (cdr form)) (eq? (at form 1) 'adaptive-keys) false) false)
                (do
                    (arm64-require (null? keys) "Duplicate Studio adaptive keys")
                    (arm64-require (arm64-phase-form? form 'def 3) "Malformed Studio adaptive keys")
                    (let ((quoted (at form 2)))
                        (arm64-require (arm64-phase-form? quoted 'quote 2) "Studio adaptive keys must be literal")
                        (let ((value (at quoted 1)))
                            (arm64-require (if (list? value) (= (length value) 3) false)
                                "Expected three Studio adaptive variants")
                            (set keys value))))
                unit))
        (arm64-require (not (null? keys)) "Missing Studio adaptive keys")
        (let ((seen nil))
            (let ((quoted-keys (for/list ((key keys))
                    (arm64-require (if (symbol? key) (not (arm64-startup-symbol-in? key seen)) false)
                        "Studio adaptive key must be a distinct symbol")
                    (set seen (cons key seen))
                    (list 'quote key))))
                (text+ (arm64-boxed-linked-entry-with-state
                          (list 'defn 'studio-adaptive-keys-value nil (cons 'list quoted-keys)) 2051 nil nil)
                    ".global laxis_aot_studio_adaptive_keys_value\n.hidden laxis_aot_studio_adaptive_keys_value\n"
                    ".type laxis_aot_studio_adaptive_keys_value,%function\n.set laxis_aot_studio_adaptive_keys_value,.Llinked_boxed_2051\n")))))
; Construct a fresh prefix; the untouched suffix is immutable.
; 'at' validates the entire proper list and the index before allocating.
(defn launch-layout-list-declarations ()
    '((defn studio-with-at-restore (prefix out)
        (if (null? prefix) out
            (studio-with-at-restore (cdr prefix) (cons (car prefix) out))))
      (defn studio-with-at-step (items index value prefix)
        (if (= index 0)
            (studio-with-at-restore prefix (cons value (cdr items)))
            (studio-with-at-step (cdr items) (- index 1) value
                (cons (car items) prefix))))
      (defn with-at (items index value)
        (at items index)
        (studio-with-at-step items index value nil))))
(defn launch-layout-style-default-assembly (forms)
    (let ((selected (filter (fn (form)
                (if (arm64-phase-form? form 'def 3)
                    (eq? (at form 1) 'layout-style-default) false)) forms)))
        (arm64-require (= (length selected) 1) "Missing or duplicate Studio style defaults")
        (let ((value (at (car selected) 2)))
            (arm64-require (arm64-phase-form? value 'quote 2)
                "Studio style defaults must be quoted data")
            (let ((entries (at value 1)))
                (arm64-require (if (list? entries) (= (length entries) 7) false)
                    "Invalid Studio style defaults shape")
                (arm64-require (= (map car entries)
                    '(button-radius tab-radius window-radius gap border accent underline))
                    "Unexpected Studio style default keys")
                (for/list ((entry entries))
                    (arm64-require (if (list? entry)
                        (if (= (length entry) 2) (arm64-phase-i64? (at entry 1)) false) false)
                        "Invalid Studio style default entry"))
                (text+ (arm64-boxed-linked-entry-with-state
                            (list 'defn 'studio-layout-style-default-value nil
                                (cons 'list (map (fn (entry)
                                    (list 'list (list 'quote (car entry)) (at entry 1))) entries)))
                            2053 nil nil)
                    ".global laxis_aot_studio_layout_style_default_value\n.hidden laxis_aot_studio_layout_style_default_value\n"
                    ".type laxis_aot_studio_layout_style_default_value,%function\n"
                    ".set laxis_aot_studio_layout_style_default_value,.Llinked_boxed_2053\n")))))
(defn launch-builtins-assembly (forms)
    (let ((selected (filter (fn (form)
                (if (arm64-phase-form? form 'def 3)
                    (eq? (at form 1) 'builtins) false)) forms))
          (entry "laxis_aot_studio_builtins_value") (end ".Lstudio_builtins_done"))
        (arm64-require (= (length selected) 1) "Missing or duplicate Studio builtins")
        (let ((quoted (at (car selected) 2)))
            (arm64-require (arm64-phase-form? quoted 'quote 2) "Studio builtins must be quoted")
            (let ((items (at quoted 1)) (index 0))
                (arm64-require (if (list? items)
                    (if (null? items) false (< (length items) 1025)) false)
                    "Studio builtins must be a nonempty bounded list")
                (let ((chunks (for/list ((item (reverse items)))
                        (arm64-require (if (string? item)
                            (if (eq? item "") false (< (text-length item) 129)) false)
                            "Studio builtins must contain only nonempty names")
                        (set index (+ index 1))
                        ; Build the tail first so the stack holds only one pair
                        ; argument, independently of the size of the source list.
                        (text+ "    str x0, [sp, #-16]!\n"
                            (arm64-boxed-bytes-call (arm64-startup-text-bytes (text->codepoints item))
                                (text+ ".Lstudio_builtin_" index)
                                "laxis_native_startup_literal_text" end)
                            "    mov x1, x0\n    ldr x2, [sp], #16\n    ldr x0, [x29, #16]\n"
                            "    bl laxis_native_startup_pair\n" (arm64-boxed-branch-error end)))))
                    (text+ ".text\n.p2align 2\n.global " entry "\n.hidden " entry
                        "\n.type " entry ",%function\n" entry ":\n"
                        "    stp x29, x30, [sp, #-32]!\n    mov x29, sp\n    str x0, [x29, #16]\n"
                        "    mov x0, #0\n" (apply text+ chunks)
                        end ":\n    mov sp, x29\n    ldp x29, x30, [sp], #32\n    ret\n"
                        ".size " entry ", .-" entry "\n"))))))

(defn launch-chat-budget-expanded-assembly (forms bindings)
    (let ((selected (filter (fn (form)
                (if (arm64-phase-form? form 'def 3)
                    (eq? (at form 1) 'chat-budget-expanded) false)) forms))
          (paths (filter (fn (form)
                (if (arm64-phase-form? form 'def 3)
                    (eq? (at form 1) 'chat-budget-expanded-path) false)) forms)))
        (arm64-require (if (= (length paths) 1) (string? (at (car paths) 2)) false)
            "Missing or invalid Studio chat-budget preference path")
        (arm64-require (= selected '((def chat-budget-expanded
            (if (member? chat-budget-expanded-path (host-files))
                (let ((r (lxd-read (host-read chat-budget-expanded-path))))
                    (if (car r)
                        (if (if (eq? (at r 1) (quote assistant-budget-display))
                                (eq? (at r 2) "assistant-budget-expanded") false)
                            (eq? (at r 3) true) false) false)) false))))
            "Studio saved chat-budget initializer changed")
        (let ((path (at (car paths) 2)))
            (text+ (arm64-boxed-linked-entry-with-state
                (list 'defn 'studio-chat-budget-expanded-value nil
                    (list 'if (list 'host-file-present? path)
                        (list 'studio-chat-budget-expanded (list 'host-read path)) false))
                2054 nil bindings)
                ".global laxis_aot_studio_chat_budget_expanded_value\n.hidden laxis_aot_studio_chat_budget_expanded_value\n"
                ".type laxis_aot_studio_chat_budget_expanded_value,%function\n"
                ".set laxis_aot_studio_chat_budget_expanded_value,.Llinked_boxed_2054\n"))))

(defn launch-saved-chat-path (forms path-key expected)
    (let ((matches (filter (fn (form)
                (if (arm64-phase-form? form 'def 3)
                    (eq? (at form 1) path-key) false)) forms))
          (declarations (filter (fn (form)
                (if (arm64-phase-form? form 'def 3)
                    (eq? (at form 1) (at expected 1)) false)) forms)))
        (arm64-require (if (= (length matches) 1) (string? (at (car matches) 2)) false)
            "Saved chat setting path changed")
        (arm64-require (= declarations (list expected)) "Saved chat setting initializer changed")
        (at (car matches) 2)))
(defn launch-saved-chat-callback (expr index export bindings)
    (text+ (arm64-boxed-linked-entry-with-state
                (list 'defn 'studio-saved-chat-value nil expr) index nil bindings)
        ".global " export "\n.hidden " export "\n.type " export ",%function\n"
        ".set " export ",.Llinked_boxed_" index "\n"))
(defn launch-chat-settings-assembly (forms bindings)
    (let ((budget (launch-saved-chat-path forms 'chat-budget-path
                '(def chat-token-budget (if (member? chat-budget-path (host-files))
    (let ((r (host-layout-read (host-read chat-budget-path))))
        (if (car r) (if (member? (at r 1) '(0 25000 100000 250000 500000)) (at r 1) 0) 0)) 0))))
          (optimization (launch-saved-chat-path forms 'chat-optimization-path
                '(def chat-optimization-profile
    (if (member? chat-optimization-path (host-files))
        (let ((r (lxd-read (host-read chat-optimization-path))))
            (if (car r)
                (if (if (eq? (at r 1) 'assistant-optimization) (eq? (at r 2) "assistant-optimization") false)
                    (let ((value (at r 3))) (if (member? value '("economy" "balanced" "quality")) value "balanced")) "balanced") "balanced")) "balanced")))))
        (text+ (launch-saved-chat-callback
                    (list 'if (list 'host-file-present? budget)
                        (list 'studio-chat-token-budget (list 'host-read budget)) 0)
                    2055 "laxis_aot_studio_chat_token_budget_value" bindings)
                (launch-saved-chat-callback
                    (list 'if (list 'host-file-present? optimization)
                        (list 'let (list (list 'code (list 'studio-chat-optimization (list 'host-read optimization))))
                            '(if (= code 1) "economy" (if (= code 2) "quality" "balanced")))
                        "balanced")
                    2056 "laxis_aot_studio_chat_optimization_value" bindings))))

; Link the deployed renderer declarations in their original dependency
; order. Their state stays in the same committed roots as the dispatcher.
(defn launch-renderer-declarations (forms wanted component)
    (let ((found nil))
        (for/list ((form forms))
            (if (if (arm64-source-head? form 'defn)
                    (arm64-startup-symbol-in? (at form 1) wanted) false)
                (set found (cons form found)) unit))
        (let ((ordered (reverse found)))
            (arm64-require (= (map (fn (form) (at form 1)) ordered) wanted)
                (text+ "Missing, duplicate or reordered Studio " component " renderer"))
            ordered)))
(defn launch-stock-companion-declarations (rows basename wanted)
    (let ((matching (filter (fn (row) (eq? (at row 1) basename)) rows)))
        (arm64-require (= (length matching) 1) (text+ "Missing or duplicate Studio companion: " basename))
        (let ((bytes (at (car matching) 2)))
            (arm64-require (null? (filter (fn (byte) (> byte 127)) bytes))
                (text+ "Non-ASCII native Studio companion projection: " basename))
            (let ((source (codepoints->text bytes)))
            (launch-renderer-declarations (read (text+ "(" source "\n)")) wanted basename)))))
(defn launch-overlay-declarations (forms canonical)
    ; An explicit launch plan may include an exact packaged declaration.
    ; Accept it once, but never let the overlay redefine a packaged helper.
    (filter (fn (form)
        (let ((existing (if (arm64-source-head? form 'defn)
                           (car (filter (fn (f) (eq? (at form 1) (at f 1))) canonical)) nil)))
            (if (null? existing) true
                (do (arm64-require (= form existing)
                        (text+ "Studio helper differs from packaged source: " (at form 1)))
                    false)))) forms))
(defn launch-chat-budget-digits (forms)
    ; Preserve the shipped source and only replace the verified decimal step.
    ; The sole caller admits at most three digits and seeds the fold with zero.
    (let ((stock (car (launch-renderer-declarations forms '(chat-budget-digits) "chat budget digits"))))
        (arm64-require (= stock
            '(defn chat-budget-digits (s i value)
                (if (= i (text-length s)) (if (> value 100) -1 value)
                    (let ((digit (text-find "0123456789" (text-slice s i (+ i 1)))))
                        (if (< digit 0) -1 (chat-budget-digits s (+ i 1) (+ (* value 10) digit)))))))
            "Studio budget digit parser changed")
        '((defn chat-budget-digits (s i value)
            (if (= i (text-length s)) (if (> value 100) -1 value)
                (let ((digit (text-find "0123456789" (text-slice s i (+ i 1)))))
                    (if (< digit 0) -1
                        (let ((twice (+ value value)))
                            (let ((four (+ twice twice)))
                                (chat-budget-digits s (+ i 1) (+ (+ (+ four four) twice) digit)))))))))))

(defn launch-chat-budget-lines (forms)
    ; The compiler catalogue emits a tail loop for this stock list producer.
    ; Keeping the original declaration independently verified prevents the
    ; lowering from quietly overriding later changes to the renderer.
    (let ((stock (car (launch-renderer-declarations forms '(chat-budget-detail-lines) "chat budget details"))))
        (arm64-require (= stock
            '(defn chat-budget-detail-lines (usage)
                (let ((newline (text-find usage "\n")) (separator (text-find usage " | ")))
                    (if (if (< newline 0) (< separator 0) false) (list (label -38 "muted" usage))
                        (let ((use-newline (if (< newline 0) false (if (< separator 0) true (< newline separator)))))
                            (let ((end (if use-newline newline separator)) (skip (if use-newline 1 3)))
                                (cons (label -38 "muted" (text-slice usage 0 end))
                                    (chat-budget-detail-lines (text-slice usage (+ end skip) (text-length usage))))))))))
            "Studio budget detail splitter changed")
        '((defn studio-budget-detail-step (usage reversed)
            (let ((newline (text-find usage "\n")) (separator (text-find usage " | ")))
                (if (if (< newline 0) (< separator 0) false)
                    (reverse (cons (label -38 "muted" usage) reversed))
                    (let ((use-newline (if (< newline 0) false (if (< separator 0) true (< newline separator)))))
                        (let ((end (if use-newline newline separator)) (skip (if use-newline 1 3)))
                            (let ((item (label -38 "muted" (text-slice usage 0 end))))
                                (studio-budget-detail-step
                                    (text-slice usage (+ end skip) (text-length usage))
                                    (cons item reversed))))))))
          (defn chat-budget-detail-lines (usage) (studio-budget-detail-step usage nil)))))

(defn launch-agent-reachability (forms)
    (let ((stock (car (launch-renderer-declarations forms '(ag-reachable?) "agent reachability"))))
        (arm64-require (= stock '(defn ag-reachable? (g source target visited)
            (if (eq? source target) true (if (ag-member? source visited) false
                (not (ag-all? (fn (next) (not (ag-reachable? g next target (cons source visited)))) (ag-targets g source)))))))
            "Studio agent reachability rule changed")
        '((defn studio-agent-search (g pending target visited)
            (if (null? pending) false
                (let ((source (car pending)))
                    (if (eq? source target) true
                        (if (ag-member? source visited)
                            (studio-agent-search g (cdr pending) target visited)
                            (studio-agent-search g (append (ag-targets g source) (cdr pending))
                                target (cons source visited)))))))
          (defn ag-reachable? (g source target visited)
            (studio-agent-search g (list source) target visited)))))

; Replace only the stock duplicate-edge key. Validated agent IDs cannot
; contain spaces, so this key distinguishes exactly the same ordered pairs
; without depending on the generic list-to-source printer.
(defn launch-agent-edge-key (value)
    (if (= value '(ag-unique? (map (fn (e) (text+ e)) (ag-edges g))))
        '(ag-unique? (map (fn (e) (text+ (car e) " " (at e 1))) (ag-edges g)))
        (if (list? value) (map launch-agent-edge-key value) value)))
(defn launch-agent-validator (forms)
    (let ((stock (car (launch-renderer-declarations forms '(ag-valid?) "agent registry validator"))))
        (let ((lowered (launch-agent-edge-key stock)))
            (arm64-require (not (= lowered stock)) "Studio duplicate-edge validation changed")
            (list lowered))))

(defn launch-agent-startup-assembly (forms bindings targets)
    (let ((registry (launch-saved-chat-path forms 'chat-agents-path
              '(def chat-agents (if (member? chat-agents-path (host-files))
                (let ((parsed (lxd-read (host-read chat-agents-path))))
                    (if (car parsed)
                        (let ((graph (at parsed 3)))
                            (if (if (eq? (at parsed 1) 'agent-registry) (ag-valid? graph) false) graph (ag-default)))
                        (ag-default))) (ag-default)))))
          (selection (launch-saved-chat-path forms 'chat-agent-selection-path
              '(def chat-agent (if (member? chat-agent-selection-path (host-files))
                (let ((result (lxd-read (host-read chat-agent-selection-path))))
                    (if (car result)
                        (let ((selection (at result 3)))
                            (if (if (eq? (at result 1) 'agent-selection) (if (list? selection) (if (= (length selection) 1) (not (null? (ag-profile chat-agents (car selection)))) false) false) false) (car selection) "assistant"))
                        "assistant")) "assistant")))))
        (text+ (launch-agent-root-callback
                  (list 'if (list 'host-file-present? registry)
                    (list 'let (list (list 'graph (list 'studio-agent-data-read (list 'host-read registry) true)))
                        '(if (ag-valid? graph) graph (ag-default))) '(ag-default))
                  2057 "laxis_aot_studio_chat_agents_value" bindings targets)
               (launch-agent-root-callback
                  (list 'if (list 'host-file-present? selection)
                    (list 'let (list (list 'chosen (list 'studio-agent-data-read (list 'host-read selection) false)))
                        '(if (if (list? chosen) (= (length chosen) 1) false)
                            (let ((id (car chosen)))
                                (if (null? (ag-profile chat-agents id)) "assistant" id))
                            "assistant"))
                    "assistant")
                  2058 "laxis_aot_studio_chat_agent_value" bindings targets))))
(defn launch-agent-root-callback (expr index export bindings targets)
    (text+ (arm64-boxed-linked-entry-with-state
                (list 'defn 'studio-saved-agent-value nil expr) index targets bindings)
        ".global " export "\n.hidden " export "\n.type " export ",%function\n"
        ".set " export ",.Llinked_boxed_" index "\n"))

(defn launch-explorer-leaves (forms)
    (let ((stock (launch-renderer-declarations forms '(ps-unique ps-indent) "explorer leaf")))
        (arm64-require (= stock
            '((defn ps-unique (xs) (if (null? xs) nil (cons (car xs)
                (ps-unique (filter (fn (x) (not (eq? x (car xs)))) (cdr xs))))))
              (defn ps-indent (n) (if (= n 0) "" (text+ "  " (ps-indent (- n 1)))))))
            "Stock project explorer leaves changed")
        '((defn studio-explorer-unique-step (xs seen)
            (if (null? xs) (reverse seen)
                (let ((head (car xs)))
                    (studio-explorer-unique-step (cdr xs)
                        (if (member? head seen) seen (cons head seen))))))
          (defn ps-unique (xs) (studio-explorer-unique-step xs nil))
          (defn studio-explorer-indent-step (n result)
            (if (= n 0) result (studio-explorer-indent-step (- n 1) (text+ "  " result))))
          (defn ps-indent (n) (studio-explorer-indent-step n "")))))

(defn launch-explorer-root-assembly (forms bindings name index export)
    (let ((matches (filter (fn (form)
                (if (arm64-phase-form? form 'def 3) (eq? (at form 1) name) false)) forms)))
        (arm64-require (= (length matches) 1) (text+ "Missing or duplicate explorer root: " name))
        (let ((expr (at (car matches) 2)))
            (arm64-require (if (arm64-phase-form? expr 'quote 2)
                (if (eq? name 'profile) (eq? (at expr 1) 'Debug)
                    (if (list? (at expr 1))
                        (if (< 0 (length (at expr 1)))
                            (null? (filter (fn (item)
                                (if (eq? name 'adaptive-destinations)
                                    (not (if (list? item) (if (= (length item) 3)
                                        (null? (filter (fn (field) (not (string? field))) item)) false) false))
                                    (not (string? item)))) (at expr 1))) false)
                        false))
                false) (text+ "Invalid initial explorer state: " name))
            ; Root installation already owns a transaction. The per-request
            ; quote cache cannot retain handles that could be rolled back.
            (let ((label (text+ ".Lstudio_root_" index))
                  (end (text+ ".Lstudio_root_" index "_done")))
                (text+ ".text\n.p2align 2\n.global " export "\n.hidden " export
                    "\n.type " export ",%function\n" export ":\n"
                    "    stp x29, x30, [sp, #-32]!\n    mov x29, sp\n    str x0, [x29, #16]\n"
                    (arm64-boxed-quoted-data (at expr 1) label end 0)
                    end ":\n    mov sp, x29\n    ldp x29, x30, [sp], #32\n    ret\n"
                    ".size " export ", .-" export "\n")))))

(defn launch-search-results (forms)
    (let ((stock (car (launch-renderer-declarations forms '(search-results) "file search"))))
        (arm64-require (= stock
            '(defn search-results ()
                (if (eq? query "") (label -40 "muted" "Enter text to search")
                    (scroll 1 (for/list ((p (project-files)) (where (text-contains? (host-read p) query)))
                        (button -48 "panel" p "open" p))))))
            "Stock file search changed")
        '((defn studio-search-rows (paths needle rows)
            (if (null? paths) (reverse rows)
                (let ((path (car paths)))
                    (studio-search-rows (cdr paths) needle
                        (if (text-contains? (host-read path) needle)
                            (cons (button -48 "panel" path "open" path) rows) rows)))))
          (defn search-results ()
            (if (eq? query "") (label -40 "muted" "Enter text to search")
                (scroll 1 (studio-search-rows (project-files) query nil)))))))

(defn launch-wiki-lower (forms)
    (let ((stock (launch-renderer-declarations forms '(%wiki-lower-code %wiki-lower) "Wiki case rules")))
        (arm64-require (= stock
            '((defn %wiki-lower-code (code)
                (if (if (not (< code 65)) (not (> code 90)) false) (+ code 32) code))
              (defn %wiki-lower (text)
                (codepoints->text (map %wiki-lower-code (text->codepoints text))))))
            "Stock Wiki case normalization changed")
        '((defn %wiki-lower (text) (studio-wiki-lower text)))))

(defn launch-wiki-term-validation (forms)
    (let ((stock (car (launch-renderer-declarations forms '(%wiki-check-term) "Wiki term validation"))))
        (arm64-require (= stock
            '(defn %wiki-check-term (record entries)
  (%wiki-require (if (cons? record) (string? (car record)) false) "Invalid Wiki term key")
  (let ((term (car record)) (keys (cdr record)))
    (%wiki-require (if (> (text-length term) 0) (not (> (text-length term) 512)) false)
      "Invalid Wiki term length")
    (let ((words (%wiki-words term)))
      (%wiki-require
        (if (null? words)
          (reduce (fn (ok code)
            (if ok (if (< code 33) false (if (> code 126) false (not (%wiki-word-code? code)))) false))
            (text->codepoints term) true)
          (eq? term (%wiki-join words " ")))
        "Wiki term is not normalized"))
    (%wiki-check-keys keys entries 4096 "Invalid Wiki term target")
    (%wiki-require (not (null? keys)) "Wiki term requires a target")
    record)))
            "Stock Wiki term validation changed")
        '(
(defn %wiki-check-term (record entries)
  (%wiki-require (if (cons? record) (string? (car record)) false) "Invalid Wiki term key")
  (let ((term (car record)) (keys (cdr record)))
    (%wiki-require (if (> (text-length term) 0) (not (> (text-length term) 512)) false)
      "Invalid Wiki term length")
    (%wiki-require (studio-wiki-term? term) "Wiki term is not normalized")
    (%wiki-check-keys keys entries 4096 "Invalid Wiki term target")
    (%wiki-require (not (null? keys)) "Wiki term requires a target")
    record)))))

(defn launch-wiki-key-validation (forms)
    (let ((stock (car (launch-renderer-declarations forms '(%wiki-check-keys) "Wiki reference checks"))))
        (arm64-require (= stock
            '(defn %wiki-check-keys (keys entries limit message)
  (%wiki-require (if (list? keys) (not (> (length keys) limit)) false) message)
  (map (fn (key)
    (%wiki-require (if (symbol? key) (dictionary-contains? entries key) false) message))
    keys)
  ; Construction also rejects repeated keys instead of changing posting order silently.
  (%wiki-key-set keys)
  unit))
            "Stock Wiki reference checks changed")
        '((defn %wiki-check-keys (keys entries limit message)
            (let ((result (studio-wiki-key-check keys entries limit)))
                (if (= result 2) (throw (condition ':runtime-error "duplicate dictionary key"))
                    (%wiki-require (= result 1) message)))))))

(defn launch-wiki-index (forms)
    (let ((stock (car (launch-renderer-declarations forms '(%wiki-load!) "Wiki index loading"))))
        (arm64-require (= stock
            '(defn %wiki-load! (entry-source term-source)
  (let ((records (map %wiki-check-entry (%wiki-payload entry-source 'wiki-entries "wiki-entries")))
        (terms (%wiki-payload term-source 'wiki-terms "wiki-terms")))
    (let ((entries (dictionary-from-pairs records))
          (names (dictionary-from-pairs
            (map (fn (record) (cons (%wiki-lower (text+ (car record))) (car record))) records))))
      (map (fn (record) (%wiki-check-keys (at (cdr record) 2) entries 16 "Invalid Wiki related entry"))
        records)
      (let ((postings (dictionary-from-pairs (map (fn (record) (%wiki-check-term record entries)) terms))))
        ; Publish a complete snapshot only after both files and all references validate.
        (set %wiki-tables (list entries names postings))
        unit)))))
            "Stock Wiki catalogue loader changed")
        '((defn studio-wiki-check-related (records entries)
            (if (null? records) unit
                (do (%wiki-check-keys (at (cdr (car records)) 2) entries 16 "Invalid Wiki related entry")
                    (studio-wiki-check-related (cdr records) entries))))
(defn studio-wiki-build-tables (entry-source term-source)
  (let ((records (map (fn (record) (%wiki-check-entry record)) (%wiki-payload entry-source 'wiki-entries "wiki-entries")))
        (terms (%wiki-payload term-source 'wiki-terms "wiki-terms")))
    (let ((entries (dictionary-from-pairs records))
          (names (dictionary-from-pairs
            (map (fn (record) (cons (%wiki-lower (text+ (car record))) (car record))) records))))
      (studio-wiki-check-related records entries)
      (let ((postings (dictionary-from-pairs (map (fn (record) (%wiki-check-term record entries)) terms))))
        (list entries names postings)))))
(defn %wiki-load! (entry-source term-source)
    ; Legacy boxed caller still owns its table. The isolated owner calls the
    ; pure constructor directly and never loads Studio's binding.
    (set %wiki-tables (studio-wiki-build-tables entry-source term-source))
    unit))))

(defn launch-wiki-validation (forms)
    (let ((require (car (launch-renderer-declarations forms '(%wiki-require) "Wiki validation"))))
        (arm64-require (= require
            '(defn %wiki-require (condition message) (if condition unit (error message))))
            "Stock Wiki validation failure changed")
        (append
            '((defn %wiki-require (check message)
                (if check unit (throw (condition ':runtime-error message)))))
            (launch-renderer-declarations forms '(%wiki-field? %wiki-payload %wiki-key-set)
                "Wiki catalogue envelope")
            (launch-wiki-key-validation forms)
            (launch-renderer-declarations forms '(%wiki-check-entry) "Wiki entry validation")
            (launch-wiki-term-validation forms)
            (launch-wiki-index forms))))

(defn launch-wiki-lookup (forms)
    (let ((stock (launch-renderer-declarations forms
            '(%wiki-word-code? %wiki-finish-word %wiki-scan-words %wiki-words) "Wiki tokenizer")))
        (arm64-require (= stock
            '(
(defn %wiki-word-code? (code)
  (cond
    ((not (< code 128)) true)
    ((if (not (< code 48)) (not (> code 57)) false) true)
    ((if (not (< code 97)) (not (> code 122)) false) true)
    (true (text-contains? "-_?!+*/<>=:%" (codepoints->text (list code))))))

(defn %wiki-finish-word (reversed-word words)
  (if (null? reversed-word) words
    (cons (codepoints->text (reverse reversed-word)) words)))

(defn %wiki-scan-words (codes word words)
  (if (null? codes) (reverse (%wiki-finish-word word words))
    (let ((code (%wiki-lower-code (car codes))))
      (if (%wiki-word-code? code)
        (%wiki-scan-words (cdr codes) (cons code word) words)
        (%wiki-scan-words (cdr codes) nil (%wiki-finish-word word words))))))

(defn %wiki-words (text)
  (%wiki-scan-words (text->codepoints text) nil nil))))
            "Stock Wiki tokenizer changed")
        (append
            '((defn %wiki-words (text) (studio-wiki-words text)))
            (let ((join (car (launch-renderer-declarations forms '(%wiki-join) "Wiki result text"))))
                (arm64-require (= join
                    '(defn %wiki-join (items separator)
                        (if (null? items) ""
                            (text+ (car items) (apply text+
                                (map (fn (item) (text+ separator item)) (cdr items)))))))
                    "Stock Wiki text joining changed")
                '((defn %wiki-join (items separator)
                    (if (null? items) ""
                        (studio-wiki-concat-list
                            (cons (car items)
                                (map (fn (item) (text+ separator item)) (cdr items))))))))
            (launch-renderer-declarations forms '(%wiki-intersect %wiki-root-keys) "Wiki root lookup"))))

(defn launch-wiki-traversal (forms)
    ; Wiki only observes membership, never set order, and stops at 32 entries.
    (let ((stock (launch-renderer-declarations forms '(%wiki-visit %wiki-unique) "Wiki traversal")))
        (arm64-require (= stock
            '(
(defn %wiki-visit (pending entries seen result)
  (if (if (null? pending) true (not (< (length result) 32))) (reverse result)
    (let ((key (car pending)))
      (if (sorted-set-contains? seen key)
        (%wiki-visit (cdr pending) entries seen result)
        (%wiki-visit (append (cdr pending) (at (dictionary-get entries key) 2)) entries
          (sorted-set-add seen key) (cons key result))))))

(defn %wiki-unique (keys seen result)
  (if (if (null? keys) true (not (< (length result) 32))) (reverse result)
    (let ((key (car keys)))
      (if (sorted-set-contains? seen key) (%wiki-unique (cdr keys) seen result)
        (%wiki-unique (cdr keys) (sorted-set-add seen key) (cons key result))))))))
            "Stock Wiki traversal changed")
        '(
(defn %wiki-visit (pending entries seen result)
  (if (if (null? pending) true (not (< (length result) 32))) (reverse result)
    (let ((key (car pending)))
      (if (member? key seen)
        (%wiki-visit (cdr pending) entries seen result)
        (%wiki-visit (append (cdr pending) (at (dictionary-get entries key) 2)) entries
          (cons key seen) (cons key result))))))

(defn %wiki-unique (keys seen result)
  (if (if (null? keys) true (not (< (length result) 32))) (reverse result)
    (let ((key (car keys)))
      (if (member? key seen) (%wiki-unique (cdr keys) seen result)
        (%wiki-unique (cdr keys) (cons key seen) (cons key result)))))))))

(defn launch-wiki-visit-data (expr)
    (if (cons? expr)
        (if (eq? (car expr) 'sorted-set)
            (do (arm64-require (null? (cdr expr)) "Wiki traversal set must start empty") nil)
            (if (eq? (car expr) 'quote) expr
                (if (if (arm64-phase-form? expr 'apply 3) (eq? (at expr 1) 'append) false)
                    ; At most 32 entries with bounded link lists. An explicit
                    ; empty seed preserves the original empty apply result.
                    (list 'reduce '(fn (before after) (append before after))
                        (launch-wiki-visit-data (at expr 2)) nil)
                    (cons (launch-wiki-visit-data (car expr)) (launch-wiki-visit-data (cdr expr))))))
        expr))

(defn launch-wiki-result (forms owned?)
    (let ((stock (car (launch-renderer-declarations forms '(%wiki-result) "Wiki catalogue lookup"))))
        (arm64-require (= (at stock 3)
            '(if (null? %wiki-tables)
                (%wiki-load! (read-text-file "lib/wiki-entries.lxd") (read-text-file "lib/wiki-terms.lxd"))
                unit)) "Stock Wiki cold-load paths changed")
        (list
            (append '(defn studio-wiki-lookup-tables (query %wiki-tables))
                    (launch-wiki-visit-data (cdr (cdr (cdr (cdr stock))))))
            (if owned?
                '(defn %wiki-result (query)
                    (if (symbol? query) unit
                        (do (%wiki-require (string? query) "Wiki expects a symbol or a search string")
                            (%wiki-require (not (> (text-length query) 512)) "Wiki query exceeds 512 bytes")))
                    (studio-wiki-lookup-owned query))
                '(defn %wiki-result (query)
                    (if (null? %wiki-tables)
                        (%wiki-load! (studio-wiki-entries-source) (studio-wiki-terms-source))
                        unit)
                    (studio-wiki-lookup-tables query %wiki-tables))))))

(defn wiki-asset (part)
    (let ((forms (read (text+ "(" (read-text-file "studio.lxs") "\n)"))))
      (let ((rows (filter (fn (form) (arm64-source-head? form '%wiki-load!)) forms)))
        (arm64-require (= (length rows) 1) "Missing or duplicate packaged Wiki data")
        (let ((row (car rows)))
            (arm64-require (arm64-phase-form? row '%wiki-load! 3) "Invalid packaged Wiki loader")
            (let ((entries (at row 1)) (terms (at row 2)))
                (arm64-require (if (string? entries) (if (string? terms)
                    (if (< 0 (text-length entries)) (if (< (text-length entries) 262145)
                        (if (< 0 (text-length terms)) (< (text-length terms) 262145) false) false) false) false) false)
                    "Packaged Wiki data exceeds the native catalogue limit")
                (arm64-require (if (eq? part "entries") true (eq? part "terms")) "Unknown Wiki asset")
                (list true (if (eq? part "entries") entries terms)))))))

(defn launch-wiki-navigation (forms)
    (let ((stock (car (launch-renderer-declarations forms
            '(%g-wiki-open-resolved) "Wiki history"))))
        (arm64-require (= stock
            '(defn %g-wiki-open-resolved (query result)
    (if (%g-wiki-open?)
            (if (eq? (car %g-wiki-current) query) unit
                (set %g-wiki-history (take 32 (cons %g-wiki-current %g-wiki-history))))
            unit)
        (set %g-wiki-current (list query result))
        (set %g-wiki-show-markup false)
    (%g-wiki-field result 'text)))
            "Stock Wiki history update changed")
        (append
            '((defn studio-wiki-history-prefix (count items taken)
                (if (if (< 0 count) (not (null? items)) false)
                    (studio-wiki-history-prefix (- count 1) (cdr items) (cons (car items) taken))
                    (reverse taken)))
              (defn studio-wiki-history-take (count items)
                (studio-wiki-history-prefix count items nil)))
            (launch-renderer-declarations forms '(g-wiki) "Wiki open")
            '(
(defn %g-wiki-open-resolved (query result)
    (if (%g-wiki-open?)
            (if (eq? (car %g-wiki-current) query) unit
                (set %g-wiki-history (studio-wiki-history-take 32 (cons %g-wiki-current %g-wiki-history))))
            unit)
        (set %g-wiki-current (list query result))
        (set %g-wiki-show-markup false)
    (%g-wiki-field result 'text)))
            (launch-renderer-declarations forms '(%g-wiki-close %g-wiki-back %g-wiki-topic %g-wiki-dispatch)
                "Wiki navigation"))))

(defn launch-wiki-declarations (forms owned?)
    (append
        (launch-renderer-declarations forms
            '(%g-wiki-field %g-wiki-open? %g-wiki-topic-strip %g-wiki-markup-text %g-wiki-view)
            "production Wiki")
        (launch-wiki-lower forms)
        (launch-wiki-validation forms)
        (launch-wiki-lookup forms)
        (launch-renderer-declarations forms '(%wiki-bounded-keys) "Wiki result limit")
        (launch-wiki-traversal forms)
        (launch-wiki-result forms owned?)
        (launch-wiki-navigation forms)
    ))

(defn launch-layout-preference-load (forms)
    (let ((stock (car (launch-renderer-declarations forms '(layout-load-preferences) "saved layout preferences"))))
        (arm64-require (= stock
            '(defn layout-load-preferences ()
  (if (member? layout-preferences-path (host-files))
    (let ((r (lxd-read (host-read layout-preferences-path))))
      (if (car r)
        (if (if (eq? (at r 1) 'layout-preferences) (eq? (at r 2) "layout-preferences") false)
          (let ((data (at r 3)))
            (if (list? data) (if (= (length data) 2)
              (do (if (member? (car data) '(auto compact wide expanded legacy)) (set layout-mode-override (car data)) unit)
                (set layout-accessory-enabled (not (eq? (at data 1) false)))) unit) unit)) unit) unit)) unit)
  (if (member? layout-panel-sizes-path (host-files))
    (let ((r (lxd-read (host-read layout-panel-sizes-path))))
      (if (car r)
        (if (if (eq? (at r 1) 'panel-sizes) (eq? (at r 2) "panel-sizes") false)
          (let ((data (at r 3))) (if (list? data) (set layout-panel-sizes (filter layout-panel-record? data)) unit)) unit) unit)) unit)))
            "Stock layout preference load changed")
        '((defn layout-load-preferences ()
            (if (host-file-present? layout-preferences-path)
                (let ((values (studio-layout-preference-values (host-read layout-preferences-path))))
                    (if (null? values) unit
                        (do (if (null? (car values)) unit (set layout-mode-override (car values)))
                            (set layout-accessory-enabled (at values 1)))))
                unit)
            (if (host-file-present? layout-panel-sizes-path)
                (let ((values (studio-layout-panel-values (host-read layout-panel-sizes-path))))
                    (if (null? values) unit (set layout-panel-sizes (cdr values))))
                unit)))))

(defn launch-production-renderer-group ()
    '(layout-render-section layout-legacy-part layout-fragment-role adaptive-toolbar
      adaptive-navigation adaptive-tools adaptive-sidebar execution-body adaptive-tool
      adaptive-chat adaptive-editor adaptive-workspace layout-part layout-render))

(defn launch-memory-units (form index)
    (if (< index 5)
        (let ((field (list 'at 'm index)))
            (launch-memory-units
                (launch-rewrite-exact form (list '/ field 1048576) (list 'studio-memory-mib field))
                (+ index 1)))
        form))
(defn launch-memory-report (forms)
    (let ((form (car (launch-renderer-declarations forms '(ide-memory-report) "Android memory report"))))
        (let ((linked (launch-rewrite-exact form '(device-call "memory-info") '(studio-device-memory-info))))
            (arm64-require (not (= linked form)) "Stock memory report device call changed")
            (append
                '((defn studio-device-memory-info ()
                    (let ((values (studio-memory-values)))
                        (if (null? values)
                            (throw (condition ':error "Android memory service is unavailable")) values))))
                (list (launch-memory-units linked 0))))))
(defn launch-chat-pin-branch (command)
    (let ((matches (filter (fn (form)
                (if (arm64-phase-form? form 'if 4)
                    (= (at form 1) '(eq? event "adaptive-pin-chat")) false))
                (cdr (cdr (cdr command))))))
        (arm64-require (= (length matches) 1) "Missing or duplicate Studio pin-chat action")
        (car matches)))

(defn launch-chat-pin-action (forms)
    (let ((command (car (launch-renderer-declarations forms '(ui-command) "UI command router"))))
        (let ((branch (launch-chat-pin-branch command)))
            (list (list 'defn 'studio-chat-pin nil (at branch 2))))))

(defn launch-ui-router (forms)
    (let ((form (car (launch-renderer-declarations forms '(ui-command) "UI command router"))))
        (let ((body (cdr (cdr (cdr form)))))
            (arm64-require (if (= (at form 2) '(event argument))
                (if (< 0 (length body)) (< (length body) 65) false) false)
                "Unexpected UI command router shape")
            (let ((pin (launch-chat-pin-branch form)))
                (list (list 'defn 'ui-command (at form 2)
                    (launch-rewrite-exact (cons 'do body) pin
                        (list 'if (at pin 1) '(studio-chat-pin) (at pin 3)))))))))
(defn launch-device-dispatch (form)
    (let ((stock '(if (eq? event "device-list")
        (set build-action (list "layout-notice"
          (reduce (fn (text entry) (text+ text (car entry) " — " (at entry 1) "\n" (at entry 2) "\n\n"))
                  (device-capabilities) ""))) unit)))
        (let ((native (launch-rewrite-exact form stock '(studio-device-event event argument))))
            (arm64-require (not (= form native)) "Studio device capability branch changed")
            native)))

(defn launch-production-cold-dispatch (stock)
    ; The launcher has verified and entered the native Studio image already.
    ; The legacy startup tries to activate editable workspace source, which
    ; must never substitute for the linked entry at cold launch.
    (let ((native (launch-rewrite-exact stock
                '(ide-live-start (dispatch-base event argument edited))
                '(dispatch-base event argument edited))))
        (arm64-require (not (= native stock)) "Stock live startup transition changed")
        native))

(defn launch-active-membership (dispatch)
    (let ((optimized (launch-rewrite-exact dispatch
                        '(member? active (host-files)) '(studio-active-listed? active))))
        (arm64-require (not (= optimized dispatch)) "Studio active source checks changed")
        optimized))

(defn launch-debug-direct-routing (ui)
    (let ((with-event (launch-rewrite-exact ui
                '(if (eq? event "debug-start") (debug-start) unit)
                '(do (studio-debug-direct-event event argument)
                     (if (eq? event "debug-start") (debug-start) unit)))))
        (arm64-require (not (= with-event ui)) "Stock Debug start changed")
        (let ((step (launch-rewrite-exact with-event
                '(if (eq? event "debug-step") (debug-step) unit)
                '(if (eq? event "debug-step")
                     (if (null? (studio-debug-current-direct)) (debug-step)
                         (studio-debug-direct-step)) unit))))
            (arm64-require (not (= step with-event)) "Stock Debug step changed")
            (let ((continued (launch-rewrite-exact step
                    '(if (eq? event "debug-continue") (debug-continue debug-paused) unit)
                    '(if (eq? event "debug-continue")
                         (if (null? (studio-debug-current-direct)) (debug-continue debug-paused)
                             (studio-debug-direct-resume)) unit))))
                (arm64-require (not (= continued step)) "Stock Debug continue changed")
                continued))))

(defn launch-debug-gutter-sync (ui)
    (let ((synced (launch-rewrite-exact ui
                    '(adaptive-track event argument)
                    '(do (adaptive-track event argument) (studio-debug-sync-gutter event)))))
        (arm64-require (not (= synced ui)) "Stock Editor post-action gutter seam changed")
        synced))

(defn launch-production-dispatchers (forms)
    (let ((entries (launch-renderer-declarations forms '(dispatch-ui dispatch-base dispatch-unsafe dispatch)
                        "production dispatcher")))
        ; The stock init branch has already checked that args is a proper list
        ; of exactly three values. This deliberately does not lower lazy take.
        (let ((ui (launch-device-dispatch (launch-rewrite-exact (launch-active-membership (car entries))
                    '(%adaptive-set-dimensions (take 2 args))
                    '(%adaptive-set-dimensions (list (car args) (at args 1)))))))
            (arm64-require (not (= ui (car entries))) "Stock init dimension projection changed")
            (let ((task-route (launch-rewrite-exact (at entries 1)
                        '(apply agent-task (read argument)) '(studio-agent-task-request argument))))
                (arm64-require (not (= task-route (at entries 1))) "Stock task request bridge changed")
                (let ((base (launch-rewrite-exact task-route
                            '(apply agent-export-plan (read argument)) '(studio-agent-export-request argument))))
                    (arm64-require (not (= base task-route)) "Stock export request bridge changed")
                    (let ((route (list 'if '(eq? event "standalone-native-plan")
                                       '(studio-project-export-plan argument)
                                       (list 'if '(eq? event "standalone-native-inputs")
                                           '(studio-project-export-inputs argument) (at base 3)))))
                        ; Run already has a closed native lane. Do not select that lane
                        ; for Console Eval or Mixed Run, which have different semantics.
                        (let ((native-run (launch-rewrite-exact ui '(record-run buffer true) '(run-selected-mode))))
                            (arm64-require (not (= native-run ui)) "Stock Studio Run action changed")
                            (let ((expand (launch-rewrite-exact native-run
                                            '(host-debug-expand (at debug-forms debug-index))
                                            '(studio-debug-expand-form (at debug-forms debug-index)))))
                                (arm64-require (not (= expand native-run)) "Stock Debug expansion changed")
                                (let ((stopped (launch-rewrite-exact expand
                                            '(if (eq? event "debug-stop") (set debug-active false) unit)
                                            '(if (eq? event "debug-stop") (studio-debug-stop-frame) unit))))
                                    (arm64-require (not (= stopped expand)) "Stock Debug stop changed")
                                    (list (launch-debug-gutter-sync (launch-debug-direct-routing stopped))
                                        (list 'defn (at base 1) (at base 2)
                                            (list 'if '(eq? event "debug-source-breakpoint")
                                                '(studio-debug-source-breakpoint-request argument edited) route))
                                        (launch-production-cold-dispatch (at entries 2))
                                        (at entries 3)))))))))))
(defn launch-macro-forms ()
    (read (text+ "(" (read-text-file "macro-interpreter.lxs") "\n"
              (read-text-file "macro-phase.lxs") "\n)")))

(defn launch-macro-names ()
    (read (read-text-file "macro-worker.lxd")))

(defn launch-macro-roots (forms)
    (filter (fn (form) (arm64-phase-form? form 'def 3)) forms))

(defn launch-macro-root-seeds (forms)
    (map (fn (form) (list 'def (at form 1) nil)) (launch-macro-roots forms)))

(defn launch-macro-root-setup (forms)
    (let ((first nil) (second nil) (count 0))
        (for/list ((form (launch-macro-roots forms)))
            (let ((name (at form 1)) (value (at form 2)))
                (arm64-require (arm64-boxed-interpreter-root? name (list (list (text+ name) 11)))
                    "Invalid compiler-worker root")
                (arm64-require (if (arm64-phase-form? value 'class 4) true
                                    (arm64-source-head? value 'new))
                    "Unexpected compiler-worker root initializer")
                (if (< count 20) (set first (cons (list 'set name value) first))
                    (set second (cons (list 'set name value) second)))
                (set count (+ count 1))))
        (arm64-require (if (< 20 count) (< count 53) false) "Unexpected compiler-worker root count")
        (list (append '(defn studio-macro-roots-first ()) (reverse first))
              (append '(defn studio-macro-roots-second ()) (reverse second)))))

(defn launch-boxed-selection-names ()
    (read (read-text-file "boxed-selection.lxd")))

; Wide helpers are used directly by the offline compiler. For Studio's
; boxed call ABI, keep seven arguments and put the rest in one list.
; Only build-owned compiler definitions are transformed, never guest forms.
(defn launch-boxed-selection-prefix (values count)
    (if (= count 0) nil
        (cons (car values) (launch-boxed-selection-prefix (cdr values) (- count 1)))))

(defn launch-boxed-selection-suffix (values count)
    (if (= count 0) values
        (launch-boxed-selection-suffix (cdr values) (- count 1))))

(defn launch-boxed-selection-pack-loop (form wide)
    ; Compiler helpers iterate proper lists. Lower their one-binding
    ; comprehensions to native loops to avoid capturing the whole emitter
    ; context in a closure. Guest for/list remains unchanged.
    (let ((bindings (at form 1)) (body (cdr (cdr form))))
        (arm64-require (if (list? bindings)
                            (if (= (length bindings) 1)
                                (if (list? (car bindings)) (= (length (car bindings)) 2) false)
                                false)
                            false)
            "Boxed preview helper comprehension needs one binding")
        (let ((name (car (car bindings))) (source (at (car bindings) 1)))
            (list 'let
                (list (list 'studio-preview-loop-sequence
                            (launch-boxed-selection-pack-calls source wide))
                      '(studio-preview-loop-result nil))
                '(arm64-require (list? studio-preview-loop-sequence)
                     "Boxed preview helper expects a proper list")
                (list 'loop '(not (null? studio-preview-loop-sequence))
                    (list 'let (list (list name '(car studio-preview-loop-sequence)))
                        (list 'set 'studio-preview-loop-result
                            (list 'cons
                                (cons 'do (launch-boxed-selection-pack-calls body wide))
                                'studio-preview-loop-result)))
                    '(set studio-preview-loop-sequence (cdr studio-preview-loop-sequence)))
                '(reverse studio-preview-loop-result)))))

(defn launch-boxed-selection-text-chunks (parts)
    (if (< (length parts) 13) (list (cons 'text+ parts))
        (cons (cons 'text+ (launch-boxed-selection-prefix parts 12))
              (launch-boxed-selection-text-chunks (launch-boxed-selection-suffix parts 12)))))

(defn launch-boxed-selection-cond-blocks (clauses)
    (if (< (length clauses) 65) (cons 'cond clauses)
        (cons 'cond
            (append (launch-boxed-selection-prefix clauses 64)
                (list (list 'else
                    (launch-boxed-selection-cond-blocks
                        (launch-boxed-selection-suffix clauses 64))))))))

(defn launch-boxed-selection-pack-calls (form wide)
    (if (cons? form)
        (cond
            ((arm64-source-head? form 'quote) form)
            ((arm64-source-head? form 'for/list) (launch-boxed-selection-pack-loop form wide))
            ((arm64-phase-form? form 'codepoints->text 2)
                ; The normal direct form folds literal lists. This trusted
                ; compiler code needs the existing checked runtime callable.
                (list 'funcall 'codepoints->text
                    (launch-boxed-selection-pack-calls (at form 1) wide)))
            ((if (arm64-source-head? form 'cond) (> (length form) 65) false)
                (launch-boxed-selection-cond-blocks
                    (launch-boxed-selection-pack-calls (cdr form) wide)))
            ((if (arm64-source-head? form 'text+) (> (length form) 13) false)
                (cons 'text+
                    (launch-boxed-selection-text-chunks
                        (launch-boxed-selection-pack-calls (cdr form) wide))))
            (else
                (let ((head (car form)))
                    (let ((callee (if (symbol? head) (arm64-boxed-target head wide) nil)))
                        (if (null? callee)
                            (cons (launch-boxed-selection-pack-calls head wide)
                                  (launch-boxed-selection-pack-calls (cdr form) wide))
                            (do
                                (arm64-require (if (list? form) (= (length (cdr form)) (at callee 1)) false)
                                    (text+ "Invalid wide boxed preview call: " head))
                                (let ((args (launch-boxed-selection-pack-calls (cdr form) wide)))
                                    (cons head
                                        (append (launch-boxed-selection-prefix args 7)
                                            (list (cons 'list (launch-boxed-selection-suffix args 7))))))))))))
        (do
            (if (symbol? form)
                (arm64-require (null? (arm64-boxed-target form wide))
                    (text+ "Wide boxed preview helper needs a direct call: " form))
                unit)
            form)))

(defn launch-boxed-selection-packed-bindings (names index)
    (if (null? names) nil
        (cons (list (car names) (list 'at 'studio-preview-extra-arguments index))
              (launch-boxed-selection-packed-bindings (cdr names) (+ index 1)))))

(defn launch-boxed-selection-pack-definition (form wide)
    (let ((stock (arm64-boxed-stock-compiler-definition form)))
        (launch-boxed-selection-pack-stock-definition stock wide)))

(defn launch-boxed-selection-pack-stock-definition (form wide)
    (let ((name (at form 1)) (args (at form 2)) (body (cdr (cdr (cdr form)))))
        (let ((rewritten (launch-boxed-selection-pack-calls body wide)))
            (if (null? (arm64-boxed-target name wide))
                (append (list 'defn name args) rewritten)
                (list 'defn name
                    (append (launch-boxed-selection-prefix args 7) '(studio-preview-extra-arguments))
                    (list 'let
                        (launch-boxed-selection-packed-bindings (launch-boxed-selection-suffix args 7) 0)
                        (cons 'do rewritten)))))))

(defn launch-boxed-selection-declarations ()
    (let ((forms (read (text+ "(" (read-text-file "boxed-selection-backend.lxs") "\n)"))))
        (let ((selected (append
                (map (fn (name)
                        ; Preview grants no worker, platform, or collection
                        ; service catalogue. The owner symbols above are fixed.
                        (cond
                            ((eq? name 'arm64-boxed-circular-primitive)
                                '(defn arm64-boxed-circular-primitive (name) nil))
                            ; The offline compiler retains its portable fallback.
                            ; Native Studio already owns the immutable bytes.
                            ((eq? name 'arm64-boxed-big-bytes)
                                '(defn arm64-boxed-big-bytes (value reversed)
                                     (studio-compiler-bigint-octets value)))
                            ((eq? name 'arm64-boxed-float)
                                '(defn arm64-boxed-float (value label end)
                                     (text+ (arm64-reader-i64-code (studio-compiler-float-bits value))
                                         "    mov x1, x0\n    ldr x0, [x29, #16]\n    bl laxis_native_box_f64\n"
                                         (arm64-boxed-branch-error end))))
                            ((eq? name 'arm64-boxed-big)
                                (launch-scalar-rewrite
                                    (launch-rewrite-exact (launch-scalar-definition forms name)
                                        '(text+ value) '(studio-data-repr value))))
                            (else (launch-scalar-rewrite (launch-scalar-definition forms name)))))
                    (launch-boxed-selection-names))
                (let ((rows (read (text+ "(" (read-text-file "boxed-class-module.lxs") "\n"
                                  (read-text-file "boxed-selection.lxs") "\n)"))))
                    (let ((admitted (map (fn (form)
                                (cond
                                    ((if (launch-stock-project-module-set?)
                                         (eq? (at form 1) 'arm64-class-module-listing-body) false)
                                        (let ((scoped (launch-rewrite-exact form
                                                '(arm64-boxed-linked-entry-with-policy entry id targets nil (= id 1))
                                                '(studio-class-entry-scoped entry id targets nil (= id 1)))))
                                            (arm64-require (not (= scoped form))
                                                "Stock class entry emission seam changed")
                                            scoped))
                                    ((if (launch-native-random?)
                                         (eq? (at form 1) 'studio-saved-random-capability) false)
                                        '(defn studio-saved-random-capability () '(("%studio-random-capability" 12))))
                                    (else form)))
                                rows)))
                        (if (launch-joint-call-task?) admitted
                            (filter (fn (form) (not (eq? (at form 1) 'studio-closed-task-joint-preview))) admitted)))))))
            (let ((wide (map (fn (form) (list (at form 1) (length (at form 2))))
                            (filter (fn (form) (< 8 (length (at form 2)))) selected))))
                (map (fn (form) (launch-boxed-selection-pack-definition form wide)) selected)))))

(defn launch-boxed-selection-group ()
    (append (launch-boxed-selection-names)
        '(arm64-class-module-name? arm64-class-module-names? arm64-class-module-form?
          arm64-class-module-arguments arm64-class-module-peer arm64-class-module-expression
          arm64-class-module-constructor-shape arm64-class-module-nil-slots arm64-class-module-method-body
          arm64-class-module-specializer arm64-class-module-paired-method
          arm64-class-module-pair-shape arm64-class-module-environment arm64-class-module-dispatch-plan
          arm64-class-module-policy-hook arm64-class-module-slot-policy arm64-class-module-slot-key
          arm64-class-module-policy-side arm64-class-module-policy-prefix
          arm64-class-module-write-slot arm64-class-module-class-alias?
          arm64-class-module-class-reference arm64-class-module-let-rows arm64-class-module-method-result
          arm64-class-module-method-slot arm64-class-module-method arm64-class-module-budget
          arm64-class-module-class-constructor arm64-class-module-class-shape arm64-class-module-program
          arm64-class-chain-shape? arm64-class-chain-projection arm64-class-chain-prefix
          arm64-class-chain-rows arm64-class-chain-environment arm64-class-chain-method-prefix
          arm64-class-chain-policy-prefix arm64-class-chain-policy-rows arm64-class-chain-nearest-method arm64-class-chain-shares-parent-method?
          arm64-class-chain-method-body arm64-class-chain-method arm64-class-chain-checked
          arm64-class-binary-shape? arm64-class-binary-before? arm64-class-binary-insert
          arm64-class-binary-position arm64-class-binary-parameter? arm64-class-binary-method-prefix
          arm64-class-binary-dispatch-entries arm64-class-binary-dispatch arm64-class-binary-generic?
          arm64-class-binary-identity-operand arm64-class-binary-expression
          arm64-class-module-checked arm64-class-module-plan arm64-class-module-listing-body arm64-class-module-owned-listing
          arm64-class-trinary-shape? arm64-class-trinary-before? arm64-class-trinary-insert
          arm64-class-trinary-specialized-row arm64-class-trinary-method-prefix
          arm64-class-trinary-dispatch-entries arm64-class-trinary-dispatch arm64-class-trinary-generic?
          studio-class-module-candidate? studio-class-module-preview studio-native-run-class
          studio-scalar-run-source studio-native-run-source
          studio-native-run-boxed? studio-native-run-form studio-native-test-word
          studio-selection-public-restart-form? studio-saved-random-capability
          studio-boxed-restart-profile-preview studio-boxed-restart-preview
          studio-selection-virtual-timer-form? studio-selection-service-form?
          studio-boxed-virtual-timer-preview studio-selection-boxed-data-form?
          studio-boxed-data-preview studio-selection-native-preview)
        (if (launch-joint-call-task?) '(studio-closed-task-joint-preview) nil)
        (if (launch-condition-selected-run?)
            '(studio-scalar-run-selected studio-condition-selected-form? studio-condition-selected-source
              arm64-condition-profile-catch? arm64-condition-profile-catches?
              arm64-condition-profile-source?)
            nil)))

(defn launch-condition-selected-helpers ()
    (if (launch-condition-selected-run?)
        (append (map (fn (name)
            (launch-scalar-definition (read (text+ "(" (read-text-file "condition-profile.lxs") "\n)")) name))
            '(arm64-condition-profile-catch? arm64-condition-profile-catches? arm64-condition-profile-source?))
            (read (text+ "(" (read-text-file "condition-selected-source.lxs") "\n)")))
        nil))

(defn launch-condition-selected-run-form (form)
    (let ((selected (cons 'defn (cons 'studio-scalar-run-selected (cdr (cdr form))))))
        (if (launch-condition-selected-run?)
            (let ((routed (launch-rewrite-exact selected
                            '(studio-scalar-run-source buffer) '(studio-condition-selected-source buffer))))
                (arm64-require (not (= selected routed))
                    "Conditions expected the exact committed Editor Run source invocation")
                routed)
            selected)))

(defn launch-condition-selected-run-alias (targets)
    (if (launch-condition-selected-run?)
        (do
            (arm64-require (null? (filter (fn (row) (= (at row 2) 2162)) targets))
                "Conditions selected Run label overlaps another helper")
            (text+ ".text\n.Llinked_boxed_2162:\n"
                "    stp x29,x30,[sp,#-16]!\n"
                "    bl laxis_reader_session_condition_selected_run\n"
                "    ldp x29,x30,[sp],#16\n"
                "    cmn x0,#50\n    b.eq 1f\n"
                "    cmn x0,#52\n    b.eq 1f\n"
                "    cmn x0,#53\n    b.ne 2f\n"
                "1:  mov x0,#0\n2:  ret\n"))
        ""))

(defn launch-stock-compact-build-definitions (forms)
    (let ((original '(defn build-files (paths)
                       (studio-asm-build-files paths (project-files) "Native ARM64 assembly preview (not linked).\n"
                           "ARM64 assembly written (unlinked)" false profile))))
        (arm64-require (= (length (filter (fn (form) (= form original)) forms)) 1)
            "Stock compact Build expected exactly one matching entry")
        (apply append (map (fn (form)
            (if (= form original)
                '((defn studio-build-selected-compact (path)
                     (if (if (host-project-name? project)
                             (if (text-prefix? path project-prefix) (text-suffix? path ".lxs") false)
                             false)
                         (let ((checked (ps-read (text+ project-prefix project ".lxp"))))
                             (if (if (car checked)
                                     (eq? (ps-field (at checked 1) 'name nil) project) false)
                                 (let ((name (text+ (text-slice path (text-length project-prefix)
                                                             (- (text-length path) 1)) "c")))
                                     (let ((published (%studio-native-managed-console-build project name)))
                                         (cond
                                             ((= published 0)
                                                 (do (set status (text+ "Assembly and compact artifact written: "
                                                                    project-prefix name)) true))
                                             ((= published -66) true)
                                             (else
                                                 (do (set status (text+ "Assembly written; compact artifact not published ("
                                                                    published ")"))
                                                     false)))))
                                 true))
                         true))
                  (defn build-files (paths)
                     (if (studio-asm-build-files paths (project-files)
                             "Native ARM64 assembly preview (not linked).\n"
                             "ARM64 assembly written (unlinked)" false profile)
                         (if (= (length paths) 1) (studio-build-selected-compact (car paths)) true)
                         false)))
                (list form))) forms))))

; The stock workspace owner compares the file with the captured text in a
; bounded byte buffer. Keep the portable read/compare definitions for host
; fixtures and other profiles that do not provide this native capability.
(defn launch-project-streaming-freshness (forms)
    (map (fn (form)
        (if (arm64-source-head? form 'defn)
            (cond
                ((eq? (at form 1) 'studio-project-input-fresh?)
                    '(defn studio-project-input-fresh? (rows)
                        (if (null? rows) true
                            (let ((row (car rows)))
                                (if (studio-workspace-source-matches? (car row) (at row 1))
                                    (studio-project-input-fresh? (cdr rows)) false)))))
                ((eq? (at form 1) 'studio-project-input-current-in?)
                    '(defn studio-project-input-current-in? (rows files)
                        (if (null? rows) true
                            (let ((row (car rows)))
                                (let ((path (car row)))
                                    (if (if (host-safe-path? path) (member? path files) false)
                                        (if (studio-workspace-source-matches? path (at row 1))
                                            (studio-project-input-current-in? (cdr rows) files) false)
                                        false))))))
                (else form))
            form)) forms))

(defn launch-stock-project-module-set-definitions (forms)
    (let ((original '(defn studio-project-run-plan (root) (studio-project-run-plan-by root nil))))
        (arm64-require (= (length (filter (fn (form) (= form original)) forms)) 1)
            "Stock Project Run expected exactly one matching entry")
        (apply append (map (fn (form)
            (if (= form original)
                '((defn studio-project-stock-linked-run (snapshot)
                     (try
                        (let ((root (ps-root)))
                            (let ((listing (studio-project-compile-stock-linked root snapshot)))
                                (cond
                                    ((null? listing)
                                     (list false "Project Module Set could not compile the saved sources."))
                                    ((not (if (eq? root (ps-root))
                                             (studio-project-input-fresh? (at snapshot 3)) false))
                                     (list false "Project inputs changed during compilation; not run."))
                                    (else (studio-run-owned-restart-listing listing)))))
                        (catch condition failure (list false (ex-message failure)))))
                  (defn studio-project-stock-read-plan (root)
                     (studio-project-run-read-plan root true))
                  (defn studio-project-run-plan (root)
                     (studio-project-run-use-plan (studio-project-stock-read-plan-scoped root)
                         (fn (snapshot) (studio-project-stock-linked-run snapshot)))))
                (list form))) forms))))

(defn launch-stock-linked-test-definitions (forms)
    (let ((original '(defn studio-project-test-task (root selected)
                        (studio-project-test-task-by root selected nil))))
        (arm64-require (= (length (filter (fn (form) (= form original)) forms)) 1)
            "Stock Project Test expected exactly one matching entry")
        (let ((linked (map (fn (form)
                        ; The captured rows were already admitted against the
                        ; workspace listing. The rooted byte comparator also
                        ; rejects a file that cannot be reopened, so do not
                        ; materialize the entire listing for every assertion.
                        (launch-rewrite-exact form
                            '(studio-project-input-current-in? (at capture 3) (host-files))
                            '(studio-project-input-fresh? (at capture 3))))
                        (read (text+ "(" (read-text-file "project-linked-test.lxs") "\n)")))))
            (apply append (map (fn (form)
                (if (= form original)
                    (append linked
                      '((defn studio-project-test-task (root selected)
                          (studio-project-test-task-by root selected
                              (fn (test-root test-selected)
                                  (studio-project-linked-test-task test-root test-selected
                                      (fn (snapshot assertion)
                                          (studio-project-compile-stock-assertion test-root snapshot assertion))
                                      (fn (listing) (studio-run-owned-restart-listing listing))))))))
                    (list form))) forms)))))

(defn launch-stock-project-module-set-alias (targets)
    (if (launch-stock-project-module-set?)
        (do
            (arm64-require (null? (filter (fn (row) (arm64-control-name-member? (at row 2) '(2163 2173 2174 2175))) targets))
                "Stock Project Module Set label overlaps another helper")
            (text+ (launch-runtime-export 'studio-project-stock-read-plan
                       "laxis_studio_project_stock_read_plan" targets)
                (launch-runtime-export 'arm64-boxed-linked-entry-with-policy
                       "laxis_studio_class_entry_direct" targets)
                ".text\n.Llinked_boxed_2175:\n"
                "    b laxis_reader_studio_class_entry_scoped\n"
                ".text\n.Llinked_boxed_2174:\n"
                "    b laxis_reader_studio_read_project_run_plan_scoped\n"
                ".text\n.Llinked_boxed_2163:\n"
                "    stp x29,x30,[sp,#-16]!\n"
                "    bl laxis_reader_studio_compile_project_module_set_scoped\n"
                "    ldp x29,x30,[sp],#16\n"
                "    cmn x0,#50\n    b.eq 1f\n"
                "    cmn x0,#51\n    b.eq 1f\n"
                "    cmn x0,#52\n    b.eq 1f\n"
                "    cmn x0,#53\n    b.ne 2f\n"
                "1:  mov x0,#0\n2:  ret\n"
                ".p2align 2\n.Llinked_boxed_2173:\n"
                "    stp x29,x30,[sp,#-16]!\n"
                "    bl laxis_reader_studio_compile_project_assertion_scoped\n"
                "    ldp x29,x30,[sp],#16\n"
                "    cmp x0,#0\n    csel x0,x0,xzr,gt\n    ret\n"))
        ""))

(defn launch-macro-declarations (forms)
    (append (launch-macro-root-setup forms)
        (launch-renderer-declarations forms (launch-macro-names) "compiler macro worker")
        (read (text+ "(" (read-text-file "macro-inspect.lxs") "\n)"))))

(defn launch-runtime-bindings (macro-forms)
    (append '(("%studio-workspace-capability" 12)
              ("%studio-runtime-reader-capability" 12)
              ("%studio-runtime-ir-capability" 12)
              ("%studio-interpreter-clock-capability" 12)
              ("%studio-interpreter-owned-clock-capability" 12))
        (launch-owned-service-bindings)
        (if (launch-native-random?) '(("%studio-random-capability" 12)) nil)
        (if (launch-retained-console-roots?)
            '(("%studio-retained-heap-root-scope-capability" 12)) nil)
        (launch-bindings (launch-macro-root-seeds macro-forms))
        (map (fn (name) (list (text+ name) 11)) (launch-promise-root-names))))

(defn launch-console-compact-definitions (macro-forms runtime)
    (let ((environment (launch-scalar-definition macro-forms '%li-runtime-environment))
          (session (launch-scalar-definition runtime 'studio-runtime-open-session)))
        (let ((environment-body (launch-rewrite-exact (at environment 3)
                    '(%li-common-environment) '(%li-console-copy-common-root prototype)))
              (session-body (launch-rewrite-exact (at session 3)
                    '(laxis-interpreter-environment-with-runtime-services (car output)
                        (cons (list 'g-wiki graphical-wiki) (studio-runtime-worker-bindings owner))
                        (fn (callback forms) (studio-runtime-parallel owner callback forms roots)))
                    '(%li-console-runtime-environment (car output) true
                        (map (fn (binding) (%li-bind-host-service binding))
                            (cons (list 'g-wiki graphical-wiki) (studio-runtime-worker-bindings owner)))
                        (fn (callback forms) (studio-runtime-parallel owner callback forms roots))
                        prototype))))
            (arm64-require (not (= environment-body (at environment 3))) "Console baseline environment changed")
            (arm64-require (not (= session-body (at session 3))) "Console session services changed")
            (list (list 'defn '%li-console-runtime-environment
                        '(printer guarded bindings parallel-driver prototype) environment-body)
                  (list 'defn 'studio-runtime-open-asset-session '(roots hot prototype) session-body)))))

(defn launch-console-compact-source ()
    (read (text+ "(" (read-text-file "console-compact-root.lxs") "\n)")))

(defn launch-random-runtime-forms (runtime)
    (if (launch-native-random?)
        (map (fn (form) (if (eq? (at form 1) 'studio-runtime-worker-bindings)
                        (list 'defn (at form 1) (at form 2)
                            (list 'cons '(studio-runtime-random-binding) (at form 3)))
                        form)) runtime)
        (filter (fn (form) (not (eq? (at form 1) 'studio-runtime-random-binding))) runtime)))

; Only the rooted Console window opener receives a canonical collect binding.
(defn launch-retained-heap-window-definitions (forms)
    (if (launch-retained-console-collect?)
        (let ((open (launch-scalar-definition forms 'studio-runtime-open-window-session)))
            (arm64-require (= (at open 2) '(roots hot)) "Retained Console opener ABI changed")
            (append
                (map (fn (form)
                    (if (eq? (at form 1) 'studio-runtime-open-window-session)
                        '(defn studio-runtime-open-window-session (roots hot)
                            (studio-retained-heap-open-session
                                (studio-runtime-open-window-session-base roots hot)))
                        form)) forms)
                (list (cons 'defn (cons 'studio-runtime-open-window-session-base (cdr (cdr open)))))
                (read (text+ "(" (read-text-file "retained-heap-input.lxs") "\n)"))))
        forms))

(defn launch-runtime-definitions (studio macro-forms catalogue assets?)
    (let ((compact (if assets? (launch-console-compact-source) nil)))
        (launch-renderer-declarations
            (append (launch-scalar-ir studio) (launch-native-assertion)
                (launch-renderer-declarations (launch-promise-library)
                    (launch-promise-helpers) "runtime promise library")
                (list (launch-promise-budget-declaration))
                (read (text+ "(" (read-text-file "lazy-sequences.lxs") "\n"
                               (read-text-file "lazy-builder.lxs") "\n)"))
                (if assets?
                    (map (fn (form)
                            (if (if (arm64-source-head? form 'defn)
                                (eq? (at form 1) '%li-frame-access) false)
                                (launch-scalar-definition compact '%li-frame-access) form)) macro-forms)
                    macro-forms)
                (let ((runtime (read (text+ "(" (read-text-file "studio-runtime-output.lxs") "\n"
                               (read-text-file "studio-runtime-worker.lxs") "\n)"))))
                    (append (launch-random-runtime-forms runtime)
                        (studio-checkpoint-runtime-forms runtime)
                        (if (launch-window-console?)
                            (let ((window (read (text+ "(" (read-text-file "console-window-bindings.lxs") "\n)"))))
                                (launch-retained-heap-window-definitions
                                    (append (window-console-runtime-forms runtime window)
                                        (if (launch-window-preview-owner?)
                                            (window-preview-ingress-runtime-forms window) nil)))) nil)
                        (filter (fn (form) (not (eq? (at form 1) '%li-frame-access))) compact)
                        (if assets? (launch-console-compact-definitions macro-forms runtime) nil))))
            catalogue "guest runtime catalogue")))

(defn launch-runtime-export (name label targets)
    (let ((target (arm64-boxed-target name targets)))
        (arm64-require (not (null? target)) "Missing compiled guest runtime entry")
        (text+ ".text\n.global " label "\n.hidden " label
            "\n.type " label ",%function\n.set " label ",.Llinked_boxed_" (at target 2) "\n")))

(defn launch-runtime-assembly (studio macro-forms assets?)
    (let ((catalogue (append
                (apply append
                    (map (fn (name)
                        (cond
                            ((if (launch-stock-project-module-set?)
                                (eq? name '%li-tagged-compiled-load-call) false)
                                (list 'laxis-interpreter-install-compiled-load 'laxis-interpreter-install-tagged-compiled-load
                                      'laxis-interpreter-install-managed-compiled-load name))
                            ((if (launch-retained-console-roots?)
                                (eq? name 'laxis-interpreter-eval) false)
                                (list name 'laxis-interpreter-with-root-scopes))
                            ((if (launch-retained-console-roots?)
                                (eq? name 'studio-runtime-eval-session) false)
                                (list name 'studio-runtime-eval-rooted-session))
                            (else (list name))))
                        (read (read-text-file "studio-runtime-worker.lxd"))))
                (if (launch-native-random?) '(studio-runtime-random-binding) nil)
                (if (launch-stock-project-module-set?) '(studio-runtime-managed-load-result) nil)
                '(studio-runtime-open-checkpoint-session)
                (if (launch-window-console?) (window-console-runtime-names) nil)
                (if (launch-window-preview-owner?) (window-preview-ingress-runtime-names) nil)
                (if (launch-retained-console-collect?)
                    '(studio-runtime-open-window-session-base studio-retained-heap-refuse-reader
                      studio-retained-heap-form? studio-retained-heap-input?
                      studio-retained-heap-open-session studio-retained-heap-select-with
                      studio-retained-heap-select studio-retained-heap-reply) nil)
                (if assets? '(%li-console-copy-common-root %li-console-writable-cell?
                              %li-console-runtime-environment studio-runtime-open-asset-session) nil)))
          (bindings (launch-runtime-bindings macro-forms)))
        (let ((private (filter (fn (name)
                           (if (text-prefix? (text+ name) "%li-") true
                               (arm64-startup-symbol-in? name (launch-private-debug-helpers))))
                           catalogue)))
            (let ((plan (launch-helper-plan-lane
                         (launch-runtime-definitions studio macro-forms catalogue assets?)
                         bindings private 3072 4096 768 1024)))
                (let ((emitted (launch-helpers-in-lane plan bindings (list catalogue))))
                    (text+ (at emitted 1)
                        (launch-runtime-export 'laxis-interpreter-environment-with-runtime-services
                            "laxis_aot_studio_runtime_open" (car emitted))
                        (launch-runtime-export 'laxis-interpreter-eval
                            "laxis_aot_studio_runtime_eval" (car emitted))
                        (launch-runtime-export 'laxis-interpreter-set-hot-bytecode!
                            "laxis_aot_studio_runtime_hot" (car emitted))
                        (launch-runtime-export 'studio-runtime-run-source
                            "laxis_aot_studio_runtime_run" (car emitted))
                        (launch-runtime-export 'studio-runtime-execute
                            "laxis_aot_studio_runtime_execute" (car emitted))
                        (launch-runtime-export 'studio-runtime-open-checkpoint-session
                            "laxis_aot_studio_console_open" (car emitted))
                        (if (launch-window-console?)
                            (text+ (launch-runtime-export 'studio-runtime-open-window-session
                                       "laxis_aot_studio_window_console_open" (car emitted))
                                   (launch-runtime-export 'window-input-pop
                                       "laxis_aot_studio_window_input_pop" (car emitted))
                                   (launch-runtime-export 'window-input-button
                                       "laxis_aot_studio_window_input_button" (car emitted))
                                   (launch-runtime-export 'window-fifo-closed-event
                                       "laxis_aot_studio_window_closed" (car emitted))) "")
                        (if (launch-window-preview-owner?)
                            (window-preview-ingress-runtime-exports (car emitted)) "")
                        (if assets?
                            (let ((target (arm64-boxed-target 'studio-runtime-open-asset-session (car emitted))))
                                (arm64-require (not (null? target)) "Missing private Console opener")
                                (text+ ".set .Llinked_boxed_2100,.Llinked_boxed_" (at target 2) "\n"))
                            "")
                        (launch-runtime-export 'studio-runtime-eval-session
                            "laxis_aot_studio_console_eval" (car emitted))
                        (if (launch-retained-console-roots?)
                            (launch-runtime-export 'studio-runtime-eval-rooted-session
                                "laxis_aot_studio_retained_console_eval" (car emitted)) "")
                        (if (launch-retained-console-collect?)
                            (text+ (launch-runtime-export 'studio-retained-heap-select
                                       "laxis_aot_studio_retained_heap_select" (car emitted))
                                   (launch-runtime-export 'studio-retained-heap-reply
                                       "laxis_aot_studio_retained_heap_reply" (car emitted))) "")
                        (launch-runtime-export 'studio-runtime-watch-session
                            "laxis_aot_studio_debug_watch_frame" (car emitted))
                        (launch-runtime-export 'studio-runtime-expand-session
                            "laxis_aot_studio_debug_expand_frame" (car emitted))
                        (launch-runtime-export 'studio-runtime-debug-direct-control
                            "laxis_aot_studio_debug_direct_control" (car emitted))))))))

(defn launch-runtime-route (studio macro-forms)
    (let ((root-names (append (map (fn (form) (at form 1)) (launch-macro-roots macro-forms))
                             (launch-promise-root-names)))
          (stock (launch-scalar-definition studio 'run-mixed))
          (mode (launch-scalar-definition studio 'run-selected-mode)))
        (let ((caller (launch-rewrite-exact stock '(host-run-mixed buffer)
                          '(studio-program-run-buffer buffer)))
              (selector (launch-rewrite-exact mode '(record-run buffer true) '(studio-scalar-run-selected))))
            (arm64-require (not (= caller stock)) "Stock Mixed Run bridge changed")
            (arm64-require (not (= selector mode)) "Stock Run mode selection changed")
            (let ((route (launch-rewrite-exact caller '(open-requested-wiki)
                            '(if (null? (at r 2)) unit (g-wiki (car (at r 2)))))))
                (arm64-require (not (= route caller)) "Stock Mixed Run Wiki transition changed")
                (list (list 'defn 'studio-runtime-root-bundle nil
                            (cons 'list (map (fn (name) (list 'cons (list 'quote name) name)) root-names)))
                      '(defn studio-program-run-buffer (source)
                        (try (funcall %studio-program-run source (studio-runtime-root-bundle))
                            (catch condition failure (list false (ex-message failure) nil))))
                      route selector)))))

(defn launch-console-asset-stock-adapters (studio)
    (append
        '((defn studio-cached-asset-manifest? (selected snapshot)
            (studio-switch-cache-asset-proof? selected snapshot studio-project-switch-cache)))
        (let ((scope (read (text+ "(" (read-text-file "console-asset-scope.lxs") "\n)"))))
            (let ((cached (launch-rewrite-exact scope
                        '(studio-verified-asset-project-with-proof selected nil)
                        '(studio-verified-asset-project-with-proof selected studio-cached-asset-manifest?))))
                (arm64-require (not (= scope cached)) "Private asset manifest scope changed")
                cached))
        (list (launch-rewrite-exact
            (car (read (text+ "(" (read-text-file "console-asset-worker.lxs") "\n)")))
            '(studio-runtime-eval-session session source)
            '(funcall %studio-console-eval session source)))
        '((defn studio-console-native-load-asset (grant path)
                (let ((result (studio-console-raw-load-asset grant path)))
                    (if (integer? result)
                        (error (cond
                            ((= result -61) "Image path is not a PPM or PNG asset in the active project")
                            ((= result -62) "Project image asset was not found")
                            ((= result -63) "Could not read the project image asset")
                            ((= result -64) "Project image asset exceeds the byte limit")
                            ((= result -53) "Not enough space to load the project image asset")
                            ((= result -1) "unexpected end of PPM header")
                            ((= result -2) "invalid PPM header")
                            ((= result -3) "expected binary P6 PPM image")
                            ((= result -4) "invalid PPM number")
                            ((= result -5) "PPM max channel must be 255")
                            ((= result -6) "missing PPM pixel separator")
                            ((= result -7) "canvas dimensions must be 1..4096")
                            ((= result -8) "PPM decoding failed")
                            ((= result -9) "truncated PPM image")
                            ((= result -101) "Truncated PNG header")
                            ((= result -102) "Invalid PNG signature")
                            ((= result -103) "Invalid PNG header")
                            ((= result -104) "PNG checksum does not match")
                            ((= result -105) "PNG dimensions must be 1..4096")
                            ((= result -106) "Invalid PNG color format")
                            ((= result -107) "Invalid PNG chunk order or size")
                            ((= result -108) "Unsupported critical PNG chunk")
                            ((= result -109) "PNG exceeds the decoder byte or chunk limit")
                            ((= result -110) "Could not stage PNG decoding")
                            ((= result -111) "Only opaque noninterlaced RGB8 or grayscale8 PNG is supported")
                            ((= result -112) "PNG compressed data or raster size is invalid")
                            ((= result -113) "Invalid PNG scanline filter or length")
                            (else "Invalid P6 project image asset")))
                        result)))
          (defn studio-console-native-save-asset (grant canvas path)
                (let ((result (studio-console-raw-save-asset grant canvas path)))
                    (if (integer? result)
                        (error (cond
                            ((= result -61) "Image path is not a PPM asset in the active project")
                            ((= result -63) "Could not write the project image asset")
                            ((= result -64) "Project image asset exceeds the byte limit")
                            ((= result -53) "Not enough space to save the project image asset")
                            (else "Invalid Canvas image")))
                        result)))
          (defn studio-console-assets (source)
            (if (null? studio-console-session)
                (do
                    (if (null? studio-console-common-prototype)
                        (do (set studio-console-common-prototype (%li-common-environment))
                            (set studio-console-runtime-roots (studio-runtime-root-bundle)))
                        unit)
                    (set studio-console-session (studio-console-open-compact
                        studio-console-runtime-roots false studio-console-common-prototype))
                    (set studio-console-asset-owner (studio-console-asset-gate))
                    (set studio-console-asset-project project))
                unit)
            (studio-console-eval-with-assets studio-console-asset-owner studio-console-session
                source project studio-console-asset-project studio-console-native-load-asset
                studio-console-native-save-asset)))))
(defn launch-owned-console-asset-error (form)
    (if (if (cons? form) (= (car form) 'cond) false)
        (let ((rows (cdr form)))
            (cons 'cond (cons '((= result -65) "Console asset project is not selected") rows)))
        (if (cons? form) (map launch-owned-console-asset-error form) form)))

(defn launch-console-asset-adapters (studio)
    (let ((stock (launch-console-asset-stock-adapters studio)))
        (if (launch-owned-console-assets?)
            (append
                (map (fn (form)
                    (if (arm64-startup-symbol-in? (at form 1) '(studio-console-native-load-asset studio-console-native-save-asset))
                        (launch-owned-console-asset-error form) form))
                    (filter (fn (form) (not (eq? (at form 1) 'studio-console-assets))) stock))
                (read (text+ "(" (read-text-file "owned-asset-route.lxs") "\n)")))
            stock)))

(defn launch-console-retire-asset-session (form)
    (if (arm64-phase-form? form 'set 3)
        (if (eq? (at form 1) 'project)
            (list 'let (list (list 'selected-project (at form 2)))
                '(if (eq? project selected-project) unit
                    (do (set studio-console-session nil)
                        (set studio-console-asset-owner nil)
                        (set studio-console-asset-project nil)))
                '(set project selected-project))
            form)
        (if (list? form)
            (if (null? form) form
                (if (eq? (car form) 'quote) form
                    (map launch-console-retire-asset-session form)))
            form)))

(defn launch-console-asset-trampoline ()
    ; Box native value/status separately. The slot-free direct callee is not
    ; a guest name, not a closure or a binding, and takes only borrowed env.
    (text+
        ".text\n.p2align 2\n.Llinked_boxed_2099:\n"
        "    stp x29, x30, [sp, #-80]!\n    mov x29, sp\n    str x0, [sp, #16]\n"
        "    mov x9, x1\n    ldp x1, x2, [x9]\n    add x3, sp, #24\n"
        "    bl laxis_reader_canvas_load_image_asset\n    cmp x0, #0\n    b.gt 1f\n"
        "    mov x1, x0\n    ldr x0, [sp, #16]\n    bl laxis_native_box_i64\n"
        "1:\n    ldp x29, x30, [sp], #80\n    ret\n"
        ".p2align 2\n.Llinked_boxed_2101:\n"
        "    stp x29, x30, [sp, #-32]!\n    mov x29, sp\n    str x0, [sp, #16]\n"
        "    mov x9, x1\n    ldp x1, x2, [x9]\n    ldr x3, [x9, #16]\n"
        "    bl laxis_reader_canvas_save_ppm_asset\n    cmp x0, #0\n    b.gt 2f\n"
        "    mov x1, x0\n    ldr x0, [sp, #16]\n    bl laxis_native_box_i64\n"
        "2:\n    ldp x29, x30, [sp], #32\n    ret\n"))

(defn launch-console-route (studio assets?)
    (let ((stock (launch-scalar-definition studio 'record-run)))
        (let ((projected (launch-rewrite-exact stock '(host-run source reset)
                            '(studio-console-result source reset))))
            (arm64-require (not (= projected stock)) "Stock Console evaluation bridge changed")
            (let ((report (launch-rewrite-exact projected '(open-requested-wiki)
                            '(if (null? (at result 3)) unit (g-wiki (car (at result 3)))))))
                (arm64-require (not (= report projected)) "Stock Console Wiki transition changed")
                (list
                    (let ((entry '(defn studio-console-result (source reset)
                        (let ((start (%timer-monotonic-ms)))
                            (let ((reply (try
                                            (if reset
                                                (let ((native (studio-scalar-run-source source)))
                                                    (list (car native) (at native 1) nil))
                                                (do
                                                    (if (null? studio-console-session)
                                                        (set studio-console-session
                                                            (funcall %studio-console-open
                                                                (studio-runtime-root-bundle) false))
                                                        unit)
                                                    (funcall %studio-console-eval studio-console-session source)))
                                            (catch condition failure (list false (ex-message failure) nil)))))
                                (list (car reply) (at reply 1) (- (%timer-monotonic-ms) start) (at reply 2)))))))
                        (if assets?
                            (launch-rewrite-exact entry
                                '(do (if (null? studio-console-session)
                                    (set studio-console-session
                                        (funcall %studio-console-open (studio-runtime-root-bundle) false))
                                    unit)
                                    (funcall %studio-console-eval studio-console-session source))
                                '(studio-console-assets source))
                            (launch-rewrite-exact entry
                                '(do (if (null? studio-console-session)
                                    (set studio-console-session
                                        (funcall %studio-console-open (studio-runtime-root-bundle) false))
                                    unit)
                                    (funcall %studio-console-eval studio-console-session source))
                                (if (launch-stock-project-module-set?)
                                    '(let ((selected project))
                                        (%studio-compiled-console-eval source (fn () (studio-runtime-root-bundle))
                                            (fn ()
                                                (if (if (host-project-name? selected) (eq? selected project) false)
                                                    (let ((checked (ps-read (text+ "projects/" selected "/" selected ".lxp"))))
                                                        (if (if (car checked)
                                                                (eq? (ps-field (at checked 1) 'name nil) selected)
                                                                false)
                                                            selected nil))
                                                    nil))))
                                    '(funcall %studio-owned-console-eval source (fn () (studio-runtime-root-bundle)))))))
                    report)))))

(defn launch-runtime-debug-declarations ()
    (read (text+ "(" (read-text-file "studio-runtime-debug.lxs") "\n)")))

(defn launch-runtime-debug-editor-request ()
    ; The launcher only sees earlier ordinary entries during lowering.
    ; The gutter event uses draft recording and the production view.
    (launch-renderer-declarations (launch-runtime-debug-declarations)
        '(studio-debug-source-breakpoint-request) "source breakpoint gutter request"))

(defn launch-runtime-debug (studio)
    (let ((start (launch-scalar-definition studio 'debug-start))
          (step (launch-scalar-definition studio 'debug-step)))
        (let ((source-stage (launch-rewrite-exact start '(host-forms buffer) '(studio-debug-source-forms buffer)))
              (step-stage (launch-rewrite-exact step '(host-debug-eval form) '(studio-debug-step-form form debug-index))))
            (arm64-require (not (= source-stage start)) "Stock Debug source parsing changed")
            (arm64-require (not (= step-stage step)) "Stock Debug evaluation bridge changed")
            (let ((start-stage (launch-rewrite-exact source-stage '(host-debug-reset)
                      (cond
                          ((launch-debug-verified-activation?)
                            '(do (studio-debug-restore-stored buffer (at (at parsed 2) 1))
                                 (studio-debug-verified-reset (at parsed 2))))
                          ((launch-debug-compile-only?)
                            '(do (studio-debug-restore-stored buffer (at (at parsed 2) 1))
                                 (studio-debug-compile-owner-reset (at parsed 2))))
                          (else
                            '(do (studio-debug-restore-stored buffer (at (at parsed 2) 1))
                                 (studio-debug-reset-frame (at parsed 2))))))))
                (arm64-require (not (= start-stage source-stage)) "Stock Debug session reset changed")
                (let ((checked (launch-rewrite-exact start-stage
                                '(do (set debug-active false) (set debug-log (at parsed 1)))
                                '(do (studio-debug-stop-frame) (set debug-log (at parsed 1))))))
                    (arm64-require (not (= checked start-stage)) "Stock Debug parse failure changed")
                    (append (filter (fn (decl) (not (eq? (at decl 1) 'studio-debug-source-breakpoint-request)))
                                (launch-runtime-debug-declarations))
                        (if (launch-debug-compile-only?)
                            (append (launch-renderer-declarations
                                (read (text+ "(" (read-text-file "studio-runtime-worker.lxs") "\n)"))
                                '(%studio-debug-compile-only-backend %studio-debug-runtime-with-native-backend)
                                "private compile-only Debug owner")
                              (launch-debug-fixture-owner-route
                                  (read (text+ "(" (read-text-file "debug-compile-only-owner-route.lxs") "\n)"))))
                            nil)
                        (if (launch-debug-verified-activation?)
                            (append (launch-renderer-declarations
                                    (read (text+ "(" (read-text-file "macro-interpreter.lxs") "\n)"))
                                    '(%li-debug-native-i64?) "verified Debug signed i64")
                                (launch-renderer-declarations
                                    (read (text+ "(" (read-text-file "studio-runtime-worker.lxs") "\n)"))
                                    (launch-debug-verified-worker-names) "verified Debug compile lane")
                                (launch-debug-verified-route-declarations))
                            nil)
                        (list checked '(defn debug-step () (studio-debug-top-step)))
                        (let ((navigation (launch-renderer-declarations studio '(debug-continue debug-break debug-watch)
                                               "Debug navigation")))
                            (let ((stock (car navigation)))
                                (let ((linked (launch-rewrite-exact stock
                                                '(member? (+ debug-index 1) debug-breaks)
                                                '(if (member? (+ debug-index 1) debug-breaks) true
                                                    (studio-debug-source-pauses-here? debug-index)))))
                                    (arm64-require (not (= stock linked)) "Stock Debug breakpoint check changed")
                                    (let ((owned (launch-rewrite-exact linked
                                                    '(do (debug-step) (debug-continue false))
                                                    '(do (debug-step)
                                                         (if (null? (studio-debug-pending-top))
                                                             (debug-continue false) unit)))))
                                        (arm64-require (not (= linked owned)) "Stock Debug continuation changed")
                                        (cons owned (cdr navigation))))))))))))

(defn launch-live-source-guard (forms)
    (append
        (launch-renderer-declarations forms '(ide-live-module? ide-live-sync-editor) "editor live-source synchronization")
        (read (text+ "(" (read-text-file "live-source-inputs.lxs") "\n)"))
        '((defn ide-live-command (operation edited)
            (ide-live-sync-editor edited)
            (set build-action nil)
            (let ((reason
                (if (member? operation '("apply" "rollback"))
                    (let ((target (if (eq? operation "rollback") ide-live-previous ide-live-entry)))
                        (if (host-file-present? target)
                            (if (if (eq? active target) observer-dirty false)
                                "Save the edited IDE source before building its native image."
                                (if (eq? operation "apply")
                                    (studio-live-source-check)
                                    "Live Reload requires a verified native Studio image. The running image was not changed."))
                            "No saved IDE source or previous version exists."))
                    "Unknown IDE reload operation.")))
                (set status reason)
                (set layout-message reason)
                (view))))))

(defn launch-production-declarations (forms assets?)
    ; Build-owned source only. The ABI wrappers call the deployed functions;
    ; they do not supply UI policy or swallow missing native lowerings.
    (append
        (let ((collector (launch-scalar-definition forms 'project-collect-symbols)))
            (let ((linked (launch-rewrite-exact collector
                            '(project-add-symbols (host-symbols (host-read (car files))) symbols)
                            '(studio-scan-symbols-into (host-read (car files)) symbols))))
                (arm64-require (not (= linked collector)) "Stock project symbol collector changed")
                (list linked (launch-scalar-definition forms 'project-symbols))))
        (let ((annotations (launch-renderer-declarations forms
                '(git-editor-valid-snapshot? git-editor-watch-label git-editor-node)
                "production editor annotations")))
            (let ((editor (at annotations 2)))
                (let ((decorated (launch-rewrite-exact editor
                            '(if (git-editor-valid-snapshot?) git-editor-markers "")
                            '(studio-debug-editor-markers
                                (if (git-editor-valid-snapshot?) git-editor-markers "")))))
                    (let ((fallback (launch-rewrite-exact decorated
                                '(node "editor" size "editor" buffer "" "" (project-symbols))
                                '(node "editor" size "editor" buffer
                                    (studio-debug-editor-markers "") "" (project-symbols)))))
                        (arm64-require (not (= decorated editor)) "Stock Git editor marker seam changed")
                        (arm64-require (not (= fallback decorated)) "Stock plain editor marker seam changed")
                        (let ((wire (launch-rewrite-exact fallback
                                        '(project-symbols) '(studio-editor-completions))))
                            (arm64-require (not (= wire fallback)) "Stock Editor symbols seam changed")
                            ; Ordinary native helpers only see earlier entries.
                            (list
                                '(defn studio-editor-completion-sources (files)
                                    (if (null? files) nil
                                        (let ((source (studio-workspace-read-status (car files))))
                                            (if (string? source)
                                                (cons source (studio-editor-completion-sources (cdr files)))
                                                (studio-editor-completion-sources (cdr files))))))
                                '(defn studio-editor-completions ()
                                    (studio-render-completion-marker builtins
                                        (studio-editor-completion-sources (project-files))))
                                (car annotations) (at annotations 1) wire))))))
        (launch-renderer-declarations forms '(chat-text) "production chat status")
        (list (launch-rewrite-exact (launch-scalar-definition forms 'debug-report)
                    '(host-debug-watch w) '(studio-debug-watch-value w)))
        (launch-renderer-declarations forms '(profile-report panel-text) "production execution panel")
        (launch-chat-budget-digits forms)
        (launch-chat-budget-lines forms)
        (launch-renderer-declarations forms '(chat-budget-percent) "chat budget percentage")
        (launch-renderer-declarations forms
            '(chat-message-node chat-budget-bar chat-budget-summary chat-budget-details chat-navigation
              chat-composer-row chat-body)
            "production chat renderer")
        (launch-renderer-declarations forms '(git-explorer-indicator) "file tree Git badge")
        (launch-renderer-declarations forms
            '(ps-visible-files ps-children ps-tree-entry ps-tree ps-explorer) "project file tree")
        (launch-search-results forms)
        (launch-renderer-declarations forms
            '(adaptive-destination-selected? adaptive-destination-button) "navigation tabs")
        (launch-renderer-declarations forms (launch-production-renderer-group)
            "production layout cycle")
        (let ((renderer (launch-renderer-declarations forms '(ide-version-row view) "production view")))
            (list (car renderer)
                  (cons 'defn (cons 'studio-render-view (cdr (cdr (at renderer 1)))))
                  '(defn view () (studio-render-model))))
        (launch-layout-preference-load forms)
        (launch-renderer-declarations forms '(%adaptive-set-dimensions) "window dimensions")
        (launch-editor-actions forms)
        (launch-renderer-declarations forms '(adaptive-window adaptive-track) "adaptive window and event routing")
        (launch-renderer-declarations forms '(layout-panel-record? layout-panel-resize) "adaptive panel resize")
        (launch-live-source-guard forms)
        (launch-project-command forms)
        (launch-ui-router forms)
        (launch-alien-library)
        (launch-alien-studio forms)
        (launch-git-production-entry forms)
        (launch-renderer-declarations forms '(build-module build-project ask-chatgpt)
            "production build and editor actions")
        (if assets? nil (read (text+ "(" (read-text-file "active-membership.lxs") "\n)")))
        (launch-runtime-debug-editor-request)
        (launch-production-dispatchers forms)
        (read (text+ "(" (read-text-file "refactor-refresh.lxs") "\n)"))
        (launch-refactor-function-declarations)
        (launch-refactor-method-declarations)
        (launch-move-preview-declarations)
        (launch-renderer-declarations
            (read (text+ "(" (read-text-file "refactor-class-reference.lxs") "\n)"))
            '(rfc-ascii-letter? rfc-name-character? rfc-class-name-tail? rfc-class-name?)
            "Extract Class names")
        (read (text+ "(" (read-text-file "refactor-class-formatter.lxs") "\n"
                        (read-text-file "refactor-class-scope.lxs") "\n)"))
        (read (text+ "(" (read-text-file "voice-words.lxs") "\n"
                        (read-text-file "voice-policy.lxs") "\n"
                        (read-text-file "voice-preview.lxs") "\n)"))
        (read (text+ "(" (read-text-file "structure-selection.lxs") "\n"
                        (read-text-file "structure-wrap.lxs") "\n"
                        (read-text-file "structure-move.lxs") "\n)"))
        (read (text+ "(" (read-text-file "diagnostic-facts.lxs") "\n"
                        (read-text-file "diagnostic-bindings.lxs") "\n"
                        (read-text-file "diagnostic-calls.lxs") "\n"
                        (read-text-file "diagnostic-expressions.lxs") "\n"
                        (read-text-file "diagnostic-ranges.lxs") "\n"
                        (read-text-file "diagnostic-document.lxs") "\n"
                        (read-text-file "diagnostic-snapshot.lxs") "\n"
                        (read-text-file "diagnostic-route.lxs") "\n)"))
        (list
            ; The first request renders only after it applies the real init arguments.
            (append '(defn studio-entry ()) (launch-promise-bindings)
                '((studio-macro-roots-first) (studio-macro-roots-second)
                  (set git-history-page-edges (list "" "")) (set layout-style-edit-key 'button-radius)
                  (studio-layout-initialize) (chat-load-access) unit))
            (launch-move-preview-dispatch
            '(defn studio-dispatch (event argument edited)
                (if (eq? event "refactor-refresh") (studio-refactor-refresh argument)
                    (if (if (eq? event "extract-class-preview") true (eq? event "extract-class-lease"))
                        (studio-refactor-class-request event argument edited)
                    (if (if (eq? event "extract-method-preview") true (eq? event "extract-method-lease"))
                        (studio-refactor-method-request event argument edited)
                        (if (if (eq? event "extract-function-preview") true (eq? event "extract-function-lease"))
                        (studio-refactor-function-request event argument edited)
                        (if (eq? event "dictation-preview") (studio-dictation-preview-scoped argument)
                            (if (eq? event "structural-edit") (studio-structural-edit-scoped edited argument)
                                (if (if (eq? event "test-explorer-discover") true
                                        (if (eq? event "test-explorer-run") true (eq? event "test-explorer-failures")))
                                    (studio-test-explorer-request event argument edited)
                                    (dispatch event argument edited)))))))))))))

(defn launch-private-restart ()
    (arm64-standalone-reader-unit
        (read (text+ "(" (read-text-file "restart-transfer.lxs") "\n)"))
        '((native_buffer_capability 0 "")
          (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
          (cc_kind 3 "laxis_reader_cc_kind")
          (cc_field 4 "laxis_reader_cc_field")
          (ordered_store_slot 7 "laxis_reader_ordered_store_slot")
          (circular_session_arena 1 "laxis_reader_circular_session_arena")
          (circular_session_words 1 "laxis_reader_circular_session_words"))))

(defn launch-worker-sparse-imports (json-only?)
    (append (list (list 'stock_launch_services 6 (if json-only? "laxis_studio_launch_services" "__real_laxis_studio_launch_services")))
    '((studio_owner_map 6 "mmap") (studio_owner_unmap 2 "munmap")
      (studio_range_discard 3 "madvise")
      (sparse_load 2 "laxis_native_arena_load_word_at") (sparse_store 3 "laxis_native_arena_store_word_at")
      (studio_worker_scalar_box 3 "laxis_arena_scalar")
      (graph_worker_walk 8 "laxis_reader_worker_result_walk")
      (graph_cc_kind 3 "laxis_reader_cc_kind") (graph_cc_field 4 "laxis_reader_cc_field")
      (graph_arena_words 1 "laxis_reader_circular_session_words")
      (graph_pairs_text_base 2 "laxis_reader_pairs_text_base")
      (graph_pairs_text_valid 3 "laxis_reader_pairs_text_valid")
      (graph_pairs_width_tag 4 "laxis_reader_pairs_width_tag")
      (graph_pairs_row_word 3 "laxis_reader_pairs_row_word")
      (graph_dictionary_budget 4 "laxis_reader_dictionary_data_budget")
      (sparse_binding_control 2 "laxis_binding_control")
      (sparse_box_bool 2 "laxis_native_startup_bool")
      (sparse_inline_admit 2 "laxis_reader_ring_storage_admit")
      (stock_queue_make 2 "__real_laxis_reader_bounded_queue_make_value")
      (stock_queue_enqueue 3 "__real_laxis_reader_bounded_queue_enqueue_value")
      (stock_queue_dequeue 2 "__real_laxis_reader_bounded_queue_dequeue_value"))))

(defn launch-worker-audit-imports ()
    '((audit_retirement_profile 0 "laxis_sparse_retirement_profile") (audit_map 6 "mmap") (audit_unmap 2 "munmap") (audit_write 3 "write")
      (audit_integer 2 "laxis_reader_studio_json_integer")
      (audit_json_consume 3 "laxis_studio_json_consume")
      (audit_owner_destroy 1 "laxis_studio_owner_destroy")
      (audit_stock_start 8 "__real_laxis_studio_owner_start_json")
      (audit_request_thunk 8 "laxis_sparse_audit_request_with_consumer")
      (audit_stock_request 8 "__real_laxis_studio_owner_request_json")))

(defn launch-worker-audit-symbols (mode)
    ; The C adapter receives owner + three pointer/length pairs + callback
    ; in x0..x7 and its ninth (context) argument on the stack. Marshal the
    ; existing ABI only; all selection and auditing policy stays in LAXIS.
    (text+
        ".text\n.p2align 2\n.hidden laxis_sparse_retirement_profile\n"
        "laxis_sparse_retirement_profile:\n    mov x0, #"
        (if (eq? mode 3) "2" (if (eq? mode 2) "1" "0")) "\n    ret\n"
        ".p2align 2\n.hidden laxis_sparse_audit_request_with_consumer\n"
        ".hidden laxis_reader_studio_sparse_audit_consume\n"
        ".type laxis_sparse_audit_request_with_consumer,%function\n"
        "laxis_sparse_audit_request_with_consumer:\n"
        "    stp x29, x30, [sp, #-16]!\n    mov x29, sp\n    sub sp, sp, #32\n"
        "    stp x0, x7, [sp, #16]\n    add x9, sp, #16\n    str x9, [sp]\n"
        "    adrp x7, laxis_reader_studio_sparse_audit_consume\n"
        "    add x7, x7, :lo12:laxis_reader_studio_sparse_audit_consume\n"
        "    bl laxis_studio_owner_request\n    mov sp, x29\n"
        "    ldp x29, x30, [sp], #16\n    ret\n"
        ".size laxis_sparse_audit_request_with_consumer, .-laxis_sparse_audit_request_with_consumer\n"
        ".global __wrap_laxis_studio_owner_request_json\n.hidden __wrap_laxis_studio_owner_request_json\n"
        ".set __wrap_laxis_studio_owner_request_json,laxis_reader_studio_sparse_audit_request\n"
        ".global __wrap_laxis_studio_owner_start_json\n.hidden __wrap_laxis_studio_owner_start_json\n"
        ".set __wrap_laxis_studio_owner_start_json,laxis_reader_studio_sparse_json_start\n"))

(defn launch-worker-sparse-symbols (json-only?)
    (apply text+ (map (fn (pair)
        (text+ ".text\n.global __wrap_" (car pair) "\n.hidden __wrap_" (car pair)
                "\n.set __wrap_" (car pair) ",laxis_reader_" (at pair 1) "\n"))
        (append (if json-only? nil '(("laxis_studio_launch_services" "studio_sparse_launch_services")))
            '(("laxis_reader_bounded_queue_make_value" "studio_sparse_make")
              ("laxis_reader_bounded_queue_enqueue_value" "studio_sparse_enqueue")
              ("laxis_reader_bounded_queue_dequeue_value" "studio_sparse_dequeue"))))))

(defn launch-worker-prefix (n forms)
    (if (if (= n 0) true (null? forms)) nil
        (cons (car forms) (launch-worker-prefix (- n 1) (cdr forms)))))

(defn launch-worker-suffix (n forms)
    (if (if (= n 0) true (null? forms)) forms
        (launch-worker-suffix (- n 1) (cdr forms))))

(defn launch-worker-typed-block (forms preceding imports)
    ; Preserve the typed reader's hard bound. Cross-unit calls are built
    ; from the same checked defn declarations and checked by the backend.
    (if (null? forms) ""
        (let ((chunk (launch-worker-prefix 96 forms)) (rest (launch-worker-suffix 96 forms)))
            (text+ (arm64-standalone-reader-unit chunk
                    (arm64-reader-entry-catalog (append preceding rest) imports))
                (launch-worker-typed-block rest (append preceding chunk) imports)))))

(defn launch-worker-timer-layout-imports ()
    ; The compiled service archive owns these symbols in production.
    ; Compatibility profiles emit the layout locally for their legacy ABI.
    (if (null? (launch-owned-service-bindings)) nil
        '((event_timer_owner_capacity 0 "laxis_reader_event_timer_owner_capacity")
          (event_timer_owner_levels 0 "laxis_reader_event_timer_owner_levels")
          (event_timer_owner_magic 0 "laxis_reader_event_timer_owner_magic")
          (event_timer_owner_timer_words 0 "laxis_reader_event_timer_owner_timer_words")
          (timer_event_public_capacity 1 "laxis_reader_timer_event_public_capacity")
          (timer_event_public_timer_words 1 "laxis_reader_timer_event_public_timer_words")
          (timer_event_public_event_words 1 "laxis_reader_timer_event_public_event_words"))))

(defn launch-worker-service-imports ()
    ; Profiles with the compiled public owner also use it for workers.
    ; The compatibility-only profiles still compile against their old ABI.
    (if (null? (launch-owned-service-bindings))
        '((worker_program_attach_session 6 "laxis_timer_session_attach")
          (worker_private_attach_session 6 "laxis_timer_session_attach_private"))
        '((worker_program_attach_session 6 "laxis_reader_studio_worker_program_services")
          (worker_private_attach_session 6 "laxis_reader_studio_worker_private_services"))))

(defn launch-wiki-catalogue-imports ()
    '((wiki_catalogue_environment_init 6 "laxis_environment_init")
      (wiki_catalogue_arena_init 4 "laxis_app_arena_init")
      (wiki_catalogue_asset 2 "laxis_owned_wiki_asset")
      (wiki_catalogue_build 3 "laxis_aot_studio_wiki_build_tables")
      (wiki_catalogue_lookup 3 "laxis_aot_studio_wiki_lookup_tables")
      (wiki_catalogue_backing 1 "laxis_reader_studio_owner_catalogue_backing")
      (wiki_catalogue_memcpy 3 "memcpy")
      (wiki_catalogue_map 6 "mmap")
      (wiki_catalogue_unmap 2 "munmap")))

(defn launch-wiki-asset-bridge ()
    ; The linked provider accepts two constant slots. Give the private
    ; arena borrowed immutable bytes without any workspace descriptor.
    ".text\n.hidden laxis_owned_wiki_asset\n
.global laxis_owned_wiki_asset\n.type laxis_owned_wiki_asset,%function\n
laxis_owned_wiki_asset:\n    cmp x1, #1\n    b.hi .Lowned_wiki_asset_bad\n
    adrp x9, :got:laxis_aot_studio_wiki_source_view\n
    ldr x9, [x9, :got_lo12:laxis_aot_studio_wiki_source_view]\n
    cbz x9, .Lowned_wiki_asset_bad\n    stp x19,x30,[sp,#-16]!\n
    ldr x19,[x0]\n    mov x0,x1\n    blr x9\n
    cbz x0, .Lowned_wiki_asset_clear\n    cbz x1, .Lowned_wiki_asset_clear\n
    cmp x1,#262144\n    b.hi .Lowned_wiki_asset_clear\n
    mov x2,x1\n    mov x1,x0\n    mov x0,x19\n
    bl laxis_arena_linked_text\n    ldp x19,x30,[sp],#16\n    ret\n
.Lowned_wiki_asset_clear:\n    ldp x19,x30,[sp],#16\n
.Lowned_wiki_asset_bad:\n    mov x0,#-52\n    ret\n
.size laxis_owned_wiki_asset, .-laxis_owned_wiki_asset\n")

(defn launch-worker-console-asset-layout (forms)
    (if (launch-owned-console-assets?)
        (map (fn (form)
            (if (eq? (at form 1) 'worker_program_span)
                '(defn worker_program_span () :i64
                    (+ (worker_program_record_reuse_table 0)
                       (* 8 (worker_program_record_reuse_words))))
                form))
            forms)
        forms))

(defn launch-worker-console-asset-imports ()
    (if (launch-owned-console-assets?)
        '((worker_console_ui_fd_slot 1 "laxis_worker_console_ui_fd_slot")
          (worker_console_eval_asset_session 4 "laxis_worker_console_eval_asset_owned")
          (canvas_asset_path_kind_ok 4 "laxis_reader_canvas_asset_path_kind_ok")
          (canvas_png_asset_decode_loaded 5 "laxis_reader_canvas_png_asset_decode_loaded")
          (workspace_path_view 2 "laxis_arena_text_view") (workspace_path_scan 7 "laxis_reader_workspace_path_scan")
          (workspace_path_copy 3 "memcpy") (workspace_path_zero 2 "laxis_worker_console_asset_path_zero")
          (workspace_owner_walk_open 4 "laxis_reader_workspace_owner_walk_open")
          (workspace_owner_read_owned 2 "laxis_reader_workspace_owner_read_owned")
          (canvas_ppm_scratch_ok 3 "laxis_reader_canvas_ppm_scratch_ok")
          (canvas_from_ppm 4 "laxis_reader_canvas_from_ppm")
          (canvas_asset_clear_scratch 2 "laxis_reader_canvas_asset_clear_scratch")
          (canvas_asset_reclaim_bytes 5 "laxis_reader_canvas_asset_reclaim_bytes")
          (workspace_file_retry_open 4 "laxis_reader_workspace_file_retry_open")
          (workspace_file_dot 0 "laxis_worker_console_asset_dot")
          (workspace_file_parent_walk 4 "laxis_reader_workspace_file_parent_walk")
          (workspace_file_maybe_replace 5 "laxis_reader_workspace_file_maybe_replace") (workspace_file_close 1 "close")
          (canvas_width 3 "laxis_reader_canvas_width") (canvas_height 3 "laxis_reader_canvas_height")
          (canvas_ppm_header 3 "laxis_reader_canvas_ppm_header") (ppm_encode_rgb 4 "laxis_reader_ppm_encode_rgb")
          (canvas_base 3 "laxis_reader_canvas_base") (canvas_valid 3 "laxis_reader_canvas_valid")
          (canvas_ppm_digit_count 1 "laxis_reader_canvas_ppm_digit_count")
          (canvas_allocate 1 "malloc") (canvas_release_result 2 "laxis_reader_canvas_release_result")
          (native_arena 1 "laxis_native_arena") (native_text_size 2 "laxis_native_text_size"))
        nil))

; Preserve both real evaluator paths; bracket only the retained Console.
(defn launch-worker-checkpoint-scope (forms)
    (let ((scoped (map (fn (form)
        (if (eq? (at form 1) 'worker_console_eval)
            (let ((anchor '(worker_console_eval_session child session copied))
                  (window '(console_window_eval_original child session copied)))
                (let ((bracket (fn (call)
                    `(let ((scope (worker_program_checkpoint_scope_slot child)))
                        (let ((opened (checkpoint_serial_scope_begin scope ui child session)))
                            (if (< opened 0) opened
                                (let ((outcome ,call))
                                    (let ((closed (checkpoint_serial_scope_end scope ui)))
                                        (if (< closed 0) closed outcome)))))))))
                    (let ((stock (launch-rewrite-exact form anchor (bracket anchor))))
                        (if (= stock form)
                            (let ((selected (launch-rewrite-exact form window (bracket window))))
                                (arm64-require (not (= selected form)) "Stock Console checkpoint scope lost its evaluator")
                                selected)
                            stock))))
            form)) forms)))
        (arm64-require (not (= scoped forms)) "Stock Console checkpoint scope needs the retained worker")
        scoped))

; Window publishes the wrapped GC root but evaluates its validated cdr.
; In the opt-in profile, keep the exact checked wrapper and the original
; session as separate arguments. The ordinary trampoline is unchanged.
(defn launch-worker-console-rooted-window (forms)
    (let ((updated (map (fn (form)
                (if (eq? (at form 1) 'console_window_eval_original)
                    (launch-rewrite-exact form
                        '(worker_console_eval_session child
                            (cc_field arena (circular_session_words arena) published 2) source)
                        '(worker_console_eval_rooted_session child published
                            (cc_field arena (circular_session_words arena) published 2) source))
                    form)) forms)))
        (arm64-require (not (= forms updated)) "Rooted Console needs the validated Window session")
        updated))

(defn launch-worker-runtime (sparse? audit?)
    (text+
        (if (launch-stock-project-module-set?)
            (apply text+ (map (fn (name) (launch-circular-descriptor (arm64-boxed-circular-primitive name)))
                '(%studio-compiled-console-eval %studio-native-managed-console-load
                  %studio-native-managed-console-named-load %studio-native-managed-console-build))) "")
        (apply text+ (map (fn (name) (launch-circular-descriptor (arm64-boxed-circular-primitive name)))
            '(%studio-heap-scopes %studio-heap-objects %studio-worker-owner %studio-worker-limit %studio-worker-configure
              %studio-worker-stats %studio-worker-run-batch %studio-worker-run-checkpoint-batch
              %studio-program-run %studio-owned-console-eval
              %studio-owned-console-retire
              %studio-console-open %studio-console-eval
              %studio-debug-watch-frame %studio-debug-expand-frame %studio-debug-direct-control
              %studio-native-checkpoint-make %studio-native-checkpoint-arrive %studio-native-checkpoint-await)))
        (arm64-native-checkpoint-unit)
        (arm64-worker-reservation-lock-abi)
        (checkpoint-condition-assembly)
        (if (launch-window-console?)
            (text+ (apply text+ (map (fn (name)
                (launch-circular-descriptor (arm64-boxed-circular-primitive name)))
                (window-console-primitives)))
                (arm64-window-console-worker-platform
                    (read (text+ "(" (read-text-file "console-window-worker.lxs") "\n)")))) "")
        (if (launch-window-preview-owner?)
            (text+ ".pushsection .rodata.laxis_window_preview_worker_v1,\"a\",%progbits\n"
                   ".global laxis_window_preview_worker_v1\n.hidden laxis_window_preview_worker_v1\n"
                   ".type laxis_window_preview_worker_v1,%object\nlaxis_window_preview_worker_v1:\n"
                   "    .byte 1\n.size laxis_window_preview_worker_v1, .-laxis_window_preview_worker_v1\n.popsection\n"
                   (arm64-studio-window-preview-ingress-shims 'plain-joint-tasks)) "")
        (arm64-worker-platform-assembly (launch-retained-console-roots?))
        (launch-mixed-worker-platform)
        (launch-worker-typed-block
            (let ((stock (launch-worker-console-asset-layout
                    (read (text+ "(" (read-text-file "worker-runtime.lxs") "\n)")))))
                (launch-mixed-worker-forms
                    (launch-worker-checkpoint-scope
                        (arm64-checkpoint-mark-profile
                            (if (launch-window-console?)
                                (let ((active (read (text+ "(" (read-text-file "console-window-worker.lxs") "\n)"))))
                                    (let ((selected (if (launch-retained-console-roots?)
                                                        (launch-worker-console-rooted-window active) active)))
                                        (if (launch-window-preview-owner?)
                                            (window-preview-selected-worker-forms stock selected 'plain-joint-tasks)
                                            (window-console-worker-forms stock selected))))
                                stock)
                            'retained-console-checkpoints)))) nil
            (append (launch-mixed-worker-imports) (if audit? (launch-worker-audit-imports) nil)
                    (if sparse? (launch-worker-sparse-imports (eq? audit? 3)) nil)
                    (launch-worker-service-imports)
                    (launch-worker-console-asset-imports)
                    (if (launch-stock-project-module-set?)
                        '((managed_console_workspace_fd 1 "laxis_reader_session_owner_fd")
                          (managed_console_text_view 2 "laxis_arena_text_view")
                          (managed_console_text_size 2 "laxis_native_text_size")
                          (managed_console_project_load_tagged 7 "laxis_reader_managed_console_project_load_tagged")
                          (managed_named_console_load 8 "laxis_reader_managed_named_console_load")
                          (managed_console_project_publish 5 "laxis_reader_managed_console_project_publish"))
                        nil)
                    (if (launch-window-console?) (window-console-worker-imports) nil)
                    (if (launch-retained-console-roots?)
                        (list (list 'worker_console_eval_rooted_session 4
                            (if (launch-retained-console-collect?)
                                "laxis_reader_worker_console_eval_rooted_heap" "laxis_worker_console_eval_rooted"))) nil)
                    (if (launch-window-preview-owner?) (window-preview-selected-worker-imports) nil)
                    (launch-worker-timer-layout-imports)
                    (if sparse? nil (launch-wiki-catalogue-imports))
                    '((native_buffer_capability 0 "")
              (worker_platform_start 3 "laxis_worker_platform_start")
              (worker_platform_join 2 "pthread_join")
              (checkpoint_worker_pause 3 "poll")
              (worker_platform_map 6 "mmap")
              (worker_platform_unmap 2 "munmap")
              (worker_arena_init 4 "laxis_arena_init")
              (worker_program_arena_init 4 "laxis_app_arena_init")
              (worker_program_invoke 3 "laxis_worker_program_invoke")
              (worker_console_ui_slot 1 "laxis_reader_session_owner_console_gate")
              (worker_console_retire_ui 1 "laxis_reader_session_owner_console_retire")
              (worker_console_get_roots 2 "laxis_worker_console_roots")
              (worker_console_open_session 3 "laxis_worker_console_open")
              (worker_console_eval_session 3 "laxis_worker_console_eval")
              (session_owner_console_gate 1 "laxis_reader_session_owner_console_gate")
              (checkpoint_shared_claim 1 "laxis_worker_reservation_claim")
              (checkpoint_shared_unlock 1 "laxis_worker_reservation_unlock")
              (checkpoint_shared_word_init 2 "laxis_native_checkpoint_init")
              (checkpoint_word_arrive 1 "laxis_native_checkpoint_arrive")
              (checkpoint_word_await 2 "laxis_native_checkpoint_await")
              (checkpoint_shared_word_arrive 1 "laxis_native_checkpoint_arrive")
              (checkpoint_shared_word_await 2 "laxis_native_checkpoint_await")
              (checkpoint_condition_text 2 "laxis_checkpoint_condition_message")
              (checkpoint_condition_type 2 "laxis_checkpoint_condition_type")
              (checkpoint_condition_raise 3 "laxis_reader_native_raise_error_value")
              (circular_arguments_ok 2 "laxis_reader_circular_arguments_ok")
              (worker_console_dense_pair 3 "laxis_reader_startup_storage_pair")
              (worker_console_dense_cell 2 "laxis_reader_cr_cell_new")
              (worker_console_dense_integer 2 "laxis_reader_scalar_cache_box_i64")
              (worker_call_entry_address 0 "laxis_worker_call_entry_address")
              (worker_runtime_invoke 3 "laxis_worker_runtime_invoke")
              (worker_bindings_begin 1 "laxis_reader_bindings_begin")
              (worker_bindings_define 4 "laxis_reader_bindings_define")
              (worker_bindings_lookup 5 "laxis_reader_bindings_lookup")
              (worker_bindings_commit 1 "laxis_reader_bindings_commit")
              (worker_bindings_rollback 1 "laxis_reader_bindings_rollback")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_field 4 "laxis_reader_cc_field")
              (cc_handle_ok 3 "laxis_reader_cc_handle_ok")
              (cc_cons 4 "laxis_reader_cc_cons")
              (cc_count_list 4 "laxis_reader_cc_count_list")
              (cc_box_scalar 4 "laxis_reader_cc_box_scalar")
              (worker_queue_result_error 2 "laxis_reader_queue_fault")
              (worker_queue_valid 2 "laxis_reader_ring_storage_valid")
              (worker_queue_claim 2 "laxis_reader_ring_storage_claim")
              (worker_queue_read 3 "laxis_reader_ring_storage_read_cell")
              (worker_queue_write 6 "laxis_reader_ring_storage_write_cell")
              (worker_queue_validate_payload 4 "laxis_reader_dictionary_data_budget")
              (worker_queue_load 2 "laxis_native_arena_load_word_at")
              (worker_queue_store 3 "laxis_native_arena_store_word_at")
              (worker_queue_bigint 3 "laxis_arena_bigint_allocate")
              (worker_queue_indexed 4 "laxis_arena_indexed_allocate")
              (ordered_store_slot 7 "laxis_reader_ordered_store_slot")
              (pairs_text_valid 3 "laxis_reader_pairs_text_valid")
              (pairs_text_base 2 "laxis_reader_pairs_text_base")
              (pairs_width_tag 4 "laxis_reader_pairs_width_tag")
              (pairs_table_clear 3 "laxis_reader_pairs_table_clear")
              (pairs_publish 4 "laxis_reader_pairs_publish")
              (pairs_row_word 3 "laxis_reader_pairs_row_word")
              (pairs_add 6 "laxis_reader_pairs_add")
              (stack_trace_box_text 4 "laxis_reader_stack_trace_box_text")
              (introspect_intern 4 "laxis_reader_introspect_intern"))))
        (apply text+ (map (fn (binding)
            (text+ ".global __wrap_laxis_native_" (car binding)
                   "\n.hidden __wrap_laxis_native_" (car binding)
                   "\n.set __wrap_laxis_native_" (car binding) ",laxis_reader_worker_console_" (at binding 1) "\n"))
            '(("startup_pair" "pair") ("cell_new" "cell") ("box_i64" "integer"))))
        (if sparse? "" (launch-wiki-asset-bridge))
        (if sparse? (launch-worker-sparse-symbols (eq? audit? 3)) "")
        (if audit? (launch-worker-audit-symbols audit?) "")))

(defn emit-mixed-worker-only ()
    (list true (launch-worker-runtime false false)))

(defn launch-record-apply ()
    (text+
        (launch-circular-descriptor '("record_new" -2 "laxis_reader_native_record_new"))
        ".text\n.p2align 2\n.hidden laxis_studio_record_apply\nlaxis_studio_record_apply:\n    stp x29, x30, [sp, #-16]!\n    mov x29, sp\n    sub sp, sp, #1040\n    mov x2, sp\n    bl laxis_reader_record_apply_into\n    mov sp, x29\n    ldp x29, x30, [sp], #16\n    ret\n"
        (arm64-standalone-reader-unit
            (read (text+ "(" (read-text-file "record-apply.lxs") "\n)"))
            '((native_buffer_capability 0 "")
              (record_constructor 3 "laxis_reader_native_record_new")
              (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
              (cc_kind 3 "laxis_reader_cc_kind")
              (cc_field 4 "laxis_reader_cc_field")
              (circular_session_arena 1 "laxis_reader_circular_session_arena")
              (circular_session_words 1 "laxis_reader_circular_session_words")))))

(defn launch-studio-owner-storage ()
    (arm64-standalone-reader-unit
        (read (text+ "(" (read-text-file "studio-owner-storage.lxs") "\n)"))
        '((native_buffer_capability 0 "")
          (studio_owner_map 6 "mmap")
          (studio_owner_unmap 2 "munmap"))))

(defn launch-render-adaptive-check (form)
    (if (eq? (at form 1) 'adaptive-enabled?)
        (let ((rewritten (launch-rewrite-exact form
                             '(= (length (layout-variant-keys layout-current)) 3)
                             '(studio-layout-adaptive-document? layout-current adaptive-keys))))
            (arm64-require (not (= form rewritten)) "Stock adaptive layout check changed")
            rewritten)
        form))

(defn launch-transcript-definitions (definitions assets?)
    (let ((scoped (if assets?
                      (map launch-console-retire-asset-session definitions)
                      definitions)))
        (if (launch-console-transcript?)
            (studio-transcript-lower-stock scoped)
            scoped)))

(defn launch-policy (forms production? assets? sparse? audit?)
    (if (launch-console-transcript?) (studio-transcript-check-stock forms) unit)
    (arm64-require (launch-defaults-match? forms '(def git-history-page-edges (list "" "")))
        "Studio Git history page-edge default changed")
    (arm64-require (launch-defaults-match? forms '(def layout-mode-override (quote auto)))
        "Studio layout-mode default changed")
    (arm64-require (launch-defaults-match? forms '(def layout-accessory-enabled true))
        "Studio layout-accessory default changed")
    (arm64-require (launch-defaults-match? forms '(def layout-preferences-path "ide/layout-preferences.lxd"))
        "Studio layout preferences path changed")
    (let ((macro-forms (if production? (launch-macro-forms) nil))
          (member (car (launch-renderer-declarations forms '(member?) "shared list")))
          (companions (arm64-workspace-verified-companion-rows forms)))
      (let ((layout-adaptive (map launch-render-adaptive-check (launch-renderer-declarations forms
                       '(tab-style layout-variant-keys adaptive-enabled? adaptive-variant
                         adaptive-compact? adaptive-bottom? adaptive-right? adaptive-chat?
                         layout-panel-record-match? layout-panel-preference layout-panel-size
                         adaptive-side-width adaptive-tool-width adaptive-both-fit? adaptive-sidebar?
                         adaptive-dock-tool? adaptive-dock-chat? adaptive-condition adaptive-button
                         layout-fragment? adaptive-tool-button adaptive-tool-group
                         execution-panel? execution-tabs execution-context) "adaptive layout"))))
      (let ((definitions (append (launch-ui-declarations forms) (launch-ui-request-declarations forms) (list member)
                       (launch-stock-companion-declarations companions "math.lxs" '(min max))
                       (launch-stock-companion-declarations companions "sequence.lxs" '(sequence-any? sequence-all?))
                       (launch-stock-companion-declarations companions "sequence.lxs" '(enumerate-step enumerate))
                       (if production?
                           (launch-editor-library companions)
                           nil)
                       (launch-renderer-declarations forms
                           '(git-lines git-result-lines git-patch-lines-step git-patch-lines
                             git-line-sign? git-pair-lines git-align-lines git-join-lines git-diff-palette
                             git-console git-diff-console git-split-view git-diff-view git-tab-title)
                            "diff dependencies")
                       (launch-renderer-declarations forms
                           '(git-conflict-console git-conflict-side git-conflict-view) "Git conflict")
                       (launch-renderer-declarations forms
                           '(git-entry-status git-conflict-status? git-entry-matches-filter?
                             git-filtered-files git-filter-controls) "changed-file filters")
                       (launch-renderer-declarations forms
                           '(git-file-list git-mode-button git-file-diff-title) "changed-file list")
                       (launch-renderer-declarations forms
                           '(git-valid-sha? git-history-paged? git-report-page-controls git-report-parts
                             git-history-short-id git-history-shortcut git-history-compare-controls
                             git-report-row git-report-view) "History")
                       (launch-renderer-declarations forms '(git-panel-body) "shared Git panel")
                       (launch-posix-path-declarations)
                       '((defn git-shell-quote (value) (studio-git-shell-quote value)))
                       (launch-renderer-declarations forms
                           '(git-command-trim-end git-command-terminate
                             git-at-root git-valid-file?) "Git workspace paths")
                       (launch-renderer-declarations forms
                           '(git-shell-run git-probe git-scan git-discover git-select-target git-status-command
                             git-read git-write git-submit git-network) "native Git action preparation")
                       (launch-git-tab-actions forms)
                       (launch-renderer-declarations forms
                           '(git-watch-command git-watch-visible? git-watch-row git-diff-workspace
                             git-file-fingerprint-command) "Git diff workspace")
                       (launch-renderer-declarations forms
                           '(layout-section layout-style-value layout-style-model layout-palette)
                            "layout style and palette")
                       (launch-layout-list-declarations)
                       (launch-renderer-declarations forms
                           '(layout-resize layout-sidebar-key layout-controls-key)
                            "layout section helpers")
                       (launch-renderer-declarations forms '(chat-controls) "chat controls")
                       (launch-renderer-declarations forms '(terminal-controls git-controls)
                            "terminal and Git controls")
                       layout-adaptive
                       (launch-renderer-declarations forms '(tab-button nav panel-tab)
                            "workspace navigation buttons")
                       (launch-renderer-declarations forms
                           '(ag-member? ag-all? ag-id? ag-coordinate? ag-command-name? ag-command? ag-commands)
                           "production agent profile primitives")
                       (launch-renderer-declarations forms '(ag-unique?) "production agent uniqueness")
                       (launch-renderer-declarations forms
                           '(ag-commands? ag-profile? ag-default ag-profiles ag-edges ag-ids ag-profile ag-edge? ag-targets)
                           "production agent registry access")
                       (launch-agent-reachability forms)
                       (launch-agent-validator forms)
                       (launch-wiki-declarations forms (not sparse?))
                       (launch-layout-preference-save forms)
                       '((defn host-text? (value) (string? value)))
                       (launch-renderer-declarations forms '(lxd-read) "layout data envelope")
                       (launch-layout-validation forms)
                       (launch-ui-actions forms)
                       (launch-memory-report forms)
                       (launch-explorer-leaves forms)
                       (launch-git-repository-actions forms)
                       (launch-git-compare-actions forms)
                       (launch-project-picker forms)
                       (if assets?
                           (read (text+ "(" (read-text-file "active-membership.lxs") "\n"
                                          (read-text-file "project-switch-cache.lxs") "\n)"))
                           nil)
                       (launch-project-data-actions forms)
                       (let ((plan (launch-project-plan forms)))
                           (append plan (launch-project-candidate-declarations plan)))
                       (read (text+ "(" (read-text-file "project-dependency.lxs") "\n)"))
                       (launch-project-properties forms)
                       (launch-project-creation forms assets?)
                       (launch-module-creation forms)
                       (launch-chat-local-actions forms)
                       (launch-chat-router forms)
                       (launch-git-editor-actions forms)
                       (map (fn (name) (launch-scalar-definition forms name))
                           '(git-admin-read git-admin-begin git-admin-current? git-admin-confirm
                             git-partial-hash-expression git-partial-snapshot-command git-partial-parse-hash
                             git-conflict-menu git-conflict-choices git-conflict-fingerprint git-conflict-snapshot
                             git-conflict-stage-number git-conflict-stage-line? git-conflict-current?
                             git-conflict-load-stage git-shell-body git-conflict-snapshot-result
                             git-conflict-load-worktree git-conflict-result git-conflict-guard
                             git-conflict-resolve git-conflict-manual git-conflict-event))
                       '((defn studio-git-partial-prefix-step (lines saved)
                            (if (null? lines) (reverse saved)
                                (if (text-prefix? (car lines) "@@ ") (reverse saved)
                                    (studio-git-partial-prefix-step (cdr lines) (cons (car lines) saved)))))
                         (defn git-partial-prefix-lines (lines)
                            (studio-git-partial-prefix-step lines nil)))
                       (map (fn (name) (launch-scalar-definition forms name))
                           '(git-selected-entry git-partial-ready? git-partial-refuse git-partial-menu
                             git-partial-reset git-partial-capture-target git-partial-target-current?
                             git-partial-flags git-partial-diff-command git-revert-file-menu git-partial-start
                             git-partial-body-line? git-partial-hunks-step git-partial-is-header?
                             git-partial-regular-metadata? git-partial-changed-line? git-partial-load
                             git-partial-find-number git-partial-pick-hunk git-partial-transform-line
                             git-partial-line-header git-partial-build-patch git-partial-guard git-partial-apply
                             git-partial-select git-revert-file-start git-revert-file-confirmation
                             git-revert-file-apply git-partial-result git-partial-command))
                       (launch-git-history-actions forms)
                       (launch-git-sequencer-actions forms)
                       (launch-git-dependency-actions forms)
                       (launch-git-origin-stash-actions forms)
                       (launch-git-admin-actions forms)
                       (read (text+ "(" (read-text-file "laxon.lxs") "\n)"))
                       (launch-github-api-actions forms)
                       (map (fn (name) (launch-scalar-definition forms name))
                           '(layout-try layout-discard layout-style-menu layout-mode-menu
                             layout-menu layout-command))
                       (launch-layout-designer-actions forms)
                       (launch-layout-designer-edits forms)
                       (read (text+ "(" (read-text-file "studio-device-actions.lxs") "\n)"))
                       (launch-renderer-declarations forms '(terminal-command) "native terminal routing")
                       (launch-stock-test-action forms)
                       (launch-chat-pin-action forms)
                       (launch-scalar-ir forms)
                       (let ((inspectors (read (text+ "(" (read-text-file "scalar-inspect.lxs") "\n)"))))
                           (if production?
                               (map (fn (form)
                                   (if (eq? (at form 1) 'host-meta-inspect)
                                       (cons 'defn (cons 'studio-scalar-meta-inspect (cdr (cdr form))))
                                       form)) inspectors)
                               inspectors))
                       (read (text+ "(" (read-text-file "scalar-file-build.lxs") "\n)"))
                       (let ((scalar (read (text+ "(" (read-text-file "scalar-run.lxs") "\n)"))))
                           (if production?
                               (map (fn (form)
                                   (if (eq? (at form 1) 'run-selected-mode)
                                       (launch-condition-selected-run-form form)
                                       (if (null? (launch-joint-run-bindings)) form
                                           (launch-joint-run-route form))))
                                   scalar)
                               scalar))
                       (launch-renderer-declarations forms '(ps-test-path ps-test-paths) "project test paths")
                       (let ((tests (read (text+ "(" (read-text-file "project-test.lxs") "\n)"))))
                           ; Preview has no compiled service selection catalogue.
                           (if production?
                               (if (launch-stock-project-module-set?)
                                   (launch-stock-linked-test-definitions tests)
                                   tests)
                               (map (fn (form)
                                   (if (eq? (at form 1) 'studio-native-test-word)
                                       '(defn studio-native-test-word (form) (studio-scalar-run-form form))
                                       form)) tests)))
                       (if production? (read (text+ "(" (read-text-file "test-explorer-discovery.lxs") "\n)")) nil)
                       (if production? (read (text+ "(" (read-text-file "test-explorer-named.lxs") "\n"
                           (read-text-file "test-explorer-run.lxs") "\n"
                           (read-text-file "test-explorer-policy.lxs") "\n"
                           (read-text-file "test-explorer-wire.lxs") "\n)")) nil)
                       (launch-app-policy)
                       (read (text+ "(" (read-text-file "project-export.lxs") "\n)"))
                       (if production?
                           (append (launch-native-assertion)
                               (launch-renderer-declarations (launch-promise-library)
                               (launch-promise-helpers) "stock promise library")
                               (list (launch-promise-budget-declaration))
                               (read (text+ "(" (read-text-file "lazy-sequences.lxs") "\n)"))
                               (read (text+ "(" (read-text-file "lazy-builder.lxs") "\n)")))
                           nil)
                       (if production?
                           (append (launch-boxed-selection-declarations)
                               (launch-condition-selected-helpers)
                               (launch-macro-declarations macro-forms)
                               (launch-renderer-declarations
                                   (read (text+ "(" (read-text-file "studio-runtime-worker.lxs") "\n)"))
                                   '(studio-runtime-worker-bindings studio-runtime-parallel)
                                   "Studio worker adapters"))
                           nil)
                       (if production? (append (launch-runtime-route forms macro-forms)
                                               (if assets? (launch-console-asset-adapters forms) nil)
                                               (launch-console-route forms assets?)
                                               (launch-runtime-debug forms)
                                               (read (text+ "(" (read-text-file "studio-runtime-test.lxs") "\n)"))
                                               (launch-renderer-declarations forms '(run-tests) "Tests action"))
                           '((defn studio-program-run-buffer (source)
                               (list false "Mixed Run requires the production Studio runtime" nil))))
                       (read (text+ "(" (read-text-file "native-task.lxs") "\n)"))
                       (if production? (launch-production-declarations forms assets?)
                           (launch-overlay-declarations (read (text+ "(" (read-text-file "entry.lxs") "\n)"))
                               (cons member layout-adaptive)))))
          (post-seed (append (launch-post-seed-forms forms)
                        (if production? (map (fn (name) (list 'def name nil)) (launch-promise-root-names)) nil)
                        (launch-macro-root-seeds macro-forms)
                        (if assets? '((def studio-console-asset-owner nil) (def studio-console-asset-project nil)
                                      (def studio-console-common-prototype nil)
                                      (def studio-console-runtime-roots nil)
                                      (def studio-project-switch-cache nil)) nil)
                        (if production? '((def studio-console-session nil) (def studio-debug-session nil) (def studio-debug-origin nil)
                                          (def studio-debug-source-points nil) (def studio-debug-removed-point nil)
                                          (def studio-debug-gutter-scope nil)
                                          (def studio-test-explorer-generation 0) (def studio-test-explorer-snapshot nil)) nil)
                        (if (if (launch-debug-compile-only?)
                                (not (launch-debug-compile-close-latch?)) false)
                            '((def studio-debug-compile-deferred-generation nil)) nil)
                        (if (launch-debug-compile-fixture?)
                            '((def studio-debug-compile-fixture-receipt nil)) nil)
                        (if (launch-debug-verified-activation?)
                            '((def studio-debug-verified-deferred nil)) nil)
                        (if (launch-project-linked-build?)
                            '((def studio-linked-build-options nil) (def studio-linked-build-cache-root nil)
                              (def studio-linked-build-cache nil)) nil)
                        '((def studio-asm-cache nil) (def studio-workspace-plan-cache nil) (def git-history-page-edges nil) (def layout-style-edit-key nil) (def layout-validation-cache nil)))))
      (let ((bindings (append '(("%studio-workspace-capability" 12)
                               ("%studio-interpreter-clock-capability" 12)
                               ("layout-mode-override" 11) ("layout-accessory-enabled" 11)
                               ("studio-entry" 11) ("adaptive-keys" 11) ("builtins" 11) ("chat-budget-expanded" 11) ("chat-token-budget" 11) ("chat-optimization-profile" 11) ("chat-agents" 11) ("chat-agent" 11) ("profile" 11) ("expanded-folders" 11) ("adaptive-destinations" 11) ("git-target" 11) ("layout-style-default" 11))
                    (if production? '(("%studio-phase-reader-capability" 12)
                                      ("%studio-interpreter-owned-clock-capability" 12)) nil)
                    (if (launch-console-transcript?) '(("%studio-transcript-capability" 12)) nil)
                    (launch-owned-service-bindings)
                    (launch-joint-run-bindings)
                    (launch-bindings (arm64-workspace-first-defs forms))
                    (launch-bindings post-seed)
                    '(("layout-embedded-source" 11)))))
      (let ((runtime (if production? (launch-runtime-assembly forms macro-forms assets?) ""))
            (entry (arm64-boxed-entry-definition definitions "studio-entry" nil))
            (helpers (launch-helpers-with-private
                        (launch-transcript-definitions
                            (cond
                                ((launch-project-named-native-run?) (project-profile-select-boxed definitions true))
                                ((launch-project-compile-only?) (project-compile-only-select-boxed definitions))
                                ((launch-stock-project-module-set?)
                                    (launch-stock-compact-build-definitions
                                        (launch-stock-project-module-set-definitions
                                            (launch-project-streaming-freshness definitions))))
                                (else definitions))
                            assets?) bindings
                        (append (launch-scalar-groups)
                            '((studio-refactor-closed-body studio-refactor-closed-expression)
                              (laxon-field laxon-value laxon-collection-next laxon-collection)
                              (laxon-write-field laxon-write-collection laxon-write-value)
                              (ld-collect-rows ld-collect-row-children)
                              (ld-canvas ld-canvas-children)
                              (studio-ld-transform studio-ld-transform-child studio-ld-transform-children)
                              (studio-ld-move-error ld-conditional-child? ld-drop-target?)
                              (ps-order-deps-in ps-visit-in)
                            (studio-project-candidate-read studio-project-candidate-listed-sources
                             studio-project-candidate-source-paths studio-project-candidate-deps
                             studio-project-candidate-record studio-project-candidate-order
                             studio-project-candidate-visit studio-project-candidate-plan))
                            (if (launch-move-preview-replay?)
                                '((rf-move-values? rf-move-call? rf-move-value?))
                                nil)
                            (if production?
                                (list '(git-watch-command git-file-fingerprint-command) '(ps-tree-entry ps-tree) '(g-wiki %g-wiki-open-resolved)
                                    '(diagnostic-walk-expression diagnostic-walk-children diagnostic-walk-if
                                      diagnostic-walk-call diagnostic-let-entries diagnostic-walk-let)
                                    '(diagnostic-snapshot-form-barrier? diagnostic-snapshot-barrier-rows?)
                                    (launch-production-renderer-group)
                                    (launch-macro-names)
                                    (launch-boxed-selection-group)
                                    (map (fn (decl) (at decl 1))
                                        (filter (fn (decl)
                                            (let ((name (text+ (at decl 1))))
                                                (if (text-prefix? name "alien-") true
                                                    (text-prefix? name "studio-alien-"))))
                                            definitions)))
                                '((studio-scalar-run-source studio-native-run-source)
                                  (git-watch-command git-file-fingerprint-command) (g-wiki %g-wiki-open-resolved))))
                        (if production?
                            (append '(%studio-debug-reset-frame-with)
                                (launch-debug-verified-helpers)
                                (if (launch-debug-compile-only?)
                                    (append '(%studio-debug-runtime-with-native-backend %studio-debug-compile-only-backend)
                                            (launch-debug-fixture-helpers))
                                    nil)
                                (filter (fn (name) (text-prefix? (text+ name) "%li-")) (launch-macro-names)))
                            nil))))
        (let ((targets (car helpers)))
          (arm64-require (null? (at entry 2)) "studio-entry must take zero arguments")
          (text+
              (launch-studio-owner-storage)
              (launch-record-apply)
              (launch-private-restart)
              (if production? (launch-worker-runtime sparse? audit?) "")
              (if assets?
                  (if (launch-owned-console-assets?)
                      (text+ (arm64-studio-owned-console-assets-platform)
                             (launch-runtime-export 'studio-console-eval-owned-assets
                                 "laxis_aot_studio_console_eval_asset_owned" targets))
                      (launch-console-asset-trampoline))
                  "")
              (if (launch-console-transcript?) (arm64-emit-studio-transcript-adapter
                    (text+ "(" (read-text-file "transcript-adapter.lxs") "\n)")) "")
              (if (launch-debug-compile-only?)
                  (do
                      (arm64-require (null? (filter (fn (row)
                          (if (< 2166 (at row 2)) (< (at row 2) 2171) false)) targets))
                          "Compile-only Debug bridge label overlaps a Studio helper")
                      (if (launch-debug-compile-close-latch?)
                          (arm64-debug-compile-boxed-close-latch-targets 2167 2168 2170)
                          (arm64-debug-compile-boxed-targets 2167 2168 2169 2170))) "")
              (if (launch-debug-verified-activation?)
                  (do
                      (arm64-require (null? (filter (fn (row)
                          (if (< 2175 (at row 2)) (< (at row 2) 2199) false)) targets))
                          "Verified Debug bridge label overlaps a Studio helper")
                      (text+ (arm64-debug-compile-boxed-targets 2176 2177 2179 2180)
                             (arm64-debug-compile-boxed-poll-target 2178)
                             (arm64-debug-verified-boxed-targets
                                 '((2181 0) (2182 1) (2183 2) (2184 3) (2185 4) (2186 9) (2187 5) (2188 6) (2189 7) (2190 -1) (2191 -1) (2192 -1) (2193 -1) (2194 -1) (2195 -1) (2196 -1) (2197 -1) (2198 -1))))) "")
              (if (launch-debug-compile-fixture?)
                  (do
                      (arm64-require (null? (filter (fn (row)
                          (if (< 2170 (at row 2)) (< (at row 2) 2173) false)) targets))
                          "Debug data fixture bridge label overlaps a Studio helper")
                      (text+ (arm64-debug-compile-boxed-poll-target 2171)
                             ".text\n.p2align 2\n.Llinked_boxed_2172:\n    b laxis_reader_debug_studio_fixture_boxed_copy\n"))
                  "")
              runtime
              (launch-post-seed-assembly post-seed)
              (launch-origin-assembly forms bindings)
              (launch-git-target-assembly forms bindings)
              (launch-adaptive-keys-assembly forms)
              (launch-layout-style-default-assembly forms)
              (launch-builtins-assembly forms)
              (launch-chat-budget-expanded-assembly forms bindings)
              (launch-chat-settings-assembly forms bindings)
              (launch-agent-startup-assembly forms bindings targets)
              (launch-project-profile-assembly forms bindings targets)
              (launch-condition-selected-run-alias targets)
              (launch-stock-project-module-set-alias targets)
              (if (launch-project-linked-build?)
                  (let ((root (arm64-boxed-target 'ps-root targets)))
                      (arm64-require (not (null? root)) "Linked Build requires the committed ps-root")
                      (arm64-require (null? (filter (fn (row) (= (at row 2) 2166)) targets))
                          "Linked Build label overlaps a Studio helper")
                      (text+ ".text\n.global laxis_project_profile_current_root\n"
                          ".hidden laxis_project_profile_current_root\n"
                          ".set laxis_project_profile_current_root,.Llinked_boxed_" (at root 2) "\n"
                          ".Llinked_boxed_2166:\n"
                          "    stp x29,x30,[sp,#-16]!\n"
                          "    bl laxis_project_linked_build_boxed\n"
                          "    ldp x29,x30,[sp],#16\n"
                          "    cmp x0,#0\n    csel x0,xzr,x0,lt\n    ret\n"))
                  "")
              (if production?
                  (do
                      (arm64-require (null? (filter (fn (row) (= (at row 2) 2164)) targets))
                          "Compiler BigInt octets label overlaps another helper")
                      (arm64-require (null? (filter (fn (row) (= (at row 2) 2165)) targets))
                          "Compiler float bits label overlaps another helper")
                      (text+ ".text\n.Llinked_boxed_2164:\n"
                          "    b laxis_reader_boxed_compile_bigint_entry\n"
                          ".Llinked_boxed_2165:\n"
                          "    b laxis_reader_boxed_compile_float_entry\n"))
                  "")
              (launch-explorer-root-assembly forms bindings 'expanded-folders 2060 "laxis_aot_studio_expanded_folders_value")
              (launch-explorer-root-assembly forms bindings 'adaptive-destinations 2061 "laxis_aot_studio_adaptive_destinations_value")
              (arm64-standalone-reader-unit (read (text+ "(" (read-text-file "launch.lxs") "\n)"))
                  '((launch_first 3 "laxis_studio_launch_first")
                    (launch_post_seed 1 "laxis_aot_activate_studio_post_seed")
                    (launch_services 6 "laxis_studio_launch_services")
                    (launch_preferences 2 "laxis_studio_launch_preferences")
                    (launch_entry 2 "laxis_studio_launch_entry")
                    (launch_report 4 "laxis_studio_launch_report")))
              (at helpers 1)
              (cond
                  ((launch-project-named-native-run?) (at (project-profile-picked-boxed-targets targets true) 1))
                  ((launch-project-compile-only?) (at (project-compile-only-picked-boxed-targets targets) 1))
                  (else ""))
              (arm64-boxed-linked-entry-with-state
                  (cons 'defn (cons 'studio-launch-entry (cdr (cdr entry)))) 0 targets bindings)
              ".text\n.global laxis_aot_studio_entry\n.hidden laxis_aot_studio_entry\n"
              ".type laxis_aot_studio_entry,%function\n.set laxis_aot_studio_entry,.Llinked_boxed_0\n"
              (if production?
                  (text+ (launch-runtime-export 'studio-render-view "laxis_aot_studio_render_view" targets)
                         (launch-runtime-export 'studio-wiki-build-tables "laxis_aot_studio_wiki_build_tables" targets)
                         (launch-runtime-export 'studio-wiki-lookup-tables "laxis_aot_studio_wiki_lookup_tables" targets)
                         (launch-runtime-export 'studio-compile-selection-source "laxis_aot_studio_compile_selection" targets)
                         (launch-runtime-export 'studio-selection-native-preview "laxis_aot_studio_emit_selection" targets)
                         (launch-runtime-export (if (launch-joint-call-task?)
                                                    'studio-closed-task-joint-preview 'studio-boxed-virtual-timer-preview)
                             "laxis_aot_studio_emit_closed_task" targets)
                         (launch-runtime-export 'studio-voice-preview "laxis_aot_studio_voice_preview" targets)
                         (launch-runtime-export 'studio-structural-edit "laxis_aot_studio_structural_edit" targets)
                         (launch-runtime-export 'studio-live-diagnostics-request "laxis_aot_studio_live_diagnostics" targets)
                         (launch-runtime-export 'studio-refactor-function-request "laxis_aot_studio_extract_function" targets)
                         (launch-runtime-export 'studio-test-explorer-discovery "laxis_aot_studio_test_explorer_discovery" targets)
                         (launch-runtime-export 'studio-test-explorer-retain "laxis_aot_studio_test_explorer_retain" targets)
                         (launch-runtime-export 'studio-test-explorer-run "laxis_aot_studio_test_explorer_run" targets)
                         (launch-runtime-export 'studio-test-explorer-forget "laxis_aot_studio_test_explorer_forget" targets)) "")
              (launch-dispatch definitions bindings targets)))))))))
(defn emit (profile asset-mode sparse-queue-mode sparse-audit-mode)
    (let ((forms (read (text+ "(" (read-text-file "studio.lxs") "\n)"))))
        (list true (text+
            (arm64-standalone-reader-unit (read (text+ "(" (read-text-file "policy.lxs") "\n)")) nil)
            (arm64-workspace-seed forms)
            (seed-scan-policy) (seed-publish-policy)
            (if (< 0 (read profile)) (text+ (arm64-workspace-first-state forms) (arm64-workspace-companion-assembly forms) (stage-policy)) "")
            (if (< 1 (read profile)) (text+ (launch-circular-cons (eq? (read asset-mode) true)) (launch-policy forms (= (read profile) 3) (eq? (read asset-mode) true) (eq? (read sparse-queue-mode) true) (read sparse-audit-mode))) "")))))

LXS
} > compiler.lxs
pending=$(mktemp -- "$(dirname -- "$out")/.laxis-seed-assembly.XXXXXXXX")
if [[ $mixed_worker_only == true ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-mixed-worker-only > "$pending"
else
    "$bootstrap" call-task "$work/compiler.lxs" emit "$profile" "$assets" "$sparse_queue" "$sparse_audit" > "$pending"
fi
test -s "$pending"
# Preserve sed's old final-line rule without storing a second full seed.
if tail -n 1 -- "$pending" | grep -aqx '[[:space:]]*'; then
    last_bytes=$(tail -n 1 -- "$pending" | wc -c)
    seed_bytes=$(wc -c < "$pending")
    (( last_bytes > 0 && last_bytes <= seed_bytes )) || exit 2
    truncate -s "$((seed_bytes - last_bytes))" -- "$pending"
else
    scan_status=("${PIPESTATUS[@]}")
    (( scan_status[0] == 0 && scan_status[1] == 1 )) || exit 2
fi
if [[ $assets == true ]]; then
    cat console-asset-decoder.S console-asset-reader.S >> "$pending"
fi
if (( profile>=2 )) && [[ $mixed_worker_only == false ]]; then
    # Append the exact staged compiler input as length-delimited readonly
    # data. Do not retain an incbin dependency on a deleted temporary file.
    cat >> "$pending" <<'ASM'
.text
.global laxis_aot_studio_source_view
.hidden laxis_aot_studio_source_view
.type laxis_aot_studio_source_view,%function
laxis_aot_studio_source_view:
    adrp x0, .Lstudio_source_bytes
    add x0, x0, :lo12:.Lstudio_source_bytes
    adrp x1, .Lstudio_source_length
    ldr x1, [x1, :lo12:.Lstudio_source_length]
    ret
.size laxis_aot_studio_source_view, .-laxis_aot_studio_source_view
.pushsection .rodata.laxis_studio_source,"a",%progbits
.Lstudio_source_bytes:
ASM
    LC_ALL=C od -v -An -tu1 -w24 -- studio.lxs |
        LC_ALL=C awk 'NF { printf "    .byte %s", $1; for (i=2;i<=NF;i++) printf ",%s",$i; printf "\n" }' >> "$pending"
    cat >> "$pending" <<'ASM'
.Lstudio_source_end:
    .p2align 3
.Lstudio_source_length:
    .quad .Lstudio_source_end - .Lstudio_source_bytes
.popsection
.text
.global laxis_aot_studio_wiki_source_view
.hidden laxis_aot_studio_wiki_source_view
.type laxis_aot_studio_wiki_source_view,%function
laxis_aot_studio_wiki_source_view:
    cbz x0, .Lwiki_entries_view
    cmp x0, #1
    b.ne .Lwiki_invalid_view
    adrp x0, .Lwiki_terms_data
    add x0, x0, :lo12:.Lwiki_terms_data
    adrp x1, .Lwiki_terms_size
    ldr x1, [x1, :lo12:.Lwiki_terms_size]
    ret
.Lwiki_entries_view:
    adrp x0, .Lwiki_entries_data
    add x0, x0, :lo12:.Lwiki_entries_data
    adrp x1, .Lwiki_entries_size
    ldr x1, [x1, :lo12:.Lwiki_entries_size]
    ret
.Lwiki_invalid_view:
    mov x0, #0
    mov x1, #0
    ret
.size laxis_aot_studio_wiki_source_view, .-laxis_aot_studio_wiki_source_view
ASM
    if (( profile == 3 )) && [[ $sparse_queue == false ]]; then
        wiki_repo=$(git -C "$root" rev-parse --show-toplevel)
        wiki_commit=$(git -C "$wiki_repo" rev-parse --verify HEAD^{commit})
        [[ $wiki_commit =~ ^[0-9a-f]{64}$ ]] || { echo "Invalid Wiki build provenance" >&2; exit 2; }
    fi
    for part in entries terms; do
        if (( profile == 3 )) && [[ $sparse_queue == false ]]; then
            input="lib/wiki-$part.lxd"
            meta=$(git -C "$wiki_repo" ls-tree --format='%(objectmode) %(objecttype)' "$wiki_commit" -- "$input")
            [[ $meta == '100644 blob' && -f "$wiki_repo/$input" && ! -L "$wiki_repo/$input" ]] ||
                { echo "Missing or nonregular build-owned Wiki input: $input" >&2; exit 2; }
            object=$(git -C "$wiki_repo" rev-parse --verify "$wiki_commit:$input")
            git -C "$wiki_repo" cat-file blob "$object" > "wiki-$part.lxd"
            [[ $(git -C "$wiki_repo" hash-object --stdin < "wiki-$part.lxd") == "$object" ]] &&
                cmp -s -- "wiki-$part.lxd" "$wiki_repo/$input" ||
                { echo "Wiki input differs from verified build snapshot: $input" >&2; exit 2; }
        else
            "$bootstrap" call-task "$work/compiler.lxs" wiki-asset "$part" > "wiki-$part.lxd"
            # call-task appends exactly one newline after its returned string.
            truncate -s -1 "wiki-$part.lxd"
        fi
        size=$(wc -c < "wiki-$part.lxd")
        (( size > 0 && size <= 262144 )) || { echo "Wiki catalogue size limit: $part" >&2; exit 2; }
        printf '.pushsection .rodata.laxis_wiki,"a",%%progbits\n.Lwiki_%s_data:\n' "$part" >> "$pending"
        LC_ALL=C od -v -An -tu1 -w24 -- "wiki-$part.lxd" |
            LC_ALL=C awk 'NF { printf "    .byte %s", $1; for (i=2;i<=NF;i++) printf ",%s",$i; printf "\n" }' >> "$pending"
        printf '.Lwiki_%s_end:\n.p2align 3\n.Lwiki_%s_size:\n.quad .Lwiki_%s_end - .Lwiki_%s_data\n.popsection\n' \
            "$part" "$part" "$part" "$part" >> "$pending"
    done
fi
# Append the build-owned collection entry only to the rooted Console profile.
# Its private labels live outside the stock compiler's allocation lanes.
if [[ $retained_console_roots == true ]]; then
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
            standalone-reader-backend closed-source-units closed-library-set closed-callbacks closed-startup \
            closed-boxed-startup boxed-gc-lowering boxed-gc-profile boxed-gc-root-plan studio-retained-heap-collector; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        if [[ $retained_console_collect == true ]]; then
            cat -- "$managed/arm64-studio-retained-heap-dispatch.lxs"; printf '\n'
        fi
        cat <<'LXS'
(defn emit-retained-heap-dispatch (path)
    (list true (arm64-studio-retained-heap-dispatch
        (read (text+ "(" (read-text-file path) "\n)")))))
(defn emit-retained-heap-companion (rooted request)
    (list true
        (arm64-studio-retained-heap-collector
            (read (text+ "(" (read-text-file rooted) "\n" (read-text-file request) "\n)")))))
LXS
    } > "$work/retained-heap-compiler.lxs"
    "$bootstrap" call-task "$work/retained-heap-compiler.lxs" emit-retained-heap-companion \
        "$root/android-runtime/native_heap_collect_rooted.lxs" \
        "$root/android-runtime/native_heap_collect_request.lxs" >> "$pending"
    if [[ $retained_console_collect == true ]]; then
        "$bootstrap" call-task "$work/retained-heap-compiler.lxs" emit-retained-heap-dispatch \
            "$root/android-runtime/native_retained_console_heap_dispatch.lxs" >> "$pending"
    fi
fi
# Android Clang consumes the production seed directly as assembly. Reject
# preprocessor directives (including digraph/trigraph spellings), C block
# comments and line splices that could hide them, and assembler file inputs.
# A grep I/O error is also a build failure. No second seed copy is created.
if (( profile == 3 )); then
    unsafe='^[[:space:]]*(#|%:|\?\?=)|/\*|(\\|\?\?/)[[:space:]]*$|(^|[;:])[[:space:]]*\.(include|incbin)([[:space:]]|$)'
    scan=0
    LC_ALL=C grep -Enm1 -- "$unsafe" "$pending" >&2 || scan=$?
    if (( scan != 1 )); then
        echo 'Production Studio seed is not self-contained assembly' >&2
        exit 2
    fi
fi
mv -fT -- "$pending" "$out"
pending=
