#ifndef LAXIS_ANDROID_NATIVE_CALLABLES_H
#define LAXIS_ANDROID_NATIVE_CALLABLES_H
#include "runtime-bindings.h"

/* An immutable, build-owned table of linked entry points. Arguments and
 * successful results are local arena handles; a negative result is an error.
 * Boxed at: -57 improper list, -58 index out of range; -52 invalid type.
 * Boxed real arithmetic: -59 nonfinite result.
 * Keep the table and linked image alive until the environment is dropped.
 * These APIs take trusted host pointers, never decoded startup image words. */
typedef int64_t (*laxis_native_entry)(struct laxis_environment*,const int64_t*,int64_t);
struct laxis_native_descriptor { int64_t arity; laxis_native_entry entry; };
/* Only immutable, linker-owned closure descriptors cross this internal ABI. */
struct laxis_closure_descriptor { int64_t arity, captures; laxis_native_entry entry; };
#if defined(__aarch64__)
#if defined(__cplusplus)
static_assert(sizeof(struct laxis_closure_descriptor) == 24 &&
    offsetof(struct laxis_closure_descriptor, entry) == 16,
    "native Studio primitive closure descriptor ABI");
#else
_Static_assert(sizeof(struct laxis_closure_descriptor) == 24 &&
    offsetof(struct laxis_closure_descriptor, entry) == 16,
    "native Studio primitive closure descriptor ABI");
#endif
#endif
int64_t laxis_native_closure_new(struct laxis_environment*,
    const struct laxis_closure_descriptor*,int64_t captures);
int64_t laxis_native_catalogue_install(struct laxis_environment*,
    const struct laxis_native_descriptor*,int64_t count);
/* Activation-only: a verified zero-arity initializer returns a local handle. */
int64_t laxis_native_initializer(struct laxis_environment*,int64_t index);
/* Nonnegative fixed arity, -2 variadic built-in, or negative failure. */
int64_t laxis_native_callable_arity(struct laxis_environment*,int64_t function);
int64_t laxis_native_function_new(struct laxis_environment*,int64_t index);
int64_t laxis_native_call(struct laxis_environment*,int64_t function,
    int64_t expected,const int64_t *arguments,int64_t argc);
int64_t laxis_native_call_binding(struct laxis_environment*,int64_t frame,
    const unsigned char *name,int64_t length,int64_t expected,
    const int64_t *arguments,int64_t argc,int64_t preview);
#endif
