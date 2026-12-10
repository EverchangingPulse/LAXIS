#include "runtime-bindings.h"
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#define INTERNAL __attribute__((visibility("hidden")))
enum { SOURCE_LIMIT=32768, SLOTS=8192, TEXT_LIMIT=32768 };
struct text_view { const unsigned char *data; uint64_t length; };
struct layout_cursor { const uint16_t *tokens; size_t count,position; };
struct layout_pack {
    const unsigned char *source;
    const uint16_t *events;
    size_t bytes;
    uint16_t *tokens;
    size_t capacity,count;
    void *arena;
};
extern struct text_view laxis_arena_text_view(void*,int64_t);
extern int64_t laxis_arena_init(void*,size_t,size_t,size_t);
extern int64_t laxis_layout_lex(const unsigned char*,size_t,uint16_t*,size_t);
extern int64_t laxis_reader_pack_layout(struct layout_pack*);
extern int64_t laxis_reader_layout_tree(void*,struct layout_cursor*);
extern int64_t laxis_reader_studio_layout_preferences(void*,int64_t);
extern int64_t laxis_native_box_i64(struct laxis_environment*,int64_t);

/* The policy/reader touch a scratch arena only. Invalid saved data leaves the
 * long-lived application arena unchanged, including all its symbol bindings. */
INTERNAL int64_t laxis_native_layout_preferences(struct laxis_environment *env,int64_t text) {
    if (!env || !env->arena || env->open) return -3;
    const struct text_view source=laxis_arena_text_view(env->arena,text);
    if (!source.data) return -52;
    if (!source.length || source.length>SOURCE_LIMIT) return 0;
    const size_t arena_bytes=32+SLOTS*32+TEXT_LIMIT;
    void *work=malloc(arena_bytes+2*source.length*sizeof(uint16_t));
    if (!work) return -53;
    uint16_t *events=(uint16_t*)((unsigned char*)work+arena_bytes);
    uint16_t *tokens=events+source.length;
    int64_t code=0;
    if (laxis_arena_init(work,arena_bytes,SLOTS,TEXT_LIMIT)==0 &&
        laxis_layout_lex(source.data,source.length,events,source.length)>=0) {
        struct layout_pack pack={source.data,events,source.length,tokens,source.length,0,work};
        if (laxis_reader_pack_layout(&pack)==0) {
            struct layout_cursor cursor={tokens,pack.count,0};
            const int64_t tree=laxis_reader_layout_tree(work,&cursor);
            if (tree>0) code=laxis_reader_studio_layout_preferences(work,tree);
        }
    }
    free(work);
    return code>0 ? laxis_native_box_i64(env,code) : 0;
}
