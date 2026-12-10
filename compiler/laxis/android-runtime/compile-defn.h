#ifndef LAXIS_ANDROID_COMPILE_DEFN_H
#define LAXIS_ANDROID_COMPILE_DEFN_H
#include "call-frame.h"

#ifdef __cplusplus
extern "C" {
#endif

struct laxis_compiled_defn {
    struct laxis_frame_prototype prototype;
    const unsigned char *name;
    int64_t name_length, error_offset;
};
/* The source and writable rows must be disjoint; after success keep source
 * and rows immutable for the resulting prototype's entire lifetime. */
int64_t laxis_compile_defn(const unsigned char *source,int64_t size,
    struct laxis_frame_instruction *rows,int64_t capacity,struct laxis_compiled_defn *result);

/* Compile from a borrowed immutable source and invoke only the resulting
 * prototype. The lexical environment supplies the named primitive bindings. */
int64_t laxis_compile_and_run_defn(struct laxis_environment *env,int64_t lexical_frame,int64_t preview,
    const unsigned char *source,int64_t size,struct laxis_frame_instruction *rows,int64_t capacity,
    const int64_t *args,int64_t argc,int64_t fuel,struct laxis_compiled_defn *result,
    struct laxis_frame_failure *failure);

#ifdef __cplusplus
}
#endif
#endif
