#ifndef LAXIS_ANDROID_STANDALONE_APP_LAUNCH_H
#define LAXIS_ANDROID_STANDALONE_APP_LAUNCH_H
#include "standalone-app-reply.h"

struct laxis_app_bytes { const unsigned char *data; uint64_t length; };
/* Calls the fixed build-owned app entry in a fresh arena. No callback,
 * workspace, platform API or evaluator can be supplied by the app. */
int64_t laxis_native_app_render(struct laxis_app_bytes event,struct laxis_app_bytes argument,
    struct laxis_app_bytes previous,struct laxis_app_wire *out);
#ifdef LAXIS_STANDALONE_SESSION_OWNER
/* Explicit owner: one independently installed app instance. The caller must
 * initialize the pointer to NULL and serialize creation/close with use.
 * No timer or captured value survives closing the owner. The prior wire state
 * remains caller-owned data, not a way to restore timer handles. A reply
 * failure after dispatch does not roll back side effects. */
struct laxis_app_owner;
int64_t laxis_native_app_owner_create(struct laxis_app_owner **out);
int64_t laxis_native_app_owner_render(struct laxis_app_owner *,struct laxis_app_bytes event,
    struct laxis_app_bytes argument,struct laxis_app_bytes previous,struct laxis_app_wire *out);
void laxis_native_app_owner_close(struct laxis_app_owner **owner);
#endif
#endif
