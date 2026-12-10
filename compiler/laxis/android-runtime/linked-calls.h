#ifndef LAXIS_ANDROID_LINKED_CALLS_H
#define LAXIS_ANDROID_LINKED_CALLS_H
#include "runtime-bindings.h"

#ifdef __cplusplus
extern "C" {
#endif

enum laxis_linked_primitive {
    LAXIS_LINKED_CONS=1, LAXIS_LINKED_CAR, LAXIS_LINKED_CDR, LAXIS_LINKED_NOT,
    LAXIS_LINKED_I64_ADD, LAXIS_LINKED_I64_SUB, LAXIS_LINKED_I64_EQ,
    LAXIS_LINKED_I64_LT, LAXIS_LINKED_I64_GE, LAXIS_LINKED_I64_LE
};

/* Fixed ABI for trusted runtime producers, not a bytecode decoding API. */
int64_t laxis_linked_primitive_new(void *arena,int64_t id);
int64_t laxis_linked_call_expected(void *arena,int64_t function,int64_t id,
    const int64_t *arguments,int64_t argc);
int64_t laxis_linked_call_binding(struct laxis_environment*,int64_t frame,
    const unsigned char *name,int64_t length,int64_t id,
    const int64_t *arguments,int64_t argc,int64_t preview);

#ifdef __cplusplus
}
#endif
#endif
