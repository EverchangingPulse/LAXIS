#ifndef LAXIS_ANDROID_CALL_FRAME_H
#define LAXIS_ANDROID_CALL_FRAME_H
#include "runtime-bindings.h"

#ifdef __cplusplus
extern "C" {
#endif

enum laxis_frame_op {
    LAXIS_FRAME_ARGUMENT=1,LAXIS_FRAME_COPY,LAXIS_FRAME_NIL,
    LAXIS_FRAME_I64,LAXIS_FRAME_BOOL,LAXIS_FRAME_LOOKUP,LAXIS_FRAME_PRIMITIVE,
    LAXIS_FRAME_JUMP,LAXIS_FRAME_BRANCH,LAXIS_FRAME_RETURN,
    LAXIS_FRAME_CALL,LAXIS_FRAME_MAKE_CLOSURE,LAXIS_FRAME_CAPTURE,LAXIS_FRAME_DIRECT_CALL
};
struct laxis_frame_instruction {
    int64_t op,destination,a,b,c;
    const unsigned char *name;
    int64_t name_length;
};
struct laxis_frame_failure { int64_t instruction,status,prototype,depth; };

struct laxis_frame_prototype {
    const struct laxis_frame_instruction *program;
    int64_t count,slots,arity,captures;
};

struct laxis_function_registry {
    const struct laxis_frame_prototype *prototypes;
    int64_t count;
};

/* The immutable, independently verified registry and its program
 * storage must outlive the environment. It must not be loaded from raw
 * image records or reused at the same address during that lifetime.
 * Captures are a by-value snapshot of same-arena handles. */
int64_t laxis_create_verified_closure(struct laxis_environment*,
    const struct laxis_function_registry*,int64_t prototype,int64_t lexical_frame,int64_t preview,
    const int64_t *captures,int64_t capture_count);
int64_t laxis_run_verified_closure(struct laxis_environment*,
    const struct laxis_function_registry*,int64_t closure,int64_t expected_prototype,int64_t preview,
    const int64_t *args,int64_t argc,int64_t fuel,struct laxis_frame_failure*);

/* Argument and local indices are zero-based. PRIMITIVE fields a/b/c
 * are the function slot, required native primitive ID and first argument
 * slot. JUMP uses a; BRANCH uses a/b/c for condition and two destinations.
 * Programs are borrowed, immutable, compiler-verified typed records, not
 * AOT bytes. CALL uses a/b/c = closure slot, expected prototype, first arg
 * slot; MAKE_CLOSURE uses a/b = prototype, first capture slot; CAPTURE uses
 * a = capture index. This executor has no external capability I/O. */
int64_t laxis_run_verified_frame(struct laxis_environment *env,int64_t lexical_frame,int64_t preview,
    const struct laxis_frame_instruction *program,int64_t count,int64_t slots,
    const int64_t *arguments,int64_t argc,int64_t expected_argc,int64_t fuel,
    struct laxis_frame_failure *failure);

/* Run a verified zero-capture prototype without creating a closure.
 * DIRECT_CALL uses a/b/c = prototype index, first arg slot, exact arity. */
int64_t laxis_run_verified_prototype(struct laxis_environment*,const struct laxis_function_registry*,
    int64_t prototype,int64_t lexical_frame,int64_t preview,const int64_t *args,int64_t argc,
    int64_t fuel,struct laxis_frame_failure*);

#ifdef __cplusplus
}
#endif
#endif
