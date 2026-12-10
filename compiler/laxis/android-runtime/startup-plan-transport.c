#include "startup-bundle.h"
#include <stddef.h>

struct plan_context {
    const struct laxis_startup_row *rows;
    int64_t row_count;
    const unsigned char *image;
    int64_t image_size;
    const struct laxis_image_spans *frames;
    struct laxis_startup_plan *out;
    unsigned char seen[133];
};

extern int64_t laxis_reader_startup_stage_plan(struct plan_context *);
extern int64_t laxis_unit_0_startup_plan_capacity_valid(int64_t);

__attribute__((visibility("hidden"))) int64_t laxis_startup_plan_word(
        const struct plan_context *ctx, int64_t field) {
    switch (field) {
        case 0: return (intptr_t)ctx->rows;
        case 1: return ctx->row_count;
        case 2: return (intptr_t)ctx->image;
        case 3: return ctx->image_size;
        case 4: return ctx->frames->count;
        default: return -1;
    }
}

__attribute__((visibility("hidden"))) int64_t laxis_startup_plan_span(
        const struct plan_context *ctx, int64_t index, int64_t field) {
    if (index < 0 || index >= ctx->frames->count) return -1;
    const struct laxis_image_span *p=ctx->frames->records+index;
    switch (field) {
        case 0: return p->tag;
        case 1: return p->first;
        case 2: return p->end;
        default: return -1;
    }
}

__attribute__((visibility("hidden"))) int64_t laxis_startup_plan_mark(
        struct plan_context *ctx, int64_t slot) {
    const int64_t index=slot < 0 ? ctx->row_count-2-slot : slot;
    if (index < 0 || index >= (int64_t)sizeof ctx->seen || ctx->seen[index]) return -1;
    ctx->seen[index]=1;
    return 0;
}

__attribute__((visibility("hidden"))) int64_t laxis_startup_plan_append(
        struct plan_context *ctx, int64_t row, int64_t tag, int64_t body,
        int64_t detail, int64_t count, int64_t reference) {
    struct laxis_startup_plan *out=ctx->out;
    if (out->count >= out->capacity) return -1;
    out->actions[out->count++]=(struct laxis_startup_action){row,tag,body,detail,count,reference};
    return 0;
}

int64_t laxis_android_stage_startup_plan(const struct laxis_startup_row *trusted,
        int64_t trusted_count, const struct laxis_startup_row *candidate,
        int64_t candidate_count, struct laxis_image_spans *frames,
        struct laxis_startup_plan *out) {
    if (frames) frames->count=0;
    if (!out) return -23;
    out->count=0;
    if (!out->actions || !laxis_unit_0_startup_plan_capacity_valid(out->capacity)) return -23;
    const int64_t matched=laxis_android_match_and_frame_bundle(trusted,trusted_count,
        candidate,candidate_count,frames);
    if (matched) return matched;
    /* Use the build-owned bytes after the match, not the candidate copies. */
    struct plan_context ctx={trusted,trusted_count,trusted[1].data,
        trusted[1].data_length,frames,out,{0}};
    const int64_t status=laxis_reader_startup_stage_plan(&ctx);
    if (status) { frames->count=0; out->count=0; }
    return status;
}
