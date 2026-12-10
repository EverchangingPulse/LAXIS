#include "compile-defn.h"
#include <string.h>

#define INTERNAL __attribute__((visibility("hidden")))

struct token_span { int64_t start,end; };
struct peer_record { struct token_span name; int64_t arity,start,end; };
struct local_record { struct token_span name; int64_t slot,visible; };
struct defn_context {
    const unsigned char *source;
    int64_t size,start,end,token;
    struct laxis_frame_instruction *rows;
    int64_t capacity,count,slots,params;
    struct token_span names[64];
    struct token_span function;
    struct local_record locals[128];
    int64_t local_count;
    const struct peer_record *peers;
    int64_t peer_count,mode;
};
extern int64_t laxis_reader_compile_defn(struct defn_context *);

INTERNAL int64_t laxis_cp_source_byte(const struct defn_context *ctx,int64_t at) {
    return at>=0 && at<ctx->size ? ctx->source[at] : -1;
}
INTERNAL int64_t laxis_cp_token(struct defn_context *ctx,int64_t kind,int64_t start,int64_t end) {
    ctx->start=start; ctx->end=end; ctx->token=kind;
    return kind;
}
INTERNAL int64_t laxis_cp_state(const struct defn_context *ctx,int64_t field) {
    return field==0 ? ctx->start : field==1 ? ctx->end : field==2 ? ctx->token : field==3 ? ctx->count : ctx->mode;
}
INTERNAL int64_t laxis_cp_find_parameter(const struct defn_context *ctx,int64_t start,int64_t end) {
    for (int64_t i=0;i<ctx->params;++i) {
        const struct token_span row=ctx->names[i];
        if (row.end-row.start == end-start && memcmp(ctx->source+row.start,ctx->source+start,(size_t)(end-start))==0)
            return i;
    }
    return -1;
}
INTERNAL int64_t laxis_cp_save_parameter(struct defn_context *ctx,int64_t start,int64_t end) {
    if (ctx->params>=64) return -1;
    ctx->names[ctx->params++]=(struct token_span){start,end};
    return 0;
}
INTERNAL int64_t laxis_cp_function_name(struct defn_context *ctx,int64_t start,int64_t end) {
    ctx->function=(struct token_span){start,end};
    return 0;
}
INTERNAL int64_t laxis_cp_reserve(struct defn_context *ctx,int64_t count) {
    if (count<1 || count>128-ctx->slots) return -1;
    const int64_t first=ctx->slots;
    ctx->slots+=count;
    return first;
}
INTERNAL int64_t laxis_cp_emit(struct defn_context *ctx,int64_t op,int64_t dst,
        int64_t a,int64_t b,int64_t c,int64_t start,int64_t end) {
    if (ctx->count>=ctx->capacity || start<0 || end<start || end>ctx->size) return -1;
    ctx->rows[ctx->count++]=(struct laxis_frame_instruction){op,dst,a,b,c,
        end==start ? 0 : ctx->source+start,end-start};
    return 0;
}

INTERNAL int64_t laxis_cp_patch_target(struct defn_context *ctx,int64_t pc,int64_t target) {
    if (pc<0 || pc>=ctx->count || target<=pc || target>ctx->count) return -1;
    struct laxis_frame_instruction *row=&ctx->rows[pc];
    if (row->op==LAXIS_FRAME_JUMP && row->a==-1) row->a=target;
    else if (row->op==LAXIS_FRAME_BRANCH && row->c==-1) row->c=target;
    else return -1;
    return 0;
}

static int same_local_name(const struct defn_context *ctx,struct token_span span,int64_t start,int64_t end) {
    return span.end-span.start==end-start &&
        memcmp(ctx->source+span.start,ctx->source+start,(size_t)(end-start))==0;
}
INTERNAL int64_t laxis_cp_find_local(const struct defn_context *ctx,int64_t start,int64_t end) {
    for (int64_t i=ctx->local_count;i>0;--i) {
        const struct local_record *row=&ctx->locals[i-1];
        if (row->visible && same_local_name(ctx,row->name,start,end)) return row->slot;
    }
    return -1;
}
INTERNAL int64_t laxis_cp_save_local(struct defn_context *ctx,int64_t base,int64_t slot,int64_t start,int64_t end) {
    if (base<0 || base>ctx->local_count || ctx->local_count>=128 ||
        slot<0 || slot>=ctx->slots || start<0 || end<=start || end>ctx->size) return -62;
    for (int64_t i=base;i<ctx->local_count;++i)
        if (same_local_name(ctx,ctx->locals[i].name,start,end)) return -61;
    ctx->locals[ctx->local_count++]=(struct local_record){{start,end},slot,0};
    return 0;
}
INTERNAL int64_t laxis_cp_scope(struct defn_context *ctx,int64_t operation,int64_t base) {
    if (operation==0) return ctx->local_count;
    if (base<0 || base>ctx->local_count) return -1;
    if (operation==1) {
        for (int64_t i=base;i<ctx->local_count;++i) ctx->locals[i].visible=1;
    } else if (operation==2) ctx->local_count=base;
    else return -1;
    return 0;
}

INTERNAL int64_t laxis_cp_find_peer(const struct defn_context *ctx,int64_t start,int64_t end) {
    for (int64_t i=0;i<ctx->peer_count;++i)
        if (same_local_name(ctx,ctx->peers[i].name,start,end)) return i;
    return -1;
}
INTERNAL int64_t laxis_cp_peer_arity(const struct defn_context *ctx,int64_t id) {
    return id>=0 && id<ctx->peer_count ? ctx->peers[id].arity : -1;
}

int64_t laxis_compile_defn_module(const unsigned char *source,int64_t size,
        struct laxis_frame_instruction *rows,int64_t capacity,struct laxis_compiled_defn_module *result) {
    if (!result) return -60;
    *result=(struct laxis_compiled_defn_module){0};
    if (!source || !rows || size<1 || size>16384 || capacity<1 || capacity>16384) return -62;
    struct peer_record peers[LAXIS_DEFN_MODULE_LIMIT];
    int64_t offset=0, count=0, emitted=0;
    for (;;) {
        struct defn_context ctx={.source=source,.size=size,.end=offset,.mode=1,
            .peers=peers,.peer_count=count};
        const int64_t status=laxis_reader_compile_defn(&ctx);
        if (status==1) break;
        result->error_offset=ctx.start;
        if (status<0) return status;
        if (count>=LAXIS_DEFN_MODULE_LIMIT || ctx.end<=offset) return -62;
        const struct token_span name=ctx.function;
        result->error_offset=name.start;
        if (laxis_cp_find_peer(&ctx,name.start,name.end)>=0) return -61;
        peers[count++]=(struct peer_record){name,ctx.params,offset,ctx.end};
        offset=ctx.end;
    }
    if (count==0) return -60;
    for (int64_t i=0;i<count;++i) {
        const struct peer_record *peer=&peers[i];
        struct defn_context ctx={.source=source,.size=size,.end=peer->start,.mode=2,
            .rows=rows+emitted,.capacity=capacity-emitted,.peers=peers,.peer_count=count};
        const int64_t status=laxis_reader_compile_defn(&ctx);
        result->error_offset=ctx.start;
        if (status<0) return status;
        if (ctx.end!=peer->end || ctx.params!=peer->arity || ctx.count<1 ||
                ctx.function.start!=peer->name.start || ctx.function.end!=peer->name.end) return -60;
        result->prototypes[i]=(struct laxis_frame_prototype){ctx.rows,ctx.count,ctx.slots,ctx.params,0};
        emitted+=ctx.count;
    }
    result->error_offset=0;
    result->count=count;
    return 0;
}

int64_t laxis_run_compiled_defn_module(struct laxis_environment *env,
        const struct laxis_compiled_defn_module *module,int64_t entry,int64_t lexical_frame,int64_t preview,
        const int64_t *args,int64_t argc,int64_t fuel,struct laxis_frame_failure *failure) {
    if (!module || module->count<1 || module->count>LAXIS_DEFN_MODULE_LIMIT) {
        if (failure) *failure=(struct laxis_frame_failure){-1,-54,entry,0};
        return -54;
    }
    const struct laxis_function_registry registry={module->prototypes,module->count};
    return laxis_run_verified_prototype(env,&registry,entry,lexical_frame,preview,args,argc,fuel,failure);
}

int64_t laxis_compile_defn(const unsigned char *source,int64_t size,
        struct laxis_frame_instruction *rows,int64_t capacity,struct laxis_compiled_defn *result) {
    if (!result) return -60;
    *result=(struct laxis_compiled_defn){0};
    if (!source || !rows || size<1 || size>16384 || capacity<1 || capacity>1024) return -62;
    struct defn_context ctx={.source=source,.size=size,.rows=rows,.capacity=capacity};
    const int64_t status=laxis_reader_compile_defn(&ctx);
    if (status<0) {
        result->error_offset=ctx.start;
        return status;
    }
    result->prototype=(struct laxis_frame_prototype){rows,ctx.count,ctx.slots,ctx.params,0};
    result->name=source+ctx.function.start;
    result->name_length=ctx.function.end-ctx.function.start;
    return 0;
}

int64_t laxis_compile_and_run_defn(struct laxis_environment *env,int64_t lexical_frame,int64_t preview,
        const unsigned char *source,int64_t size,struct laxis_frame_instruction *rows,int64_t capacity,
        const int64_t *args,int64_t argc,int64_t fuel,struct laxis_compiled_defn *result,
        struct laxis_frame_failure *failure) {
    if (failure) *failure=(struct laxis_frame_failure){-1,0,-1,0};
    const int64_t status=laxis_compile_defn(source,size,rows,capacity,result);
    if (status<0) return status;
    const struct laxis_frame_prototype *p=&result->prototype;
    return laxis_run_verified_frame(env,lexical_frame,preview,p->program,p->count,p->slots,
        args,argc,p->arity,fuel,failure);
}
