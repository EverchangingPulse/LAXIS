#include "studio-request-json.h"

extern int64_t laxis_reader_studio_json_success(const void*,int64_t,struct laxis_studio_json_buffer*);
extern int64_t laxis_reader_studio_json_failure(struct laxis_studio_json_buffer*,const unsigned char*,int64_t);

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

int64_t laxis_studio_owner_query_json(struct laxis_studio_owner *owner,
        struct laxis_studio_text first,struct laxis_studio_text second,
        struct laxis_studio_json_buffer *out) {
    if (!valid(out)) return -3;
    const int64_t status=laxis_studio_owner_query(owner,first,second,out);
    if (status<0) out->used=0;
    return status;
}
