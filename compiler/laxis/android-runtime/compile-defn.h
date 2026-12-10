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

enum { LAXIS_DEFN_MODULE_LIMIT=32 };
struct laxis_compiled_defn_module {
    struct laxis_frame_prototype prototypes[LAXIS_DEFN_MODULE_LIMIT];
    int64_t count,error_offset;
};
/* Closed module of defn forms. Source, output rows and result must be disjoint;
 * keep them immutable after success. No module is published on failure.
 * Entry indices are zero-based declaration order, not environment bindings. */
int64_t laxis_compile_defn_module(const unsigned char *source,int64_t size,
    struct laxis_frame_instruction *rows,int64_t capacity,struct laxis_compiled_defn_module *result);
int64_t laxis_run_compiled_defn_module(struct laxis_environment*,const struct laxis_compiled_defn_module*,
    int64_t entry,int64_t lexical_frame,int64_t preview,const int64_t *args,int64_t argc,
    int64_t fuel,struct laxis_frame_failure*);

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
