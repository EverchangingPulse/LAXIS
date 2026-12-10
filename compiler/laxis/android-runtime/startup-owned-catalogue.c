#include "startup-bundle.h"

extern const struct laxis_startup_row laxis_owned_startup_rows[];
extern const int64_t laxis_owned_startup_count;

int64_t laxis_android_stage_owned_startup_plan(const struct laxis_startup_row *candidate,
        int64_t candidate_count, struct laxis_image_spans *frames, struct laxis_startup_plan *out) {
    return laxis_android_stage_startup_plan(laxis_owned_startup_rows,laxis_owned_startup_count,
        candidate,candidate_count,frames,out);
}
