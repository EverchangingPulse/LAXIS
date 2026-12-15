#!/usr/bin/env bash
# Offline-only compiler invocation; the resulting reader has no C++ dependency.
set -euo pipefail
# Opt-in exact native codec replay, independent of Studio and the SDK APK.
if [[ ${1:-} == --png-rgb8-replay ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --png-rgb8-replay LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")" && pwd)
    bootstrap=$(realpath -- "$2")
    llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4")
    managed="$root/integrated/managed"
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cd "$work"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/standalone-proof/png-rgb8-replay-emitter.lxs"
    } > compiler.lxs
    sources="($(cat -- "$root"/standalone-runtime/{png-header,png-chunks,deflate-stored,deflate-fixed,deflate-dynamic,png-rgb8-unfilter,png-rgb8-decode}.lxs \
        "$root"/tests_native_{png_rgb8,deflate_stored,deflate_fixed,deflate_dynamic}.lxs \
        "$root/standalone-proof/png-rgb8-replay.lxs"))"
    "$bootstrap" call-task compiler.lxs emit-png-replay "$sources" \
        "$root"/tests_native_{png_rgb8,deflate_stored,deflate_fixed,deflate_dynamic}.lxd > replay.S
    "$llvm/aarch64-linux-android26-clang" -nostdlib -static \
        -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384,-e,_start replay.S -o replay.lxc
    "$llvm/llvm-readelf" -l -d replay.lxc > replay-elf.lxd
    if grep -Eq 'INTERP|NEEDED' replay-elf.lxd; then
        echo 'Unexpected dynamic runtime in PNG replay' >&2; exit 1
    fi
    status=0
    timeout 20 "$qemu" ./replay.lxc || status=$?
    if (( status != 0 )); then
        echo "Pure PNG/DEFLATE replay failed (one-based fixture index, or process status: $status)" >&2; exit "$status"
    fi
    echo 'PASS: exact pure ARM64 PNG and stored/fixed/dynamic DEFLATE fixtures'
    exit 0
fi
profile=stream
if [[ ${1:-} == --canvas-decoder || ${1:-} == --canvas-decoder-test || ${1:-} == --canvas-asset || ${1:-} == --canvas-asset-test || ${1:-} == --canvas-image-asset ]]; then
    profile=${1#--}
    shift
fi
if (( $# != 2 )); then
    echo "Usage: $0 [--canvas-decoder|--canvas-decoder-test|--canvas-asset|--canvas-asset-test|--canvas-image-asset] LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2
    exit 2
fi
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
    echo '(defn emit (src) (list true (arm64-standalone-reader-unit (read src) (quote ((ppm_byte 2 "laxis_aot_byte") (ppm_peek 1 "laxis_ppm_peek") (ppm_get 1 "laxis_ppm_get") (ppm_put 2 "laxis_ppm_put") (ppm_store_color 3 "laxis_ppm_store_color") (ppm_store_byte 3 "laxis_ppm_store_byte"))))))'
} > compiler.lxs
if [[ $profile == stream ]]; then
    "$bootstrap" call-task "$work/compiler.lxs" emit "($(cat "$root/standalone-runtime/ppm-codec.lxs")
)" > generated.S
elif [[ $profile == canvas-asset || $profile == canvas-asset-test || $profile == canvas-image-asset ]]; then
    cat >> compiler.lxs <<'LXS'
(defn emit-canvas-asset (src)
    (list true (arm64-standalone-reader-unit (read src)
        '((native_buffer_capability 0 "")
          (native_arena 1 "laxis_native_arena")
          (native_text_size 2 "laxis_native_text_size")
          (native_text_byte 3 "laxis_native_text_byte")
          (ss_project_name 4 "laxis_reader_ss_project_name")
          (ss_project_byte 1 "laxis_reader_ss_project_byte")
          (studio_asset_bytes 2 "laxis_native_studio_app_asset_bytes")
          (circular_session_words 1 "laxis_reader_circular_session_words")
          (canvas_ppm_scratch_ok 3 "laxis_reader_canvas_ppm_scratch_ok")
          (cc_field 4 "laxis_reader_cc_field")
          (canvas_valid 3 "laxis_reader_canvas_valid")
          (canvas_packed_width 3 "laxis_reader_canvas_packed_width")
          (pairs_text_base 2 "laxis_reader_pairs_text_base")
          (ordered_store_slot 7 "laxis_reader_ordered_store_slot")
          (canvas_from_ppm 4 "laxis_reader_canvas_from_ppm")
          (canvas_make 5 "laxis_reader_canvas_make")
          (canvas_base 3 "laxis_reader_canvas_base")
          (canvas_png_allocate 1 "malloc")
          (canvas_png_release 1 "free")
          (canvas_png_text_data 2 "laxis_arena_text_view")
          (png_byte 2 "laxis_canvas_png_byte")
          (png_store_byte 3 "laxis_canvas_png_store")
          (deflate_byte 2 "laxis_canvas_png_byte")
          (deflate_store_byte 3 "laxis_canvas_png_store")
          (canvas_width 3 "laxis_reader_canvas_width")
          (canvas_height 3 "laxis_reader_canvas_height")
          (canvas_pixel_write 6 "laxis_reader_canvas_pixel_write")
          (canvas_pixel_read 5 "laxis_reader_canvas_pixel_read")))))
LXS
    cp "$root/android-runtime/native_canvas_ppm_asset.lxs" asset.lxs
    if [[ $profile == canvas-asset-test ]]; then
        printf '\n' >> asset.lxs
        cat "$root/tests_native_canvas_ppm_asset.lxs" >> asset.lxs
    fi
    if [[ $profile == canvas-image-asset ]]; then
        printf '\n' >> asset.lxs
        cat -- "$root"/standalone-runtime/{png-header,png-chunks,deflate-stored,deflate-fixed,deflate-dynamic,png-rgb8-unfilter,png-rgb8-decode}.lxs \
            "$root/android-runtime/native_canvas_png_asset.lxs" >> asset.lxs
    fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-canvas-asset "($(cat asset.lxs)
)" > generated.S
    if [[ $profile == canvas-image-asset ]]; then
        cat >> generated.S <<'ASM'
.text
.p2align 2
.hidden laxis_reader_canvas_load_image_asset
.hidden laxis_reader_canvas_png_asset_read
.hidden laxis_reader_canvas_png_asset_decode_loaded
.hidden laxis_canvas_png_byte
laxis_canvas_png_byte:
    ldrb w0,[x0,x1]
    ret
.hidden laxis_canvas_png_store
laxis_canvas_png_store:
    strb w2,[x0,x1]
    mov x0,#0
    ret
ASM
    fi
else
    cat >> compiler.lxs <<'LXS'
(defn ppm-canvas-reader-form? (form)
    (arm64-control-name-member? (at form 1)
        '(ppm_white ppm_skip not_lf ppm_token_end ppm_magic_body ppm_digits
          ppm_number ppm_separator ppm_size ppm_header_size ppm_decode_rgb)))

(defn emit-canvas (source)
    (list true (arm64-standalone-reader-unit
        (append (filter ppm-canvas-reader-form?
                    (read (text+ "(" (read-text-file "codec.lxs") "\n)")))
                (read (text+ "(" (read-text-file source) "\n)")))
        '((native_buffer_capability 0 "")
          (cc_arena_ok 2 "laxis_reader_cc_arena_ok")
          (native_text_size 2 "laxis_native_text_size")
          (native_text_byte 3 "laxis_native_text_byte")
          (canvas_width 3 "laxis_reader_canvas_width")
          (canvas_height 3 "laxis_reader_canvas_height")
          (canvas_make 5 "laxis_reader_canvas_make")
          (canvas_pixel_read 5 "laxis_reader_canvas_pixel_read")
          (canvas_pixel_write 6 "laxis_reader_canvas_pixel_write")
          (ppm_byte 2 "laxis_reader_canvas_ppm_byte")
          (ppm_peek 1 "laxis_reader_canvas_ppm_peek")
          (ppm_get 1 "laxis_reader_canvas_ppm_get")
          (ppm_store_color 3 "laxis_reader_canvas_ppm_store_color")))))
LXS
    cp "$root/standalone-runtime/ppm-codec.lxs" codec.lxs
    cp "$root/android-runtime/native_canvas_ppm.lxs" canvas.lxs
    if [[ $profile == canvas-decoder-test ]]; then
        printf '\n' >> canvas.lxs
        cat "$root/tests_native_canvas_ppm.lxs" >> canvas.lxs
    fi
    "$bootstrap" call-task "$work/compiler.lxs" emit-canvas canvas.lxs > generated.S
fi
test -s generated.S
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$out"
