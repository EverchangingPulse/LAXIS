#include "call-frame.h"
#include "linked-calls.h"

#define INTERNAL __attribute__((visibility("hidden")))

struct frame_session {
    const struct laxis_function_registry *registry;
    struct laxis_frame_failure *failure;
    int64_t fuel;
};

struct frame_context {
    struct laxis_environment *env;
    int64_t lexical_frame,preview;
    const struct laxis_frame_instruction *program;
    int64_t count,slot_count;
    const int64_t *args;
    int64_t argc;
    struct frame_session *session;
    int64_t prototype,depth,capture_list,capture_count;
    int64_t slots[128];
};

extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_arena_scalar(void*,int64_t,int64_t);
extern int64_t laxis_arena_scalar_payload(void*,int64_t);
extern int64_t laxis_reader_linked_arity(int64_t);
extern int64_t laxis_reader_call_frame_run(struct frame_context*,int64_t);
extern int64_t laxis_arena_cons(void*,int64_t,int64_t);
extern int64_t laxis_arena_car(void*,int64_t);
extern int64_t laxis_arena_cdr(void*,int64_t);
extern int64_t laxis_closure_allocate(void*,const struct laxis_function_registry*,int64_t,int64_t);
extern int64_t laxis_closure_field(void*,const struct laxis_function_registry*,int64_t,int64_t);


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
    struct laxis_frame_failure *out=ctx->session->failure;
    if (out && out->status==0)
        *out=(struct laxis_frame_failure){pc,status,ctx->prototype,ctx->depth};
    return status;
}
INTERNAL int64_t laxis_frame_spend(struct frame_context *ctx) {
    if (ctx->session->fuel<=0) return 0;
    --ctx->session->fuel;
    return 1;
}

static const struct laxis_frame_prototype *prototype_at(const struct laxis_function_registry *registry,int64_t id) {
    if (!registry || !registry->prototypes || registry->count<1 || registry->count>65536 ||
            id<0 || id>=registry->count) return 0;
    const struct laxis_frame_prototype *p=registry->prototypes+id;
    if (!p->program || p->count<1 || p->count>65536 || p->slots<1 || p->slots>128 ||
            p->arity<0 || p->arity>128 || p->captures<0 || p->captures>128) return 0;
    return p;
}

static int visible_frame(const struct laxis_environment *env,int64_t frame,int64_t preview) {
    return env && env->arena && frame>=0 &&
        frame < (preview?env->frames_used:env->committed_frames) && (!preview || env->open);
}

static int64_t run_frame(struct frame_context *ctx,int64_t expected_argc) {
    if (!visible_frame(ctx->env,ctx->lexical_frame,ctx->preview) || !ctx->program ||
            ctx->count<1 || ctx->count>65536 || ctx->slot_count<1 || ctx->slot_count>128 ||
            ctx->argc<0 || ctx->argc>128 || (ctx->argc && !ctx->args))
        return laxis_frame_report(ctx,-1,-54);
    if (ctx->depth>=32) return laxis_frame_report(ctx,-1,-56);
    if (ctx->argc!=expected_argc) return laxis_frame_report(ctx,-1,-41);
    for (int64_t n=0;n<ctx->argc;++n) {
        if (laxis_arena_kind(ctx->env->arena,ctx->args[n])<0)
            return laxis_frame_report(ctx,-1,-54);
    }
    for (int64_t n=0;n<ctx->slot_count;++n) ctx->slots[n]=-1;
    return laxis_reader_call_frame_run(ctx,0);
}

int64_t laxis_create_verified_closure(struct laxis_environment *env,
        const struct laxis_function_registry *registry,int64_t prototype,int64_t lexical_frame,int64_t preview,
        const int64_t *captures,int64_t count) {
    const struct laxis_frame_prototype *p=prototype_at(registry,prototype);
    if (!p || !visible_frame(env,lexical_frame,preview) || count!=p->captures ||
            (count && !captures)) return -54;
    void *arena=env->arena;
    for (int64_t i=0;i<count;++i) {
        if (laxis_arena_kind(arena,captures[i])<0) return -51;
    }
    uint64_t *watermarks=arena;
    const uint64_t saved_slots=watermarks[0], saved_text=watermarks[2];
    int64_t list=0;
    for (int64_t i=count;i>0;--i) {
        list=laxis_arena_cons(arena,captures[i-1],list);
        if (list<0) break;
    }
    if (list>=0) {
        const int64_t frame=laxis_arena_scalar(arena,3,lexical_frame);
        if (frame>=0) {
            const int64_t captured=laxis_arena_cons(arena,frame,list);
            if (captured>=0) {
                const int64_t result=laxis_closure_allocate(arena,registry,prototype,captured);
                if (result>=0) return result;
            }
        }
    }
    watermarks[0]=saved_slots;
    watermarks[2]=saved_text;
    return -55;
}

static int64_t invoke_closure(struct laxis_environment *env,struct frame_session *session,
        int64_t closure,int64_t id,int64_t preview,const int64_t *args,int64_t argc,int64_t depth) {
    const struct laxis_frame_prototype *p=prototype_at(session->registry,id);
    if (!p || !env || !env->arena) return -54;
    void *arena=env->arena;
    if (laxis_closure_field(arena,session->registry,closure,0)!=id) return -40;
    const int64_t descriptor=laxis_closure_field(arena,session->registry,closure,1);
    if (laxis_arena_kind(arena,descriptor)!=2) return -54;
    const int64_t frame=laxis_arena_car(arena,descriptor);
    if (laxis_arena_kind(arena,frame)!=3) return -54;
    struct frame_context ctx={
        .env=env,.lexical_frame=laxis_arena_scalar_payload(arena,frame),.preview=preview,
        .program=p->program,.count=p->count,.slot_count=p->slots,.args=args,.argc=argc,
        .session=session,.prototype=id,.depth=depth,.capture_list=laxis_arena_cdr(arena,descriptor),
        .capture_count=p->captures
    };
    return run_frame(&ctx,p->arity);
}

static int64_t invoke_direct(struct laxis_environment *env,struct frame_session *session,
        int64_t id,int64_t lexical_frame,int64_t preview,const int64_t *args,int64_t argc,int64_t depth) {
    const struct laxis_frame_prototype *p=prototype_at(session->registry,id);
    if (!p || p->captures) return -54;
    struct frame_context ctx={
        .env=env,.lexical_frame=lexical_frame,.preview=preview,.program=p->program,.count=p->count,
        .slot_count=p->slots,.args=args,.argc=argc,.session=session,.prototype=id,.depth=depth
    };
    return run_frame(&ctx,p->arity);
}
INTERNAL int64_t laxis_frame_call_direct(struct frame_context *ctx,int64_t id,int64_t first,int64_t argc) {
    return invoke_direct(ctx->env,ctx->session,id,ctx->lexical_frame,ctx->preview,
        ctx->slots+first,argc,ctx->depth+1);
}

INTERNAL int64_t laxis_frame_prototype(const struct frame_context *ctx,int64_t id,int64_t field) {
    const struct laxis_frame_prototype *p=prototype_at(ctx->session->registry,id);
    return p ? (field==0 ? p->arity : p->captures) : -1;
}
INTERNAL int64_t laxis_frame_make_closure(const struct frame_context *ctx,int64_t id,int64_t first,int64_t count) {
    return laxis_create_verified_closure(ctx->env,ctx->session->registry,id,
        ctx->lexical_frame,ctx->preview,ctx->slots+first,count);
}
INTERNAL int64_t laxis_frame_call_closure(struct frame_context *ctx,int64_t closure,
        int64_t id,int64_t first,int64_t argc) {
    return invoke_closure(ctx->env,ctx->session,closure,id,ctx->preview,ctx->slots+first,argc,ctx->depth+1);
}
INTERNAL int64_t laxis_frame_capture(const struct frame_context *ctx,int64_t i) {
    if (i<0 || i>=ctx->capture_count) return -50;
    void *arena=ctx->env->arena;
    int64_t list=ctx->capture_list;
    for (int64_t n=0;n<i;++n) {
        if (laxis_arena_kind(arena,list)!=2) return -54;
        list=laxis_arena_cdr(arena,list);
    }
    return laxis_arena_kind(arena,list)==2 ? laxis_arena_car(arena,list) : -54;
}

static int64_t finish_call(struct laxis_environment *env,struct frame_session *session,
        uint64_t saved_slots,uint64_t saved_text,int64_t result) {
    if (result<0) {
        uint64_t *arena=env->arena;
        arena[0]=saved_slots;
        arena[2]=saved_text;
        if (session->failure && session->failure->status==0)
            *session->failure=(struct laxis_frame_failure){-1,result,-1,0};
    }
    return result;
}
int64_t laxis_run_verified_frame(struct laxis_environment *env,int64_t lexical_frame,int64_t preview,
        const struct laxis_frame_instruction *program,int64_t count,int64_t slots,
        const int64_t *args,int64_t argc,int64_t expected_argc,int64_t fuel,
        struct laxis_frame_failure *failure) {
    if (failure) *failure=(struct laxis_frame_failure){-1,0,-1,0};
    struct frame_session session={0,failure,fuel};
    struct frame_context ctx={
        .env=env,.lexical_frame=lexical_frame,.preview=preview,.program=program,.count=count,
        .slot_count=slots,.args=args,.argc=argc,.session=&session,.prototype=-1
    };
    if (!env || !env->arena || fuel<1 || fuel>1048576) return laxis_frame_report(&ctx,-1,-54);
    uint64_t *arena=env->arena;
    const uint64_t saved_slots=arena[0], saved_text=arena[2];
    const int64_t result=run_frame(&ctx,expected_argc);
    return finish_call(env,&session,saved_slots,saved_text,result);
}
int64_t laxis_run_verified_closure(struct laxis_environment *env,const struct laxis_function_registry *registry,
        int64_t closure,int64_t expected_prototype,int64_t preview,const int64_t *args,int64_t argc,int64_t fuel,
        struct laxis_frame_failure *failure) {
    if (failure) *failure=(struct laxis_frame_failure){-1,0,expected_prototype,0};
    if (!env || !env->arena || fuel<1 || fuel>1048576) {
        if (failure) failure->status=-54;
        return -54;
    }
    uint64_t *arena=env->arena;
    const uint64_t saved_slots=arena[0], saved_text=arena[2];
    struct frame_session session={registry,failure,fuel};
    const int64_t result=invoke_closure(env,&session,closure,expected_prototype,preview,args,argc,0);
    return finish_call(env,&session,saved_slots,saved_text,result);
}


int64_t laxis_run_verified_prototype(struct laxis_environment *env,const struct laxis_function_registry *registry,
        int64_t id,int64_t lexical_frame,int64_t preview,const int64_t *args,int64_t argc,int64_t fuel,
        struct laxis_frame_failure *failure) {
    if (failure) *failure=(struct laxis_frame_failure){-1,0,id,0};
    if (!env || !env->arena || fuel<1 || fuel>1048576) {
        if (failure) failure->status=-54;
        return -54;
    }
    uint64_t *arena=env->arena;
    const uint64_t saved_slots=arena[0], saved_text=arena[2];
    struct frame_session session={registry,failure,fuel};
    const int64_t result=invoke_direct(env,&session,id,lexical_frame,preview,args,argc,0);
    return finish_call(env,&session,saved_slots,saved_text,result);
}
