#include "standalone-app-launch.h"
#include "runtime-bindings.h"
#include <stdlib.h>
#include <string.h>

#define INTERNAL __attribute__((visibility("hidden")))
enum { STATE_LIMIT=65536, SLOTS=16384, TEXT_LIMIT=1048576 };
struct laxis_app_input { struct laxis_app_bytes bytes; uint64_t position; int remaining; };
struct laxis_app_owner {
    struct laxis_environment env;
    struct laxis_scope_frame frames[16];
    struct laxis_scope_row rows[32];
    _Alignas(8) unsigned char memory[32+SLOTS*32+TEXT_LIMIT];
};

extern int64_t laxis_reader_app_state_parse(struct laxis_environment*,struct laxis_app_input*);
extern int64_t laxis_reader_app_reply_state(const void*,int64_t,struct laxis_app_wire*);
extern int64_t laxis_reader_app_launch_inputs(const void*,int64_t,int64_t);
extern int64_t laxis_native_app_dispatch(struct laxis_environment*,const int64_t*);
extern int64_t laxis_app_arena_init(void*,size_t,size_t,size_t);
extern int64_t laxis_arena_text(void*,const void*,size_t);

INTERNAL int64_t laxis_app_input_peek(const struct laxis_app_input *in) {
    return in->position<in->bytes.length ? in->bytes.data[in->position] : -1;
}
INTERNAL int64_t laxis_app_input_take(struct laxis_app_input *in) {
    const int64_t value=laxis_app_input_peek(in);
    if (value>=0) ++in->position;
    return value;
}
INTERNAL int64_t laxis_app_input_charge(struct laxis_app_input *in) {
    if (in->remaining<=0) return 1;
    --in->remaining;
    return 0;
}

static int64_t read_state(struct laxis_app_owner *owner,struct laxis_app_bytes previous) {
    if (!previous.length) return 0;
    struct laxis_app_input input={previous,0,4096};
    const int64_t value=laxis_reader_app_state_parse(&owner->env,&input);
    if (value<0) return value;
    unsigned char *storage=malloc(STATE_LIMIT);
    if (!storage) return -53;
    struct laxis_app_wire canonical={storage,STATE_LIMIT,0};
    const int64_t status=laxis_reader_app_reply_state(owner->memory,value,&canonical);
    const int matches=status==0 && canonical.used==previous.length &&
        !memcmp(storage,previous.data,previous.length);
    free(storage);
    return matches ? value : -52;
}

int64_t laxis_native_app_render(struct laxis_app_bytes event,struct laxis_app_bytes argument,
        struct laxis_app_bytes previous,struct laxis_app_wire *out) {
    if (!out) return -3;
    out->used=0;
    if (!event.data || !event.length || event.length>64 ||
        (!argument.data && argument.length) || argument.length>4096 ||
        (!previous.data && previous.length) || previous.length>STATE_LIMIT ||
        !out->data || !out->capacity || out->capacity>524288) return -3;
    struct laxis_app_owner *owner=calloc(1,sizeof *owner);
    if (!owner) return -53;
    int64_t status=laxis_app_arena_init(owner->memory,sizeof owner->memory,SLOTS,TEXT_LIMIT);
    if (status>=0) status=laxis_environment_init(&owner->env,owner->memory,owner->frames,16,owner->rows,32);
    if (status>=0) {
        const int64_t name=laxis_arena_text(owner->memory,event.data,event.length);
        const int64_t arg=laxis_arena_text(owner->memory,argument.data ? argument.data : (const unsigned char*)"",argument.length);
        if (name<0 || arg<0) status=-53;
        else {
            status=laxis_reader_app_launch_inputs(owner->memory,name,arg);
            if (status==0) {
                const int64_t state=read_state(owner,previous);
                if (state<0) status=state;
                else {
                    const int64_t model=laxis_native_app_dispatch(&owner->env,(const int64_t[]){name,arg,state});
                    status=model<0 ? model : laxis_native_app_reply(owner->memory,model,out);
                }
            }
        }
    }
    free(owner);
    return status;
}
