#ifndef LAXIS_ANDROID_CALL_FRAME_H
#define LAXIS_ANDROID_CALL_FRAME_H
#include "runtime-bindings.h"

#ifdef __cplusplus
extern "C" {
#endif

enum laxis_frame_op {
    LAXIS_FRAME_ARGUMENT=1,LAXIS_FRAME_COPY,LAXIS_FRAME_NIL,
    LAXIS_FRAME_I64,LAXIS_FRAME_BOOL,LAXIS_FRAME_LOOKUP,LAXIS_FRAME_PRIMITIVE,
    LAXIS_FRAME_JUMP,LAXIS_FRAME_BRANCH,LAXIS_FRAME_RETURN
};
struct laxis_frame_instruction {
    int64_t op,destination,a,b,c;
    const unsigned char *name;
    int64_t name_length;
};
struct laxis_frame_failure { int64_t instruction,status; };

/* Argument and local indices are zero-based. PRIMITIVE fields a/b/c
 * are the function slot, required native primitive ID and first argument
 * slot. JUMP uses a; BRANCH uses a/b/c for condition and two destinations.
 * Programs are borrowed, immutable, compiler-verified typed records, not
 * AOT bytes. This path has no general call, side effects, or external I/O. */
int64_t laxis_run_verified_frame(struct laxis_environment *env,int64_t lexical_frame,int64_t preview,
    const struct laxis_frame_instruction *program,int64_t count,int64_t slots,
    const int64_t *arguments,int64_t argc,int64_t expected_argc,int64_t fuel,
    struct laxis_frame_failure *failure);

#ifdef __cplusplus
}
#endif
#endif
