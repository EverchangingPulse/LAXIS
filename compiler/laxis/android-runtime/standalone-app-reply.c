#include "standalone-app-reply.h"
#include <stdlib.h>

enum { STATE_LIMIT=65536, MODEL_LIMIT=262144, RESPONSE_LIMIT=524288 };
extern int64_t laxis_reader_app_reply_write(const void*,int64_t,struct laxis_app_wire*,
    struct laxis_app_wire*,struct laxis_app_wire*);

int64_t laxis_native_app_reply(const void *arena,int64_t answer,struct laxis_app_wire *out) {
    if (!out) return -3;
    out->used=0;
    if (!arena || !out->data || !out->capacity || out->capacity>RESPONSE_LIMIT) return -3;
    unsigned char *scratch=malloc(STATE_LIMIT+MODEL_LIMIT);
    if (!scratch) return -53;
    struct laxis_app_wire state={scratch,STATE_LIMIT,0};
    struct laxis_app_wire node={scratch+STATE_LIMIT,MODEL_LIMIT,0};
    const int64_t status=laxis_reader_app_reply_write(arena,answer,&state,&node,out);
    if (status!=0) out->used=0;
    free(scratch);
    return status;
}
