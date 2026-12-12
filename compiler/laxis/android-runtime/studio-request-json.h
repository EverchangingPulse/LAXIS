#ifndef LAXIS_ANDROID_STUDIO_REQUEST_JSON_H
#define LAXIS_ANDROID_STUDIO_REQUEST_JSON_H

#include "studio-session-owner.h"

struct laxis_studio_json_buffer { unsigned char *data; uint64_t capacity,used; };
/* Matches laxis_studio_consume. On failure discard all output bytes. */
int64_t laxis_studio_json_consume(const void *arena,int64_t model,void *buffer);
int64_t laxis_studio_json_error(struct laxis_studio_json_buffer*,
    const unsigned char *message,int64_t length);
/* Adapter entry points: no arena handle escapes into the Java/CLI reply.
 * A negative return leaves used at zero; encode an error separately. */
int64_t laxis_studio_owner_start_json(int workspace_fd,
    struct laxis_studio_text argument,struct laxis_studio_text edited,
    struct laxis_studio_json_buffer*,struct laxis_studio_owner**,
    struct laxis_studio_launch_result*);
int64_t laxis_studio_owner_request_json(struct laxis_studio_owner*,
    struct laxis_studio_text event,struct laxis_studio_text argument,struct laxis_studio_text edited,
    struct laxis_studio_json_buffer*);
/* Dedicated synchronous query. No mutation opcode or arena handle crosses
 * this boundary; on error, any partially serialized bytes are discarded. */
int64_t laxis_studio_owner_query_json(struct laxis_studio_owner*,
    struct laxis_studio_text first,struct laxis_studio_text second,
    struct laxis_studio_json_buffer*);
#endif
