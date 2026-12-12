#ifndef LAXIS_ANDROID_STANDALONE_APP_REPLY_H
#define LAXIS_ANDROID_STANDALONE_APP_REPLY_H
#include <stdint.h>

struct laxis_app_wire { unsigned char *data; uint64_t capacity,used; };
/* No output may be consumed until success. State and node are validated
 * separately in bounded temporary buffers. */
int64_t laxis_native_app_reply(const void *arena,int64_t answer,struct laxis_app_wire *out);
#endif
