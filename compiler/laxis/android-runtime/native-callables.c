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

extern int64_t laxis_native_forward_apply(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_reader_native_forward_funcall(struct laxis_environment*,const int64_t*,int64_t);

extern int64_t laxis_native_primitive_gensym(struct laxis_environment*,const int64_t*,int64_t);
