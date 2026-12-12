#include <stdint.h>

struct studio_json_view { const unsigned char *data; uint64_t length; };
extern int64_t laxis_arena_kind(const void*,int64_t);
extern struct studio_json_view laxis_arena_text_view(const void*,int64_t);
extern struct studio_json_view laxis_arena_symbol_view(const void*,int64_t);
static struct studio_json_view view(const void *arena,int64_t item) {
    return laxis_arena_kind(arena,item)==7
        ? laxis_arena_symbol_view(arena,item) : laxis_arena_text_view(arena,item);
}
__attribute__((visibility("hidden"))) int64_t laxis_studio_json_text_length(const void *arena,int64_t item) {
    const struct studio_json_view text=view(arena,item);
    return text.data ? (int64_t)text.length : -1;
}
__attribute__((visibility("hidden"))) int64_t laxis_studio_json_text_byte(const void *arena,int64_t item,int64_t index) {
    const struct studio_json_view text=view(arena,item);
    return text.data && index>=0 && (uint64_t)index<text.length ? text.data[index] : -1;
}
