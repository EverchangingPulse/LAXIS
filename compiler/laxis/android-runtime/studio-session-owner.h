#ifndef LAXIS_ANDROID_STUDIO_SESSION_OWNER_H
#define LAXIS_ANDROID_STUDIO_SESSION_OWNER_H

#include "studio-launch.h"

struct laxis_studio_owner;

/* Consume a result synchronously. Arena and value are borrowed only during
 * the call; adapters copy out their wire representation before it returns.
 * The consumer must not destroy or re-enter the owner. */
typedef int64_t (*laxis_studio_consume)(const void *arena,int64_t value,void *context);

/* Duplicate workspace_fd and run the compiled boot + init before publishing
 * the owner. On any failure *out_owner is NULL and all storage is freed.
 * phase and first_stage are optional diagnostics, with no live arena handles. */
int64_t laxis_studio_owner_start(int workspace_fd,
    struct laxis_studio_text argument,struct laxis_studio_text edited,
    laxis_studio_consume consume,void *context,
    struct laxis_studio_owner **out_owner,struct laxis_studio_launch_result *diagnostic);

/* Reject concurrent or recursive requests instead of interleaving calls.
 * An encoder failure is returned to the adapter; it does not undo dispatch. */
int64_t laxis_studio_owner_request(struct laxis_studio_owner*,
    struct laxis_studio_text event,struct laxis_studio_text argument,struct laxis_studio_text edited,
    laxis_studio_consume consume,void *context);

/* The read-only query uses the same lock but never stores incoming strings
 * or output as owner handles. Output is written synchronously in out. */
int64_t laxis_studio_owner_query(struct laxis_studio_owner*,
    struct laxis_studio_text first,struct laxis_studio_text second,void *out);

/* The adapter must stop and join request producers before destroying.
 * No outstanding handles survive destruction. NULL is accepted. */
void laxis_studio_owner_destroy(struct laxis_studio_owner*);

#endif
