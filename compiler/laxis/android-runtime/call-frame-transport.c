#include "call-frame.h"
#include "linked-calls.h"

#define INTERNAL __attribute__((visibility("hidden")))

struct frame_context {
    struct laxis_environment *env;
    int64_t lexical_frame,preview;
    const struct laxis_frame_instruction *program;
    int64_t count,slot_count;
    const int64_t *args;
    int64_t argc;
    struct laxis_frame_failure *failure;
    int64_t slots[128];
};

extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_arena_scalar(void*,int64_t,int64_t);
extern int64_t laxis_arena_scalar_payload(void*,int64_t);
extern int64_t laxis_reader_linked_arity(int64_t);
extern int64_t laxis_reader_call_frame_run(struct frame_context*,int64_t,int64_t);

INTERNAL int64_t laxis_frame_limit(const struct frame_context *ctx,int64_t field) {
    return field==0 ? ctx->count : field==1 ? ctx->argc : ctx->slot_count;
}
INTERNAL int64_t laxis_frame_slot_read(const struct frame_context *ctx,int64_t at) {
    return ctx->slots[at];
}
INTERNAL int64_t laxis_frame_slot_write(struct frame_context *ctx,int64_t at,int64_t ref) {
    ctx->slots[at]=ref;
    return 0;
}
INTERNAL int64_t laxis_frame_arg_read(const struct frame_context *ctx,int64_t at) {
    return ctx->args[at];
}
INTERNAL int64_t laxis_frame_field(const struct frame_context *ctx,int64_t at,int64_t field) {
    const struct laxis_frame_instruction *r=ctx->program+at;
    switch (field) {
        case 0: return r->op;
        case 1: return r->destination;
        case 2: return r->a;
        case 3: return r->b;
        case 4: return r->c;
        case 5: return (intptr_t)r->name;
        case 6: return r->name_length;
        default: return -1;
    }
}
INTERNAL int64_t laxis_frame_kind(const struct frame_context *ctx,int64_t ref) {
    return laxis_arena_kind(ctx->env->arena,ref);
}
INTERNAL int64_t laxis_frame_scalar(const struct frame_context *ctx,int64_t kind,int64_t word) {
    return laxis_arena_scalar(ctx->env->arena,kind,word);
}
INTERNAL int64_t laxis_frame_payload(const struct frame_context *ctx,int64_t ref) {
    return laxis_arena_scalar_payload(ctx->env->arena,ref);
}
INTERNAL int64_t laxis_frame_lookup(struct frame_context *ctx,const unsigned char *name,int64_t len) {
    return laxis_environment_lookup(ctx->env,ctx->lexical_frame,name,len,ctx->preview);
}
INTERNAL int64_t laxis_frame_invoke(const struct frame_context *ctx,int64_t function,
        int64_t id,int64_t first,int64_t arity) {
    return laxis_linked_call_expected(ctx->env->arena,function,id,ctx->slots+first,arity);
}
INTERNAL int64_t laxis_frame_report(const struct frame_context *ctx,int64_t pc,int64_t status) {
    if (ctx->failure) *ctx->failure=(struct laxis_frame_failure){pc,status};
    return status;
}

int64_t laxis_run_verified_frame(struct laxis_environment *env,int64_t lexical_frame,int64_t preview,
        const struct laxis_frame_instruction *program,int64_t count,int64_t slots,
        const int64_t *args,int64_t argc,int64_t expected_argc,int64_t fuel,
        struct laxis_frame_failure *failure) {
    if (failure) *failure=(struct laxis_frame_failure){-1,0};
    struct frame_context ctx={env,lexical_frame,preview,program,count,slots,args,argc,failure,{0}};
    if (!env || !env->arena || !program || count<1 || count>65536 ||
            slots<1 || slots>128 || argc<0 || argc>128 || (argc && !args) ||
            fuel<1 || fuel>1048576 || lexical_frame<0 ||
            lexical_frame >= (preview ? env->frames_used : env->committed_frames) ||
            (preview && !env->open)) return laxis_frame_report(&ctx,-1,-54);
    if (argc!=expected_argc) return laxis_frame_report(&ctx,-1,-41);
    for (int64_t n=0;n<argc;++n) {
        if (laxis_arena_kind(env->arena,args[n])<0) return laxis_frame_report(&ctx,-1,-54);
    }
    for (int64_t n=0;n<slots;++n) ctx.slots[n]=-1;
    uint64_t *arena=env->arena;
    const uint64_t saved_slots=arena[0], saved_text=arena[2];
    const int64_t result=laxis_reader_call_frame_run(&ctx,0,fuel);
    if (result<0) {
        arena[0]=saved_slots;
        arena[2]=saved_text;
    }
    return result;
}
