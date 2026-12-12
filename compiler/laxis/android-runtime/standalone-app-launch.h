#ifndef LAXIS_ANDROID_STANDALONE_APP_LAUNCH_H
#define LAXIS_ANDROID_STANDALONE_APP_LAUNCH_H
#include "standalone-app-reply.h"

struct laxis_app_bytes { const unsigned char *data; uint64_t length; };
/* Calls the fixed build-owned app entry in a fresh arena. No callback,
 * workspace, platform API or evaluator can be supplied by the app. */
int64_t laxis_native_app_render(struct laxis_app_bytes event,struct laxis_app_bytes argument,
    struct laxis_app_bytes previous,struct laxis_app_wire *out);
#endif
