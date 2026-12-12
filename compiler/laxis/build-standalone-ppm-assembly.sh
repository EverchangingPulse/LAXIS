#!/usr/bin/env bash
# Offline-only compiler invocation; the resulting reader has no C++ dependency.
set -euo pipefail
profile=stream
if [[ ${1:-} == --canvas-decoder || ${1:-} == --canvas-decoder-test ]]; then
    profile=${1#--}
    shift
fi
if (( $# != 2 )); then
    echo "Usage: $0 [--canvas-decoder|--canvas-decoder-test] LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY" >&2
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
