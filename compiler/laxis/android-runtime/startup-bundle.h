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

#ifdef __cplusplus
}
static_assert(sizeof(laxis_startup_row)==40 && sizeof(laxis_image_spans)==24 && sizeof(laxis_image_span)==24);
#else
_Static_assert(sizeof(struct laxis_startup_row)==40 && sizeof(struct laxis_image_spans)==24 &&
    sizeof(struct laxis_image_span)==24, "ARM64 startup bundle ABI");
#endif
#endif
