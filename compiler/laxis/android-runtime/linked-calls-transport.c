#include "linked-calls.h"

extern int64_t laxis_reader_linked_function_new(void*,int64_t);
extern int64_t laxis_reader_linked_call(void*,int64_t,int64_t,int64_t,const int64_t*);

__attribute__((visibility("hidden"))) int64_t laxis_linked_arg(const int64_t *args,int64_t at) {
    return args[at];
}
int64_t laxis_linked_primitive_new(void *arena,int64_t id) {
    return laxis_reader_linked_function_new(arena,id);
}
int64_t laxis_linked_call_expected(void *arena,int64_t function,int64_t id,
        const int64_t *args,int64_t argc) {
    return laxis_reader_linked_call(arena,function,id,argc,args);
}
int64_t laxis_linked_call_binding(struct laxis_environment *env,int64_t frame,
        const unsigned char *name,int64_t length,int64_t id,
        const int64_t *args,int64_t argc,int64_t preview) {
    const int64_t function=laxis_environment_lookup(env,frame,name,length,preview);
    if (function<0) return function;
    return laxis_linked_call_expected(env->arena,function,id,args,argc);
}
