#include "runtime-bindings.h"
#include <stddef.h>
#include <string.h>

#define INTERNAL __attribute__((visibility("hidden")))

struct text_view { const unsigned char *data; uint64_t length; };
extern struct text_view laxis_arena_text_view(void*,int64_t);
extern struct text_view laxis_arena_symbol_view(void*,int64_t);
extern int64_t laxis_arena_symbol_allocate(void*,const unsigned char*,int64_t);
extern int64_t laxis_reader_bindings_intern(struct laxis_environment*,const unsigned char*,int64_t);
extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_reader_bindings_begin(struct laxis_environment*);
extern int64_t laxis_reader_bindings_commit(struct laxis_environment*);
extern int64_t laxis_reader_bindings_rollback(struct laxis_environment*);
extern int64_t laxis_reader_bindings_new_frame(struct laxis_environment*,int64_t);
extern int64_t laxis_reader_bindings_define(struct laxis_environment*,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_bindings_assign_root(struct laxis_environment*,const unsigned char*,int64_t,int64_t);
extern int64_t laxis_reader_bindings_lookup(struct laxis_environment*,int64_t,const unsigned char*,int64_t,int64_t);

int64_t laxis_environment_init(struct laxis_environment *env,void *arena,
        struct laxis_scope_frame *frames,int64_t frame_capacity,
        struct laxis_scope_row *rows,int64_t row_capacity) {
    if (!env || !arena || !frames || !rows || frame_capacity < 1 ||
        frame_capacity > 65536 || row_capacity < 1 || row_capacity > 1048576) return -3;
    *env=(struct laxis_environment){
        .arena=arena,.frames=frames,.rows=rows,.frame_capacity=frame_capacity,
        .row_capacity=row_capacity,.frames_used=1,.committed_frames=1
    };
    frames[0]=(struct laxis_scope_frame){-1,-1};
    return 0;
}

INTERNAL int64_t laxis_binding_control(const struct laxis_environment *env,int64_t field) {
    switch (field) {
        case 0: return env->frames_used;
        case 1: return env->committed_frames;
        case 2: return env->rows_used;
        case 3: return env->committed_rows;
        case 4: return env->open;
        case 5: return env->frame_capacity;
        case 6: return env->row_capacity;
        default: return -1;
    }
}
INTERNAL int64_t laxis_binding_transaction(struct laxis_environment *env,int64_t op) {
    uint64_t *arena=env->arena;
    if (op==0) {
        env->saved_slots=arena[0];
        env->saved_text=arena[2];
        env->open=1;
    } else if (op==1) {
        env->committed_frames=env->frames_used;
        env->committed_rows=env->rows_used;
        env->open=0;
    } else if (op==2) {
        env->frames_used=env->committed_frames;
        env->rows_used=env->committed_rows;
        arena[0]=env->saved_slots;
        arena[2]=env->saved_text;
        env->open=0;
    } else return -3;
    return 0;
}
INTERNAL int64_t laxis_binding_restore_row(struct laxis_environment *env,int64_t row) {
    const struct laxis_scope_row *r=env->rows+row;
    env->frames[r->frame].head=r->previous;
    return 0;
}
INTERNAL int64_t laxis_binding_append_frame(struct laxis_environment *env,int64_t parent) {
    const int64_t id=env->frames_used;
    env->frames[id]=(struct laxis_scope_frame){parent,-1};
    env->frames_used=id+1;
    return id;
}
INTERNAL int64_t laxis_binding_append_row(struct laxis_environment *env,
        int64_t frame,int64_t name,int64_t value) {
    const int64_t id=env->rows_used;
    env->rows[id]=(struct laxis_scope_row){frame,name,value,env->frames[frame].head};
    env->frames[frame].head=id;
    env->rows_used=id+1;
    return 0;
}
INTERNAL int64_t laxis_binding_frame(const struct laxis_environment *env,int64_t frame,int64_t field) {
    const struct laxis_scope_frame *entry=env->frames+frame;
    return field==0 ? entry->parent : entry->head;
}
INTERNAL int64_t laxis_binding_row(const struct laxis_environment *env,int64_t row,int64_t field) {
    const struct laxis_scope_row *entry=env->rows+row;
    return field==0 ? entry->value : entry->previous;
}
INTERNAL int64_t laxis_binding_store_row_value(struct laxis_environment *env,int64_t row,int64_t value) {
    env->rows[row].value=value;
    return value;
}
INTERNAL int64_t laxis_binding_value_kind(const struct laxis_environment *env,int64_t ref) {
    return laxis_arena_kind(env->arena,ref);
}
INTERNAL int64_t laxis_binding_name_length(const struct laxis_environment *env,int64_t ref) {
    return (int64_t)laxis_arena_text_view(env->arena,ref).length;
}
INTERNAL intptr_t laxis_binding_name_address(const struct laxis_environment *env,int64_t ref) {
    return (intptr_t)laxis_arena_text_view(env->arena,ref).data;
}
INTERNAL int64_t laxis_binding_symbol_slot_count(const struct laxis_environment *env) {
    return (int64_t)((const uint64_t*)env->arena)[0];
}
INTERNAL int64_t laxis_binding_symbol_allocate(const struct laxis_environment *env,
        const unsigned char *name,int64_t length) {
    return laxis_arena_symbol_allocate(env->arena,name,length);
}
extern int64_t laxis_native_symbol_scope_data(void*,int64_t);
INTERNAL int64_t laxis_binding_symbol_equal(const struct laxis_environment *env,int64_t ref,
        const unsigned char *name,int64_t length) {
    if (laxis_native_symbol_scope_data(env->arena,ref)) return 0;
    const struct text_view stored=laxis_arena_symbol_view(env->arena,ref);
    return stored.data && stored.length==(uint64_t)length && memcmp(stored.data,name,(size_t)length)==0;
}
int64_t laxis_environment_intern(struct laxis_environment *env,const unsigned char *name,int64_t length) {
    return env && env->arena ? laxis_reader_bindings_intern(env,name,length) : -3;
}
INTERNAL int64_t laxis_binding_name_equal(const struct laxis_environment *env,int64_t row,
        const unsigned char *name,int64_t length) {
    return laxis_binding_symbol_equal(env,env->rows[row].name,name,length);
}

int64_t laxis_environment_begin(struct laxis_environment *env) {
    return env && env->arena ? laxis_reader_bindings_begin(env) : -3;
}
int64_t laxis_environment_commit(struct laxis_environment *env) {
    return env && env->arena ? laxis_reader_bindings_commit(env) : -3;
}
int64_t laxis_environment_rollback(struct laxis_environment *env) {
    return env && env->arena ? laxis_reader_bindings_rollback(env) : -3;
}
int64_t laxis_environment_new_frame(struct laxis_environment *env,int64_t parent) {
    return env && env->arena ? laxis_reader_bindings_new_frame(env,parent) : -3;
}
/* Literal symbols emitted by the compiler use the same canonical interner
 * as seeded root names, not fresh stand-ins that compare unequal. */
INTERNAL int64_t laxis_native_intern_build_symbol(struct laxis_environment *env,
        const unsigned char *name,int64_t length) {
    if (!env || !env->arena || !name || length<1 || length>128) return -3;
    if (env->open) return laxis_environment_intern(env,name,length);
    int64_t status=laxis_environment_begin(env);
    if (status<0) return status;
    const int64_t symbol=laxis_environment_intern(env,name,length);
    status=symbol<0 ? symbol : laxis_environment_commit(env);
    if (status<0) (void)laxis_environment_rollback(env);
    return status<0 ? status : symbol;
}
int64_t laxis_environment_define(struct laxis_environment *env,int64_t frame,int64_t name,int64_t value) {
    return env && env->arena ? laxis_reader_bindings_define(env,frame,name,value) : -3;
}
int64_t laxis_environment_lookup(struct laxis_environment *env,int64_t frame,
        const unsigned char *name,int64_t length,int64_t preview) {
    return env && env->arena && length <= 1048576
        ? laxis_reader_bindings_lookup(env,frame,name,length,preview!=0) : -3;
}

int64_t laxis_environment_assign_root(struct laxis_environment *env,
        const unsigned char *name,int64_t length,int64_t value) {
    return env && env->arena && length<=1048576
        ? laxis_reader_bindings_assign_root(env,name,length,value) : -3;
}
