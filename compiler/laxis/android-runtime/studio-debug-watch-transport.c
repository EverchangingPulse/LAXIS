#include "runtime-bindings.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define INTERNAL __attribute__((visibility("hidden")))
struct symbol_view { const unsigned char *data; uint64_t length; };
extern int64_t laxis_arena_kind(void *,int64_t);
extern int64_t laxis_binding_symbol_slot_count(const struct laxis_environment *);
extern struct symbol_view laxis_arena_text_view(void *,int64_t);
extern struct symbol_view laxis_arena_symbol_view(void *,int64_t);
extern int64_t laxis_reader_native_class_of(struct laxis_environment *,int64_t);
extern int64_t laxis_reader_native_debug_watch_name(struct laxis_environment *,int64_t);
extern int64_t laxis_aot_interpreter_inspect_frame(struct laxis_environment *,const int64_t *,int64_t);
extern int64_t laxis_reader_native_debug_watch_reply(struct laxis_environment *,int64_t,int64_t);

/* The interpreter worker calls this only in the serialized Studio owner,
 * after entering a pause. Clear before the worker resumes or the frame dies.
 * Never install references from an activation that may roll back. */
INTERNAL int64_t laxis_studio_watch_publish(struct laxis_environment *env,
        int64_t frame,int64_t frame_class,int64_t macro_class) {
    if (!env || !env->arena || env->open) return -50;
    if (frame || frame_class || macro_class) {
        if (laxis_arena_kind(env->arena,frame_class)!=16 ||
                laxis_arena_kind(env->arena,macro_class)!=16 ||
                laxis_reader_native_class_of(env,frame)!=frame_class) return -52;
    }
    env->studio_watch_frame=frame;
    env->studio_watch_frame_class=frame_class;
    env->studio_watch_macro_class=macro_class;
    return 0;
}

/* Probe existing symbols only. Typing a nonexistent name must not install
 * another immortal symbol in the bounded Studio arena. */
static int64_t find_symbol(struct laxis_environment *env,struct symbol_view name) {
    const int64_t count=laxis_binding_symbol_slot_count(env);
    for (int64_t i=1;i<=count;++i) {
        if (laxis_arena_kind(env->arena,i)!=7) continue;
        const struct symbol_view candidate=laxis_arena_symbol_view(env->arena,i);
        if (candidate.data && candidate.length==name.length &&
                memcmp(candidate.data,name.data,(size_t)name.length)==0) return i;
    }
    return 0;
}

INTERNAL int64_t laxis_native_studio_debug_watch(struct laxis_environment *env,int64_t input) {
    if (!env || !env->arena || env->open) return -50;
    if (!env->studio_watch_frame) return laxis_reader_native_debug_watch_reply(env,0,1);
    const int64_t name=laxis_reader_native_debug_watch_name(env,input);
    if (name<0) return name;
    if (!name) return laxis_reader_native_debug_watch_reply(env,0,2);
    const struct symbol_view text=laxis_arena_text_view(env->arena,name);
    if (!text.data) return -52;
    const int64_t key=find_symbol(env,text);
    if (!key) return laxis_reader_native_debug_watch_reply(env,0,3);
    const int64_t args[]={env->studio_watch_frame,key,
        env->studio_watch_frame_class,env->studio_watch_macro_class};
    const int64_t reply=laxis_aot_interpreter_inspect_frame(env,args,4);
    return reply<0 ? reply : laxis_reader_native_debug_watch_reply(env,reply,0);
}
