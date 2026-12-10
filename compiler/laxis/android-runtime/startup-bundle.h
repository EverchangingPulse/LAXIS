#ifndef LAXIS_ANDROID_STARTUP_BUNDLE_H
#define LAXIS_ANDROID_STARTUP_BUNDLE_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum laxis_startup_row_kind {
    LAXIS_STARTUP_ENTRY=1,
    LAXIS_STARTUP_IMAGE=2,
    LAXIS_STARTUP_COMPANION=3
};

struct laxis_startup_row {
    int64_t kind;
    const unsigned char *path;
    int64_t path_length;
    const unsigned char *data;
    int64_t data_length;
};

struct laxis_image_span {
    int64_t tag;
    int64_t first;
    int64_t end;
};

struct laxis_image_spans {
    struct laxis_image_span *records;
    int64_t capacity;
    int64_t count;
};

/* The first catalogue is immutable build-owned data, not caller policy.
 * All supplied storage must be live, disjoint from the output and bounded.
 * Success projects structural records only; it confers no execution right. */
int64_t laxis_android_match_and_frame_bundle(const struct laxis_startup_row *trusted,
    int64_t trusted_count, const struct laxis_startup_row *candidate,
    int64_t candidate_count, struct laxis_image_spans *out);

/* Indices refer to the caller's still-live trusted bundle and span buffer.
 * Synthetic units are -2 Promise, -3 Sequence, -4 IR. Only load actions
 * set reference_row; -1 means no reference. The plan is NOT executable. */
struct laxis_startup_action {
    int64_t source_row;
    int64_t tag;
    int64_t body_span;
    int64_t detail_span;
    int64_t detail_count;
    int64_t reference_row;
};

struct laxis_startup_plan {
    struct laxis_startup_action *actions;
    int64_t capacity;
    int64_t count;
};

int64_t laxis_android_stage_startup_plan(const struct laxis_startup_row *trusted,
    int64_t trusted_count, const struct laxis_startup_row *candidate,
    int64_t candidate_count, struct laxis_image_spans *frames,
    struct laxis_startup_plan *out);

/* Only available when linked to the optional build-owned catalogue archive.
 * The caller cannot select trusted bytes and success still grants no execution. */
int64_t laxis_android_stage_owned_startup_plan(const struct laxis_startup_row *candidate,
    int64_t candidate_count, struct laxis_image_spans *frames, struct laxis_startup_plan *out);

#ifdef __cplusplus
}
static_assert(sizeof(laxis_startup_row)==40 && sizeof(laxis_image_spans)==24 && sizeof(laxis_image_span)==24);
#else
_Static_assert(sizeof(struct laxis_startup_row)==40 && sizeof(struct laxis_image_spans)==24 &&
    sizeof(struct laxis_image_span)==24, "ARM64 startup bundle ABI");
#endif
#endif
