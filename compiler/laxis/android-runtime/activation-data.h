#ifndef LAXIS_ANDROID_ACTIVATION_DATA_H
#define LAXIS_ANDROID_ACTIVATION_DATA_H
#include "runtime-bindings.h"

#ifdef __cplusplus
extern "C" {
#endif

enum laxis_data_activation_op {
    LAXIS_ACT_SCOPE=1,
    LAXIS_ACT_NIL=2,
    LAXIS_ACT_I64=3,
    LAXIS_ACT_BOOL=4,
    LAXIS_ACT_TEXT=5,
    LAXIS_ACT_COPY=6,
    LAXIS_ACT_PRIMITIVE=7,
    LAXIS_ACT_NATIVE_ENTRY=8,
    LAXIS_ACT_NATIVE_INITIALIZER=9
};

struct laxis_data_activation_record {
    int64_t op, frame;
    const unsigned char *name;
    int64_t name_length, word;
    const unsigned char *operand;
    int64_t operand_length;
};

struct laxis_activation_failure { int64_t record, status; };

/* Accept only immutable, verified, typed records created by the runtime.
 * This is not an image decoder; never cast framed records into this ABI.
 * The caller owns all readable ranges and exclusively owns env. */
int64_t laxis_activate_verified_data(struct laxis_environment *env,
    const struct laxis_data_activation_record *records, int64_t count,
    struct laxis_activation_failure *failure);

#ifdef __cplusplus
}
#endif
#endif
