#define _GNU_SOURCE
#include "native-callables.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#define INTERNAL __attribute__((visibility("hidden")))

extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_arena_scalar(void*,int64_t,int64_t);
extern int64_t laxis_arena_scalar_payload(void*,int64_t);

extern int64_t laxis_native_startup_literal_text(struct laxis_environment*,const unsigned char*,int64_t);
extern int64_t laxis_native_primitive_cons(struct laxis_environment*,const int64_t*,int64_t);

struct laxis_native_text_view { const unsigned char *data; uint64_t length; };

extern struct laxis_native_text_view laxis_arena_text_view(void*,int64_t);

extern int64_t laxis_arena_text(void*,const unsigned char*,int64_t);
extern int64_t laxis_arena_cons(void*,int64_t,int64_t);

extern struct laxis_native_text_view laxis_arena_symbol_view(void*,int64_t);

_Static_assert(sizeof(struct laxis_closure_descriptor) == 24 &&
    offsetof(struct laxis_closure_descriptor, entry) == 16,
    "native Studio primitive closure descriptor ABI");

extern int64_t laxis_native_primitive_symbol(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_native_primitive_unit(struct laxis_environment*,const int64_t*,int64_t);

/* A native variadic primitive receives the checked argument vector directly
 * rather than copying it into the fixed eight-slot capture frame. */
enum { NATIVE_VARIADIC_ARITY=-2, NATIVE_VARIADIC_LIMIT=32 };
extern int64_t laxis_reader_native_map_cons_results(struct laxis_environment*,const int64_t*,int64_t,int64_t);
INTERNAL int64_t studio_primitive_list(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return laxis_reader_native_map_cons_results(env,args,count,0);
}

extern int64_t laxis_reader_native_text_concat(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_reader_native_append(struct laxis_environment*,const int64_t*,int64_t);

extern int64_t laxis_reader_native_dictionary_from_args(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_reader_native_dictionary_get_default(struct laxis_environment*,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_native_dictionary_set(struct laxis_environment*,int64_t,int64_t,int64_t);

INTERNAL int64_t studio_primitive_dictionary_get(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return (count==2 || count==3) && args
        ? laxis_reader_native_dictionary_get_default(env,args[0],args[1],count==3 ? args[2] : 0)
        : -51;
}
INTERNAL int64_t studio_primitive_dictionary_set(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return count==3 && args ? laxis_reader_native_dictionary_set(env,args[0],args[1],args[2]) : -51;
}

extern int64_t laxis_native_forward_apply(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_reader_native_forward_funcall(struct laxis_environment*,const int64_t*,int64_t);

extern int64_t laxis_native_primitive_gensym(struct laxis_environment*,const int64_t*,int64_t);
