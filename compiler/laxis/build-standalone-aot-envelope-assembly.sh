#!/usr/bin/env bash
# Offline-only compiler invocation; the resulting reader has no C++ dependency.
set -euo pipefail
profile=envelope
if [[ ${1:-} == --boxed-link ]]; then profile=boxed-link; shift; fi
if [[ ${1:-} == --boxed-isolated-candidate-stage ]]; then profile=boxed-isolated-candidate-stage; shift; fi
if [[ ${1:-} == --boxed-isolated-candidate-restart-stage ]]; then profile=boxed-isolated-candidate-restart-stage; shift; fi
if [[ ${1:-} == --boxed-candidate-studio-runtime-abi ]]; then profile=boxed-candidate-studio-runtime-abi; shift; fi
indexed_timers=no
compiler_catalogue=no
candidate_events=no
candidate_joint=no
if [[ ${1:-} == --boxed-candidate-joint-restart-callable-abi ]]; then profile=boxed-restart-abi; compiler_catalogue=yes; candidate_joint=restart-values; shift; fi
if [[ ${1:-} == --boxed-candidate-joint-restart-abi ]]; then profile=boxed-restart-abi; compiler_catalogue=yes; candidate_joint=restart; shift; fi
if [[ ${1:-} == --boxed-candidate-joint-abi ]]; then profile=boxed-restart-abi; compiler_catalogue=yes; candidate_joint=yes; shift; fi
if [[ ${1:-} == --boxed-candidate-joint-callable-abi ]]; then profile=boxed-restart-abi; compiler_catalogue=yes; candidate_joint=values; shift; fi
if [[ ${1:-} == --boxed-candidate-event-values-abi ]]; then profile=boxed-restart-abi; compiler_catalogue=yes; candidate_events=values; shift; fi
if [[ ${1:-} == --boxed-candidate-events-abi ]]; then profile=boxed-restart-abi; compiler_catalogue=yes; candidate_events=yes; shift; fi
candidate_timers=no
candidate_timer_aliases=no
if [[ ${1:-} == --boxed-candidate-timer-aliases-abi ]]; then profile=boxed-restart-abi; compiler_catalogue=yes; candidate_timer_aliases=yes; shift; fi
if [[ ${1:-} == --boxed-candidate-timers-abi ]]; then profile=boxed-restart-abi; compiler_catalogue=yes; candidate_timers=yes; shift; fi
if [[ ${1:-} == --boxed-candidate-compiler-abi ]]; then profile=boxed-restart-abi; compiler_catalogue=yes; shift; fi
if [[ ${1:-} == --boxed-indexed-timers-abi ]]; then profile=boxed-restart-abi; indexed_timers=yes; shift; fi
if [[ ${1:-} == --boxed-restart-abi ]]; then profile=boxed-restart-abi; shift; fi
if [[ ${1:-} == --compiled-cli ]]; then profile=compiled-cli; shift; fi
compiled_cli_emitter=emit
if [[ ${1:-} == --compiled-cli-joint-run ]]; then profile=compiled-cli; compiled_cli_emitter=emit-joint-closed-task; shift; fi
if [[ ${1:-} == --closed-library-verify ]]; then profile=closed-library-verify; shift; fi
if [[ ${1:-} == --closed-library-activation ]]; then profile=closed-library-activation; shift; fi
if [[ ${1:-} == --closed-library-worker-data ]]; then profile=closed-library-worker-data; shift; fi
if [[ ${1:-} == --debug-compile-owner-data ]]; then profile=debug-compile-owner-data; shift; fi
if [[ ${1:-} == --debug-compile-owner-verified-data ]]; then profile=debug-compile-owner-verified-data; shift; fi
if [[ ${1:-} == --debug-compile-owner-retained-activation-data ]]; then profile=debug-compile-owner-retained-activation-data; shift; fi
if [[ ${1:-} == --debug-compile-owner-probe ]]; then profile=debug-compile-owner-probe; shift; fi
if [[ ${1:-} == --debug-compile-owner-activation-probe ]]; then profile=debug-compile-owner-activation-probe; shift; fi
if [[ ${1:-} == --debug-compile-owner-canonical-probe ]]; then profile=debug-compile-owner-canonical-probe; shift; fi
if [[ ${1:-} == --debug-compile-owner-receipt-probe ]]; then profile=debug-compile-owner-receipt-probe; shift; fi
if [[ ${1:-} == --debug-compile-owner-retained-activation-probe ]]; then profile=debug-compile-owner-retained-activation-probe; shift; fi
if [[ ${1:-} == --debug-compile-owner-boxed-receipt-probe ]]; then profile=debug-compile-owner-boxed-receipt-probe; shift; fi
if [[ ${1:-} == --debug-compile-owner-close-latch ]]; then profile=debug-compile-owner-close-latch; shift; fi
if [[ ${1:-} == --debug-compile-owner-close-latch-probe ]]; then profile=debug-compile-owner-close-latch-probe; shift; fi
if [[ ${1:-} == --debug-compile-worker-data ]]; then profile=debug-compile-worker-data; shift; fi
if [[ ${1:-} == --debug-compile-worker-probe ]]; then profile=debug-compile-worker-probe; shift; fi
if [[ ${1:-} == --closed-library-package-data ]]; then profile=closed-library-package-data; shift; fi
if [[ ${1:-} == --closed-library-owner ]]; then profile=closed-library-owner; shift; fi
if [[ ${1:-} == --studio-apk-cli ]]; then profile=studio-apk-cli; shift; fi
if [[ ${1:-} == --standalone-app-jni ]]; then profile=standalone-app-jni; shift; fi
if [[ ${1:-} == --standalone-app-session-jni ]]; then profile=standalone-app-session-jni; shift; fi
if [[ ${1:-} == --standalone-app-session-jni-test ]]; then profile=standalone-app-session-jni-test; shift; fi
starter_jni=no
if [[ ${1:-} == --studio-starter-jni ]]; then profile=studio-jni; starter_jni=yes; shift; fi
if [[ ${1:-} == --studio-preview-starter-jni ]]; then profile=studio-preview-jni; starter_jni=yes; shift; fi
if [[ ${1:-} == --studio-jni ]]; then profile=studio-jni; shift; fi
if [[ ${1:-} == --studio-preview-jni ]]; then profile=studio-preview-jni; shift; fi
if [[ ${1:-} == --studio-apk-asset-capture ]]; then profile=studio-apk-asset-capture; shift; fi
if [[ ${1:-} == --studio-sdk-asset-owner ]]; then profile=studio-sdk-asset-owner; shift; fi
if [[ ${1:-} == --studio-git-local-refs ]]; then profile=studio-git-local-refs; shift; fi
if [[ ${1:-} == --git-index-v2-proof ]]; then profile=git-index-v2-proof; shift; fi
if [[ ${1:-} == --git-loose-object-proof ]]; then profile=git-loose-object-proof; shift; fi
if [[ ${1:-} == --git-staged-proof ]]; then profile=git-staged-proof; shift; fi
if [[ ${1:-} == --git-pack-index-proof ]]; then profile=git-pack-index-proof; shift; fi
if [[ ${1:-} == --git-packed-object-proof ]]; then profile=git-packed-object-proof; shift; fi
if [[ ${1:-} == --git-delta-proof ]]; then profile=git-delta-proof; shift; fi
if [[ ${1:-} == --git-pack-catalogue-proof ]]; then profile=git-pack-catalogue-proof; shift; fi
if [[ ${1:-} == --git-pack-lookup-proof ]]; then profile=git-pack-lookup-proof; shift; fi
if [[ ${1:-} == --git-stage-object-proof ]]; then profile=git-stage-object-proof; shift; fi
if [[ ${1:-} == --git-staged-v2-proof ]]; then profile=git-staged-v2-proof; shift; fi
if [[ ${1:-} == --git-object-format-proof ]]; then profile=git-object-format-proof; shift; fi
if [[ ${1:-} == --git-staged-reply-proof ]]; then profile=git-staged-reply-proof; shift; fi
if [[ ${1:-} == --git-staged-cli-owner ]]; then profile=git-staged-cli-owner; shift; fi
if [[ ${1:-} == --git-staged-reply-decoder-proof ]]; then profile=git-staged-reply-decoder-proof; shift; fi
if [[ ${1:-} == --git-staged-scope-proof ]]; then profile=git-staged-scope-proof; shift; fi
if (( $# != 2 )); then echo "Usage: $0 [--boxed-link|--boxed-restart-abi|--boxed-isolated-candidate-stage|--compiled-cli|--compiled-cli-joint-run|--closed-library-package-data|--debug-compile-worker-data|--debug-compile-worker-probe|--debug-compile-owner-data|--debug-compile-owner-verified-data|--debug-compile-owner-retained-activation-data|--debug-compile-owner-probe|--debug-compile-owner-activation-probe|--debug-compile-owner-close-latch|--debug-compile-owner-close-latch-probe|--closed-library-worker-data|--closed-library-verify|--closed-library-activation|--studio-apk-cli|--standalone-app-jni|--standalone-app-session-jni|--standalone-app-session-jni-test|--closed-library-owner|--studio-jni|--studio-preview-jni|--studio-apk-asset-capture|--studio-sdk-asset-owner|--studio-git-local-refs|--git-index-v2-proof|--git-loose-object-proof|--git-staged-proof|--git-pack-index-proof|--git-packed-object-proof|--git-delta-proof|--git-pack-catalogue-proof|--git-pack-lookup-proof|--git-stage-object-proof|--git-staged-v2-proof|--git-object-format-proof|--git-staged-reply-proof|--git-staged-cli-owner|--git-staged-reply-decoder-proof|--git-staged-scope-proof] LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2; exit 2; fi
if [[ ${1:-} == --git-loose-object-proof ]]; then profile=git-loose-object-proof; shift; fi
if [[ ${1:-} == --git-index-v2-proof ]]; then profile=git-index-v2-proof; shift; fi
if [[ ${1:-} == --git-loose-object-proof ]]; then profile=git-loose-object-proof; shift; fi
bootstrap=$(realpath "$1")
out=$(realpath -m "$2")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    if [[ $profile == boxed-restart-abi || $profile == boxed-isolated-candidate-stage || $profile == boxed-isolated-candidate-restart-stage || $profile == boxed-candidate-studio-runtime-abi ]]; then
        for unit in closed-source-units closed-callbacks closed-startup closed-boxed-startup; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/integrated/boxed-restart-link-plan.lxs"
        cat -- "$managed/arm64-boxed-restart-abi-emitter.lxs"
        cat -- "$managed/arm64-owned-event-emitter.lxs"
    elif [[ $profile == compiled-cli ]]; then
        cat -- "$managed"/arm64-{closed-library-owner,closed-library-lowering,closed-library-package,studio-library-cli,closed-library-worker,studio-argv-cli,compiled-cli}-emitter.lxs
        cat -- "$managed"/arm64-studio-{sdk-asset-owner,git-local-refs}-emitter.lxs
    elif [[ $profile == standalone-app-session-jni-test ]]; then
        cat -- "$root/tests_standalone_app_session_jni.lxs"
    elif [[ $profile == standalone-app-jni || $profile == standalone-app-session-jni ]]; then
        cat -- "$managed/arm64-standalone-app-jni-emitter.lxs"
    elif [[ $profile == studio-jni || $profile == studio-preview-jni ]]; then
        cat -- "$managed/arm64-standalone-app-jni-emitter.lxs" "$managed/arm64-studio-jni-emitter.lxs"
    elif [[ $profile == studio-apk-cli ]]; then
        cat -- "$managed/arm64-studio-apk-loopback-emitter.lxs"
    elif [[ $profile == closed-library-worker-data ]]; then
        cat -- "$managed/arm64-closed-library-worker-emitter.lxs"
    elif [[ $profile == closed-library-package-data ]]; then
        cat -- "$managed"/arm64-{closed-library-owner,closed-library-lowering,closed-library-package}-emitter.lxs
    elif [[ $profile == debug-compile-worker-data || $profile == debug-compile-worker-probe ]]; then
        cat -- "$managed"/arm64-{closed-library-owner,closed-library-lowering,closed-library-package,debug-compile-worker}-emitter.lxs
    elif [[ $profile == debug-compile-owner-* ]]; then
        cat -- "$managed"/arm64-{closed-library-owner,closed-library-lowering,closed-library-package,debug-compile-worker}-emitter.lxs
        cat -- "$managed/arm64-worker-cleanup-pump-abi.lxs"
        if [[ $profile == debug-compile-owner-close-latch* ]]; then
            cat -- "$managed/arm64-debug-compile-close-latch-emitter.lxs"
        fi
        if [[ $profile == debug-compile-owner-retained-activation-probe ]]; then
            cat -- "$managed/arm64-debug-compile-boxed-bridge-emitter.lxs"
        fi
    elif [[ $profile == closed-library-owner ]]; then
        cat -- "$managed/arm64-closed-library-owner-emitter.lxs"
    elif [[ $profile == studio-apk-asset-capture ]]; then
        cat -- "$managed/arm64-studio-apk-asset-capture-emitter.lxs"
    elif [[ $profile == git-pack-catalogue-proof ]]; then
        cat -- "$managed"/arm64-{studio-sdk-asset-owner,git-pack-catalogue}-emitter.lxs
    elif [[ $profile == git-delta-proof ]]; then
        cat -- "$managed/arm64-git-delta-emitter.lxs"
    elif [[ $profile == git-object-format-proof ]]; then
        cat -- "$managed"/arm64-{studio-sdk-asset-owner,git-object-format}-emitter.lxs
    elif [[ $profile == git-staged-scope-proof ]]; then
        cat -- "$managed"/arm64-{studio-sdk-asset-owner,git-staged-scope}-emitter.lxs
    elif [[ $profile == git-staged-reply-decoder-proof ]]; then
        cat -- "$managed"/arm64-{studio-sdk-asset-owner,git-staged-reply-decoder}-emitter.lxs
    elif [[ $profile == git-staged-reply-proof || $profile == git-staged-cli-owner ]]; then
        cat -- "$managed"/arm64-{studio-sdk-asset-owner,git-pack-index,git-loose-fixture,git-staged-reply}-emitter.lxs
    elif [[ $profile == git-staged-v2-proof ]]; then
        cat -- "$managed"/arm64-{studio-sdk-asset-owner,git-pack-index,git-loose-fixture}-emitter.lxs
    elif [[ $profile == git-pack-index-proof || $profile == git-packed-object-proof || $profile == git-pack-lookup-proof || $profile == git-stage-object-proof ]]; then
        cat -- "$managed"/arm64-{studio-sdk-asset-owner,git-pack-index}-emitter.lxs
    elif [[ $profile == git-loose-object-proof || $profile == git-staged-proof ]]; then
        cat -- "$managed"/arm64-{studio-sdk-asset-owner,git-loose-fixture}-emitter.lxs
    elif [[ $profile == git-index-v2-proof ]]; then
        cat -- "$managed"/arm64-{studio-sdk-asset-owner,git-index-fixture}-emitter.lxs
    elif [[ $profile == studio-git-local-refs ]]; then
        cat -- "$managed"/arm64-studio-{sdk-asset-owner,git-local-refs}-emitter.lxs
    elif [[ $profile == studio-sdk-asset-owner ]]; then
        cat -- "$managed/arm64-studio-sdk-asset-owner-emitter.lxs"
    elif [[ $profile == closed-library-activation ]]; then
        cat -- "$managed/arm64-closed-library-activation-emitter.lxs"
    elif [[ $profile == closed-library-verify ]]; then
        echo '(defn emit (src) (list true (arm64-standalone-reader-unit (read src) (quote ((native_buffer_capability 0 ""))))))'
    elif [[ $profile == boxed-link ]]; then
        echo '(defn emit (src) (list true (arm64-standalone-reader-unit (read src) (quote ((native_buffer_capability 0 "") (boxed_envelope_status 2 "laxis_reader_aot_envelope_status"))))))'
    else
        echo '(defn emit (src) (list true (arm64-standalone-reader-unit (read src) (quote ((aot_byte 2 "laxis_aot_byte") (aot_emit_span 4 "laxis_aot_emit_span"))))))'
    fi
} > compiler.lxs
source="$root/standalone-runtime/studio-aot-envelope.lxs"
if [[ $profile == compiled-cli ]]; then
    cat "$root"/android-runtime/studio-compiled-cli{,-output,-task}.lxs > cli.lxs
    if [[ $compiled_cli_emitter != emit ]]; then cat "$root/android-runtime/studio-compiled-cli-joint-task.lxs" >> cli.lxs; fi
    source="$work/cli.lxs"
fi
if [[ $profile == studio-apk-cli ]]; then
    cat "$root"/android-runtime/studio-apk-{loopback,cli,export-plan}.lxs > apk-cli.lxs
    source="$work/apk-cli.lxs"
fi
if [[ $profile == closed-library-package-data ]]; then
    cat "$root"/android-runtime/native_closed_library_{envelope,owner,lowering,package}.lxs > library-data.lxs
    source="$work/library-data.lxs"
fi
if [[ $profile == debug-compile-owner-* ]]; then
    cat "$root"/android-runtime/native_closed_library_{envelope,owner,lowering,package}.lxs \
        "$root/android-runtime/native_debug_compile_worker.lxs" > debug-owner-worker.lxs
    cat "$root"/android-runtime/native_debug_compile_{owner,verified_copy}.lxs > debug-owner.lxs
    if [[ $profile == debug-compile-owner-close-latch* ]]; then
        cat "$root/android-runtime/native_debug_compile_close_latch.lxs" >> debug-owner.lxs
    fi
    if [[ $profile == debug-compile-owner-verified-data || $profile == debug-compile-owner-retained-activation-data ]]; then
        cat "$root/android-runtime/native_debug_canonical_owner.lxs" \
            "$root/android-runtime/native_debug_verified_data_owner.lxs" >> debug-owner.lxs
        sed -n '/^(defn debug_box_owner_call /q;p' \
            "$root/android-runtime/native_debug_compile_boxed_bridge.lxs" >> debug-owner.lxs
        cat "$root/android-runtime/native_debug_verified_boxed_bridge.lxs" >> debug-owner.lxs
    fi
    if [[ $profile == debug-compile-owner-retained-activation-data ]]; then
        cat "$root/android-runtime/native_debug_verified_activation.lxs" \
            "$root/android-runtime/native_debug_boxed_activation.lxs" >> debug-owner.lxs
    fi
    if [[ $profile == debug-compile-owner-probe || $profile == debug-compile-owner-activation-probe ||
          $profile == debug-compile-owner-canonical-probe || $profile == debug-compile-owner-receipt-probe || $profile == debug-compile-owner-boxed-receipt-probe || $profile == debug-compile-owner-retained-activation-probe ]]; then
        cat "$root/standalone-proof/debug-compile-owner-probe.lxs" >> debug-owner.lxs
        if [[ $profile == debug-compile-owner-activation-probe ]]; then
            cat "$root/standalone-proof/debug-compile-owner-activation-probe.lxs" >> debug-owner.lxs
        else
            printf '\n(defn debug_owner_probe_after_close ((copy :i64) (canonical :i64) (size :i64)) :i64 0)\n' >> debug-owner.lxs
        fi
        if [[ $profile == debug-compile-owner-canonical-probe || $profile == debug-compile-owner-receipt-probe || $profile == debug-compile-owner-boxed-receipt-probe || $profile == debug-compile-owner-retained-activation-probe ]]; then
            cat "$root/android-runtime/native_debug_canonical_owner.lxs" \
                "$root/standalone-proof/debug-compile-owner-canonical-probe.lxs" >> debug-owner.lxs
        fi
        if [[ $profile == debug-compile-owner-receipt-probe || $profile == debug-compile-owner-boxed-receipt-probe || $profile == debug-compile-owner-retained-activation-probe ]]; then
            cat "$root/android-runtime/native_debug_verified_data_owner.lxs" \
                "$root/standalone-proof/debug-compile-owner-receipt-probe.lxs" >> debug-owner.lxs
        fi
        if [[ $profile == debug-compile-owner-retained-activation-probe ]]; then
            sed -n '/^(defn debug_box_owner_call /q;p' \
                "$root/android-runtime/native_debug_compile_boxed_bridge.lxs" >> debug-owner.lxs
            cat "$root/android-runtime/native_debug_verified_boxed_bridge.lxs" \
                "$root/android-runtime/native_debug_verified_activation.lxs" \
                "$root/android-runtime/native_debug_boxed_activation.lxs" \
                "$root/standalone-proof/debug-compile-owner-retained-activation-probe.lxs" >> debug-owner.lxs
        fi
        if [[ $profile == debug-compile-owner-boxed-receipt-probe ]]; then
            sed -n '/^(defn debug_box_owner_call /q;p' \
                "$root/android-runtime/native_debug_compile_boxed_bridge.lxs" >> debug-owner.lxs
            cat "$root/android-runtime/native_debug_verified_boxed_bridge.lxs" \
                "$root/standalone-proof/debug-compile-owner-boxed-receipt-probe.lxs" >> debug-owner.lxs
        fi
    elif [[ $profile == debug-compile-owner-close-latch-probe ]]; then
        cat "$root/standalone-proof/debug-compile-close-latch-probe.lxs" >> debug-owner.lxs
    fi
    source="$work/debug-owner.lxs"
fi
if [[ $profile == debug-compile-worker-data || $profile == debug-compile-worker-probe ]]; then
    cat "$root"/android-runtime/native_closed_library_{envelope,owner,lowering,package}.lxs \
        "$root/android-runtime/native_debug_compile_worker.lxs" > debug-worker.lxs
    if [[ $profile == debug-compile-worker-probe ]]; then
        cat "$root/standalone-proof/debug-compile-worker-probe.lxs" >> debug-worker.lxs
    fi
    source="$work/debug-worker.lxs"
fi
if [[ $profile == closed-library-owner ]]; then
    cat "$root"/android-runtime/native_closed_library_{envelope,owner}.lxs > library.lxs
    source="$work/library.lxs"
fi
if [[ $profile == studio-apk-asset-capture ]]; then
    cat "$root"/android-runtime/{native_request_sha256,studio-apk-asset-capture}.lxs > apk-asset-capture.lxs
    source="$work/apk-asset-capture.lxs"
fi
if [[ $profile == git-staged-scope-proof ]]; then
    cat "$root"/android-runtime/{native_git_staged_reply_decoder,native_git_staged_scope}.lxs \
        "$root/standalone-proof/git-staged-scope-fixture.lxs" > git-staged-scope.lxs
    source="$work/git-staged-scope.lxs"
fi
if [[ $profile == git-staged-reply-decoder-proof ]]; then
    cat "$root/android-runtime/native_git_staged_reply_decoder.lxs" \
        "$root/standalone-proof/git-staged-reply-decoder-fixture.lxs" > git-staged-reply-decoder.lxs
    source="$work/git-staged-reply-decoder.lxs"
fi
if [[ $profile == git-object-format-proof ]]; then
    cat "$root"/android-runtime/{native_request_sha256,native_git_sha1,studio-git-ref-descriptor,native_git_index_v2,native_git_index_owner,native_git_object_format}.lxs \
        "$root/standalone-proof/git-object-format-fixture.lxs" > git-object-format.lxs
    source="$work/git-object-format.lxs"
fi
if [[ $profile == git-pack-catalogue-proof ]]; then
    cat "$root"/android-runtime/{native_request_sha256,native_git_sha1,studio-git-ref-descriptor,native_git_index_v2,native_git_index_owner,native_git_pack_catalogue}.lxs \
        "$root/standalone-proof/git-pack-catalogue-fixture.lxs" > git-pack-catalogue.lxs
    source="$work/git-pack-catalogue.lxs"
fi
if [[ $profile == git-delta-proof ]]; then
    cat "$root"/android-runtime/{studio-git-ref-descriptor,native_git_object_inflate,native_git_delta}.lxs \
        "$root/standalone-proof/git-delta-fixture.lxs" > git-delta.lxs
    source="$work/git-delta.lxs"
fi
if [[ $profile == git-pack-index-proof || $profile == git-packed-object-proof || $profile == git-pack-lookup-proof || $profile == git-stage-object-proof || $profile == git-staged-v2-proof || $profile == git-staged-reply-proof ]]; then
    cat "$root"/android-runtime/{native_request_sha256,native_git_sha1,studio-git-ref-descriptor,native_git_index_v2,native_git_index_owner,native_git_pack_index_v2,native_git_pack_index_owner,native_git_pack_binding}.lxs > git-pack-index.lxs
    if [[ $profile == git-packed-object-proof || $profile == git-pack-lookup-proof || $profile == git-stage-object-proof || $profile == git-staged-v2-proof || $profile == git-staged-reply-proof ]]; then
        cat "$root"/android-runtime/{native_git_object_inflate,native_git_packed_object,native_git_delta,native_git_packed_delta}.lxs "$root/standalone-proof/git-packed-object-fixture.lxs" > git-pack-decoder.lxs
    else
        cat "$root/standalone-proof/git-pack-index-fixture.lxs" >> git-pack-index.lxs
    fi
    if [[ $profile == git-pack-lookup-proof || $profile == git-stage-object-proof || $profile == git-staged-v2-proof || $profile == git-staged-reply-proof ]]; then
        cat "$root"/android-runtime/{native_git_pack_catalogue,native_git_pack_lookup}.lxs \
            "$root/standalone-proof/git-pack-lookup-fixture.lxs" > git-pack-lookup.lxs
        if [[ $profile == git-stage-object-proof || $profile == git-staged-v2-proof || $profile == git-staged-reply-proof ]]; then
            cat "$root"/android-runtime/{native_git_loose_object,native_git_stage_object_owner}.lxs \
                "$root/standalone-proof/git-stage-object-fixture.lxs" > git-stage-object.lxs
        fi
    fi
    source="$work/git-pack-index.lxs"
fi
if [[ $profile == git-staged-v2-proof || $profile == git-staged-reply-proof ]]; then
    cat "$root"/android-runtime/{studio-git-ref-model,native_git_blob_compare,native_git_staged_head,native_git_staged_tree,native_git_staged_compare,native_git_staged_abi_v2}.lxs \
        "$root"/standalone-proof/{git-loose-object-fixture,git-staged-fixture,git-staged-v2-fixture}.lxs > git-staged-v2.lxs
fi

if [[ $profile == git-staged-reply-proof ]]; then
    cat "$root"/android-runtime/{native_git_object_format,native_git_staged_reply}.lxs \
        "$root/standalone-proof/git-staged-reply-fixture.lxs" > git-staged-reply.lxs
fi

if [[ $profile == git-staged-cli-owner ]]; then
    # Fixed release owner; no proof units, alternate mains or mutation hooks.
    cat "$root"/android-runtime/{native_request_sha256,native_git_sha1,studio-git-ref-descriptor,native_git_index_v2,native_git_index_owner,native_git_pack_index_v2,native_git_pack_index_owner,native_git_pack_binding}.lxs > git-pack-index.lxs
    cat "$root"/android-runtime/{native_git_object_inflate,native_git_packed_object,native_git_delta,native_git_packed_delta}.lxs > git-pack-decoder.lxs
    cat "$root"/android-runtime/{native_git_pack_catalogue,native_git_pack_lookup}.lxs > git-pack-lookup.lxs
    cat "$root"/android-runtime/{native_git_loose_object,native_git_stage_object_owner}.lxs > git-stage-object.lxs
    cat "$root"/android-runtime/{studio-git-ref-model,native_git_blob_compare,native_git_staged_head,native_git_staged_tree,native_git_staged_compare,native_git_staged_abi_v2}.lxs > git-staged-v2.lxs
    cat "$root"/android-runtime/{native_git_object_format,native_git_staged_reply,studio-git-local-staged-cli}.lxs > git-staged-reply.lxs
    source="$work/git-pack-index.lxs"
fi

if [[ $profile == git-staged-proof ]]; then
    cat "$root"/android-runtime/{native_request_sha256,native_git_sha1,studio-git-ref-descriptor,native_git_index_v2,native_git_index_owner,native_git_object_inflate,native_git_loose_object,native_git_staged_abi_v1}.lxs > git-staged-core.lxs
    cat "$root"/android-runtime/{studio-git-ref-model,native_git_blob_compare,native_git_staged_head,native_git_staged_tree,native_git_staged_compare}.lxs \
        "$root"/standalone-proof/{git-loose-object-fixture,git-staged-fixture}.lxs > git-staged.lxs
    source="$work/git-staged.lxs"
fi
if [[ $profile == git-loose-object-proof ]]; then
    cat "$root"/android-runtime/{native_request_sha256,native_git_sha1,studio-git-ref-descriptor,native_git_index_v2,native_git_object_inflate,native_git_loose_object}.lxs \
        "$root/standalone-proof/git-loose-object-fixture.lxs" > git-loose-object.lxs
    source="$work/git-loose-object.lxs"
fi
if [[ $profile == git-index-v2-proof ]]; then
    cat "$root"/android-runtime/{native_request_sha256,native_git_sha1,studio-git-ref-descriptor,native_git_index_v2,native_git_index_owner,native_git_blob_compare}.lxs \
        "$root"/standalone-proof/{git-index-v2-fixture,git-raw-blob-fixture}.lxs > git-index-v2.lxs
    source="$work/git-index-v2.lxs"
fi
if [[ $profile == studio-git-local-refs ]]; then
    cat "$root"/android-runtime/studio-git-ref-{descriptor,model,files}.lxs > git-local-refs.lxs
    source="$work/git-local-refs.lxs"
fi
if [[ $profile == studio-sdk-asset-owner ]]; then
    cat "$root"/android-runtime/{native_request_sha256,studio-apk-asset-capture,studio-sdk-asset-owner}.lxs > sdk-asset-owner.lxs
    source="$work/sdk-asset-owner.lxs"
fi
if [[ $profile == closed-library-activation ]]; then
    cat "$root"/android-runtime/native_closed_library_{envelope,activation}.lxs > library.lxs
    source="$work/library.lxs"
fi
if [[ $profile == closed-library-verify ]]; then source="$root/android-runtime/native_closed_library_envelope.lxs"; fi
if [[ $profile == boxed-link ]]; then source="$root/android-runtime/native_boxed_relocations.lxs"; fi
if [[ $profile == boxed-isolated-candidate-stage || $profile == boxed-isolated-candidate-restart-stage ]]; then
    stage_entry=emit-with-isolated-candidate-stage
    if [[ $profile == boxed-isolated-candidate-restart-stage ]]; then stage_entry=emit-with-isolated-candidate-restart-stage; fi
    "$bootstrap" call-task "$work/compiler.lxs" "$stage_entry" \
        "$root/android-runtime/native_boxed_restart_imports.lxs" \
        "$root/android-runtime/native_boxed_restart_image.lxs" > generated.S
elif [[ $profile == closed-library-worker-data ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-library-worker \
        "$(printf '(%s\n)' "$(cat "$root/android-runtime/native_closed_library_worker.lxs")")" \
        "$(printf '(%s\n)' "$(cat "$root/android-runtime/native_closed_library_activation.lxs")")" > generated.S
elif [[ $profile == closed-library-package-data ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-package-data "($(cat "$source")
)" > generated.S
elif [[ $profile == debug-compile-owner-* ]]; then
    entry=emit-debug-compile-owner
    case "$profile" in
        debug-compile-owner-verified-data) entry=emit-debug-compile-owner-verified-data ;;
        debug-compile-owner-retained-activation-data) entry=emit-debug-compile-owner-retained-activation-data ;;
        debug-compile-owner-probe) entry=emit-debug-compile-owner-probe ;;
        debug-compile-owner-activation-probe) entry=emit-debug-compile-owner-activation-probe ;;
        debug-compile-owner-canonical-probe) entry=emit-debug-compile-owner-canonical-probe ;;
        debug-compile-owner-receipt-probe) entry=emit-debug-compile-owner-receipt-probe ;;
        debug-compile-owner-retained-activation-probe) entry=emit-debug-compile-owner-retained-activation-probe ;;
        debug-compile-owner-boxed-receipt-probe) entry=emit-debug-compile-owner-boxed-receipt-probe ;;
        debug-compile-owner-close-latch) entry=emit-debug-compile-close-latch ;;
        debug-compile-owner-close-latch-probe) entry=emit-debug-compile-close-latch-probe ;;
    esac
    "$bootstrap" call-task "$work/compiler.lxs" "$entry" "($(cat "$work/debug-owner-worker.lxs")
)" "($(cat "$root/android-runtime/native_debug_compile_transport.lxs")
)" "($(cat "$source")
)" > generated.S
elif [[ $profile == debug-compile-worker-data || $profile == debug-compile-worker-probe ]]; then
    entry=emit-debug-compile-worker
    if [[ $profile == debug-compile-worker-probe ]]; then entry=emit-debug-compile-worker-probe; fi
    "$bootstrap" call-task "$work/compiler.lxs" "$entry" "($(cat "$source")
)" > generated.S
elif [[ $profile == boxed-candidate-studio-runtime-abi ]]; then
    cat "$managed"/arm64-{require,bits,relative}.lxs \
        "$root/integrated"/boxed-restart-{link-plan,text-words}.lxs \
        "$root/integrated/boxed-closure-catalogue.lxs" > candidate-catalogue.lxs
    "$bootstrap" call-task "$work/compiler.lxs" emit-studio-candidate-runtime-abi \
        "$root/android-runtime/native_restart_scope.lxs" "$work/candidate-catalogue.lxs" \
        "$root/android-runtime/native_boxed_candidate_producer.lxs" \
        "$root/android-runtime/native_boxed_restart_activation.lxs" > generated.S
elif [[ $profile == boxed-restart-abi ]]; then
    cat "$managed"/arm64-{require,bits,relative}.lxs \
        "$root/integrated"/boxed-restart-{link-plan,text-words}.lxs > restart-producer.lxs
    resolver=emit-with-resolver
    if [[ $indexed_timers == yes ]]; then resolver=emit-with-indexed-resolver; fi
    producer="$root/android-runtime/native_boxed_restart_producer.lxs"
    activation="$root/android-runtime/native_boxed_restart_activation.lxs"
    if [[ $compiler_catalogue == yes ]]; then
        resolver=emit-with-catalogue-resolver
        if [[ $candidate_events == yes ]]; then resolver=emit-with-candidate-event-resolver; fi
        if [[ $candidate_timers == yes ]]; then resolver=emit-with-catalogue-timer-resolver; fi
        if [[ $candidate_timer_aliases == yes ]]; then resolver=emit-with-candidate-timer-alias-resolver; fi
        if [[ $candidate_joint == yes ]]; then resolver=emit-with-candidate-joint-resolver; fi
        if [[ $candidate_joint == restart-values ]]; then resolver=emit-with-candidate-joint-restart-values-resolver; fi
        if [[ $candidate_joint == restart ]]; then resolver=emit-with-candidate-joint-restart-resolver; fi
        if [[ $candidate_joint == values ]]; then resolver=emit-with-candidate-joint-values-resolver; fi
        if [[ $candidate_events == values ]]; then resolver=emit-with-candidate-event-value-resolver; fi
        cat "$root/integrated/boxed-closure-catalogue.lxs" >> restart-producer.lxs
        cat "$producer" "$root/android-runtime/native_boxed_candidate_producer.lxs" > candidate-producer.lxs
        producer="$work/candidate-producer.lxs"
        cat "$activation" > candidate-activation.lxs
        cat >> candidate-activation.lxs <<'LXS'
(defn bcaa_stock_page_mode () :i64 (boxed_run_page_mode))
(defn bcaa_stock_platform_span ((record :i64) (n :i64)) :i64 (boxed_run_platform_span record n))
LXS
        activation="$work/candidate-activation.lxs"
    fi
    "$bootstrap" call-task "$work/compiler.lxs" "$resolver" \
        "$root/android-runtime/native_restart_scope.lxs" \
        "$root/android-runtime/native_boxed_restart_abi.lxs" \
        "$root/android-runtime/native_boxed_restart_imports.lxs" \
        "$root/android-runtime/native_boxed_restart_image.lxs" \
        "$activation" \
        "$root/android-runtime/native_boxed_restart_scan.lxs" \
        "$work/restart-producer.lxs" "$producer" > generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-owned-event-runtime "($(cat "$root"/android-runtime/{event_registry,native_timer_event_layout,native_owned_event,native_owned_event_activation,native_disposable_services}.lxs)
)" >> generated.S
elif [[ $profile == standalone-app-session-jni-test ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-app-session-jni-fixture "($(cat "$root/tests_standalone_app_session_jni_calls.lxs")
)" > generated.S
elif [[ $profile == standalone-app-session-jni ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-app-session-jni \
        "($(cat "$root/android-runtime/standalone-app-jni.lxs")
)" "($(cat "$root/android-runtime/standalone-app-session-jni.lxs")
)" > generated.S
elif [[ $profile == standalone-app-jni ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-app-jni "$(printf '(%s\n)' "$(cat "$root/android-runtime/standalone-app-jni.lxs")")" > generated.S
elif [[ $starter_jni == yes && ( $profile == studio-jni || $profile == studio-preview-jni ) ]]; then
    preview='()'
    input='()'
    if [[ $profile == studio-preview-jni ]]; then
        preview=$(printf '(%s\n)' "$(cat "$root/android-runtime/studio-preview-jni-frame.lxs")")
        input=$(printf '(%s\n)' "$(cat "$root/android-runtime/studio-preview-jni-input.lxs")")
    fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-studio-starter-jni \
        "$(printf '(%s\n)' "$(cat "$root/android-runtime/studio-jni-transport.lxs")")" \
        "$(printf '(%s\n)' "$(cat "$root/android-runtime/studio-starter-jni.lxs")")" \
        "$preview" "$input" > generated.S
elif [[ $profile == studio-preview-jni ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-studio-preview-jni \
        "$(printf '(%s\n)' "$(cat "$root/android-runtime/studio-jni-transport.lxs")")" \
        "$(printf '(%s\n)' "$(cat "$root/android-runtime/studio-preview-jni-frame.lxs")")" \
        "$(printf '(%s\n)' "$(cat "$root/android-runtime/studio-preview-jni-input.lxs")")" > generated.S
elif [[ $profile == studio-jni ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-studio-jni "$(printf '(%s\n)' "$(cat "$root/android-runtime/studio-jni-transport.lxs")")" > generated.S
elif [[ $profile == studio-apk-cli ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-studio-apk-loopback "($(cat "$source")
)" > generated.S
elif [[ $profile == studio-apk-asset-capture ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-studio-apk-asset-capture "($(cat "$source")
)" > generated.S
elif [[ $profile == git-object-format-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-object-format-proof "($(cat "$source")
)" > generated.S
elif [[ $profile == git-pack-catalogue-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-pack-catalogue-proof "($(cat "$source")
)" > generated.S
elif [[ $profile == git-delta-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-delta-proof "($(cat "$source")
)" > generated.S
elif [[ $profile == git-pack-index-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-pack-index-v2-proof "($(cat "$source")
)" > generated.S
elif [[ $profile == git-staged-scope-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-staged-scope-proof "($(cat "$source")
)" > generated.S
elif [[ $profile == git-staged-reply-decoder-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-staged-reply-decoder-proof "($(cat "$source")
)" > generated.S
elif [[ $profile == git-staged-cli-owner ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-staged-cli-owner "($(cat "$source")
)" "($(cat "$work/git-pack-decoder.lxs")
)" "($(cat "$work/git-pack-lookup.lxs")
)" "($(cat "$work/git-stage-object.lxs")
)" "($(cat "$work/git-staged-v2.lxs")
)" "($(cat "$work/git-staged-reply.lxs")
)" > generated.S
elif [[ $profile == git-staged-reply-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-staged-reply-proof "($(cat "$source")
)" "($(cat "$work/git-pack-decoder.lxs")
)" "($(cat "$work/git-pack-lookup.lxs")
)" "($(cat "$work/git-stage-object.lxs")
)" "($(cat "$work/git-staged-v2.lxs")
)" "($(cat "$work/git-staged-reply.lxs")
)" > generated.S
elif [[ $profile == git-staged-v2-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-staged-v2-proof "($(cat "$source")
)" "($(cat "$work/git-pack-decoder.lxs")
)" "($(cat "$work/git-pack-lookup.lxs")
)" "($(cat "$work/git-stage-object.lxs")
)" "($(cat "$work/git-staged-v2.lxs")
)" > generated.S
elif [[ $profile == git-stage-object-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-stage-object-proof "($(cat "$source")
)" "($(cat "$work/git-pack-decoder.lxs")
)" "($(cat "$work/git-pack-lookup.lxs")
)" "($(cat "$work/git-stage-object.lxs")
)" > generated.S
elif [[ $profile == git-pack-lookup-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-pack-lookup-proof "($(cat "$source")
)" "($(cat "$work/git-pack-decoder.lxs")
)" "($(cat "$work/git-pack-lookup.lxs")
)" > generated.S
elif [[ $profile == git-packed-object-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-packed-object-proof "($(cat "$source")
)" "($(cat "$work/git-pack-decoder.lxs")
)" > generated.S
elif [[ $profile == git-staged-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-staged-proof "($(cat "$work/git-staged-core.lxs")
)" "($(cat "$source")
)" > generated.S
elif [[ $profile == git-loose-object-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-loose-object-proof "($(cat "$source")
)" > generated.S
elif [[ $profile == git-index-v2-proof ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-git-index-v2-proof "($(cat "$source")
)" > generated.S
elif [[ $profile == studio-git-local-refs ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-studio-git-local-refs "($(cat "$source")
)" > generated.S
elif [[ $profile == studio-sdk-asset-owner ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-studio-sdk-asset-owner "($(cat "$source")
)" > generated.S
else
    "$bootstrap" call-task "$work/compiler.lxs" "$compiled_cli_emitter" "($(cat "$source")
)" > generated.S
fi
if [[ $profile == compiled-cli ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-studio-argv-cli "$(printf '(%s\n)' "$(cat "$root/android-runtime/studio-argv-cli.lxs")")" >> generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-studio-library-cli "$(printf '(%s\n)' "$(cat \
        "$root"/android-runtime/native_closed_library_publish.lxs \
        "$root/android-runtime/studio-compiled-cli-library.lxs")")" > library-argv.S
    sed -E '/^\.global laxis_reader_studio_native_library_cli$/p;
        s/^\.global (laxis_reader_(library_|closed_library_|studio_native_library_cli))/\.hidden \1/' \
        library-argv.S >> generated.S
    "$bootstrap" call-task "$work/compiler.lxs" emit-library-worker-cli \
        "$(printf '(%s\n)' "$(cat "$root/android-runtime/studio-compiled-cli-library-run.lxs")")" > library-run-cli.S
    sed -E 's/^\.global (laxis_reader_(library_|closed_library_|studio_native_library_run_cli))/\.hidden \1/' \
        library-run-cli.S >> generated.S
fi
if [[ $profile == compiled-cli ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit-studio-git-local-refs-cli "$(printf '(%s\n)' "$(cat "$root"/android-runtime/studio-git-ref-{descriptor,model,files}.lxs)")" > git-local.S
    sed -E '/^\.global laxis_reader_studio_git_local_(branch|discover)_(command|cli)$/b; /^\.global laxis_reader_/d' git-local.S >> generated.S
fi
test -s generated.S
if [[ $profile == boxed-link || $profile == boxed-restart-abi ]]; then
    sed -E '/^\.global laxis_reader_boxed_run_(page_mode|platform_span|child|sealed|stage_and_call)$/d; /^\.global laxis_reader_boxed_/p; s/^\.global (laxis_reader_boxed_)/.hidden \1/; $ {/^[[:space:]]*$/d;}' generated.S > "$out"
elif [[ $profile == closed-library-activation || $profile == closed-library-owner ]]; then
    sed -E '/^\.global laxis_reader_closed_library_owner_(activate|plan_snapshot_set)$/p;
        s/^\.global (laxis_reader_(library_|closed_library_))/\.hidden \1/;
        $ {/^[[:space:]]*$/d;}' generated.S > "$out"
elif [[ $profile == closed-library-worker-data ]]; then
    sed -E '/^\.global laxis_reader_(closed_library_run_in_worker|library_activation_checked_name)$/p;
        s/^\.global (laxis_reader_)/.hidden \1/' generated.S > "$out"
elif [[ $profile == debug-compile-owner-retained-activation-data ]]; then
    sed -E '/^\.global laxis_reader_debug_(compile_owner_(open|submit|poll|stop|close)|compile_verified_boxed_(dispatch|activate)|verified_data_(take|activate))$/ {p;s/^\.global /.hidden /;b;};
        s/^\.global (laxis_reader_)/.hidden \1/' generated.S > "$out"
elif [[ $profile == debug-compile-owner-verified-data ]]; then
    # Linkable only within a trusted owner image. Do not export the raw
    # canonical lane, receipt slot, or memory ownership helpers.
    sed -E '/^\.global laxis_reader_debug_(compile_owner_(open|submit|poll|stop|close)|compile_verified_boxed_dispatch|verified_data_take)$/ {p;s/^\.global /.hidden /;b;};
        s/^\.global (laxis_reader_)/.hidden \1/' generated.S > "$out"
elif [[ $profile == debug-compile-owner-close-latch* ]]; then
    # The latch mode deliberately excludes legacy open, Stop and close.
    sed -E '/^\.global laxis_reader_debug_compile_owner_(open_deferred|submit|poll|copy|copy_verified|request_close)$/ {p;s/^\.global /.hidden /;b;};
        s/^\.global (laxis_reader_)/.hidden \1/' generated.S > "$out"
elif [[ $profile == debug-compile-owner-* ]]; then
    # Only the authenticated, compile-only host entry points are linkable.
    sed -E '/^\.global laxis_reader_debug_compile_owner_(open|submit|poll|copy|copy_verified|stop|close)$/ {p;s/^\.global /.hidden /;b;};
        s/^\.global (laxis_reader_)/.hidden \1/' generated.S > "$out"
elif [[ $profile == debug-compile-worker-data || $profile == debug-compile-worker-probe ]]; then
    # Only owner calls may link across objects, and even those are hidden.
    # The private copy of the package compiler coexists with the stock one.
    sed -E '/^\.global laxis_reader_debug_worker_(launch|poll|release|stop|reap)$/ {p;s/^\.global /.hidden /;b;};
        s/^\.global (laxis_reader_)/.hidden \1/' generated.S > "$out"
elif [[ $profile == closed-library-package-data ]]; then
    # Export only the private Debug entry and the existing CLI owner's calls.
    sed -E '/^\.global laxis_reader_(closed_library_owner_encode_(debug_text|snapshot_set)|closed_library_envelope_verify|library_envelope_(name_chars|basename|le32|same|disjoint)|library_package_(bytes|request_ok|map_size|compile))$/p;
        s/^\.global (laxis_reader_)/.hidden \1/' generated.S > "$out"
elif [[ $profile == studio-jni || $profile == studio-preview-jni ]]; then
    sed -E '/^\.global laxis_reader_sj_/p; s/^\.global (laxis_reader_sj_)/.hidden \1/; $ {/^[[:space:]]*$/d;}' generated.S > "$out"
elif [[ $profile == studio-apk-asset-capture ]]; then
    # Export only the typed row ABI. Raw path / shared SHA helpers stay local.
    sed -E '/^\.global laxis_reader_apk_asset_capture_plan(_row)?$/b; /^\.global laxis_reader_/d; $ {/^[[:space:]]*$/d;}' generated.S > "$out"
else
    sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
fi
