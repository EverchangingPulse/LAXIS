#include "studio-request-json.h"

struct studio_json_view { const unsigned char *data; uint64_t length; };
extern int64_t laxis_arena_kind(const void*,int64_t);
extern struct studio_json_view laxis_arena_text_view(const void*,int64_t);
extern struct studio_json_view laxis_arena_symbol_view(const void*,int64_t);
extern int64_t laxis_reader_studio_json_success(const void*,int64_t,struct laxis_studio_json_buffer*);
extern int64_t laxis_reader_studio_json_failure(struct laxis_studio_json_buffer*,const unsigned char*,int64_t);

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
static int valid(struct laxis_studio_json_buffer *out) {
    if (!out) return 0;
    out->used=0;
    return out->data && out->capacity && out->capacity<=16777216;
}
int64_t laxis_studio_json_consume(const void *arena,int64_t model,void *buffer) {
    struct laxis_studio_json_buffer *out=buffer;
    if (!valid(out) || !arena) return -3;
    const int64_t status=laxis_reader_studio_json_success(arena,model,out);
    if (status<0) out->used=0;
    return status;
}
int64_t laxis_studio_json_error(struct laxis_studio_json_buffer *out,const unsigned char *text,int64_t length) {
    if (!valid(out) || !text || length<1 || length>4096) return -3;
    const int64_t status=laxis_reader_studio_json_failure(out,text,length);
    if (status<0) out->used=0;
    return status;
}

int64_t laxis_studio_owner_start_json(int workspace_fd,
        struct laxis_studio_text argument,struct laxis_studio_text edited,
        struct laxis_studio_json_buffer *out,struct laxis_studio_owner **owner,
        struct laxis_studio_launch_result *diagnostic) {
    if (!valid(out)) {
        if (owner) *owner=0;
        if (diagnostic) *diagnostic=(struct laxis_studio_launch_result){
            .phase=LAXIS_STUDIO_LAUNCH_SERVICES,.status=-3};
        return -3;
    }
    return laxis_studio_owner_start(workspace_fd,argument,edited,
        laxis_studio_json_consume,out,owner,diagnostic);
}

int64_t laxis_studio_owner_request_json(struct laxis_studio_owner *owner,
        struct laxis_studio_text event,struct laxis_studio_text argument,
        struct laxis_studio_text edited,struct laxis_studio_json_buffer *out) {
    if (!valid(out)) return -3;
    return laxis_studio_owner_request(owner,event,argument,edited,laxis_studio_json_consume,out);
}
