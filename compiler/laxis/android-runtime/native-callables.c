#include "native-callables.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>
#define INTERNAL __attribute__((visibility("hidden")))

extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_reader_native_install(struct laxis_environment*,
    const struct laxis_native_descriptor*,int64_t);
extern int64_t laxis_reader_native_initialize(struct laxis_environment*,int64_t);
extern int64_t laxis_reader_native_callable_arity(struct laxis_environment*,int64_t);
extern int64_t laxis_reader_native_make(struct laxis_environment*,int64_t);
extern int64_t laxis_reader_native_apply(struct laxis_environment*,int64_t,int64_t,
    const int64_t*,int64_t);

extern int64_t laxis_arena_scalar(void*,int64_t,int64_t);
extern int64_t laxis_arena_scalar_payload(void*,int64_t);

/* Transport for compiler-produced scalar entries, after generic admission. */
INTERNAL int64_t laxis_native_unbox_i64(struct laxis_environment *env,int64_t handle,int64_t *value) {
    if (laxis_arena_kind(env->arena,handle)!=3) return -52;
    *value=laxis_arena_scalar_payload(env->arena,handle);
    return 0;
}
INTERNAL int64_t laxis_native_startup_read_i64(struct laxis_environment *env,
        const unsigned char *name,int64_t length,int64_t *value) {
    if (!env->open) return -50;
    const int64_t handle=laxis_environment_lookup(env,0,name,length,1);
    return handle<0 ? handle : laxis_native_unbox_i64(env,handle,value);
}
struct laxis_native_text_view { const unsigned char *data; uint64_t length; };
extern struct laxis_native_text_view laxis_arena_text_view(void*,int64_t);

INTERNAL int64_t laxis_native_text_equal(void *arena,int64_t left,int64_t right) {
    const struct laxis_native_text_view a=laxis_arena_text_view(arena,left);
    const struct laxis_native_text_view b=laxis_arena_text_view(arena,right);
    return a.data && b.data && a.length==b.length && memcmp(a.data,b.data,(size_t)a.length)==0;
}

extern int64_t laxis_arena_text(void*,const unsigned char*,int64_t);
extern int64_t laxis_arena_cons(void*,int64_t,int64_t);

INTERNAL int64_t laxis_native_startup_read(struct laxis_environment *env,
        const unsigned char *name,int64_t length) {
    return env->open ? laxis_environment_lookup(env,0,name,length,1) : -50;
}
INTERNAL int64_t laxis_native_startup_literal_text(struct laxis_environment *env,
        const unsigned char *bytes,int64_t length) {
    const int64_t handle=laxis_arena_text(env->arena,bytes,length);
    return handle<0 ? -53 : handle;
}
INTERNAL int64_t laxis_native_startup_bool(struct laxis_environment *env,int64_t word) {
    const int64_t handle=laxis_arena_scalar(env->arena,4,word);
    return handle<0 ? -53 : handle;
}
INTERNAL int64_t laxis_native_startup_pair(struct laxis_environment *env,
        int64_t head,int64_t tail) {
    const int64_t handle=laxis_arena_cons(env->arena,head,tail);
    return handle<0 ? -53 : handle;
}

INTERNAL int64_t laxis_native_box_i64(struct laxis_environment *env,int64_t value) {
    const int64_t handle=laxis_arena_scalar(env->arena,3,value);
    return handle<0 ? -53 : handle;
}

/* Machine-format transports. LAXIS selects the numeric lane; this shim
 * implements bit conversion and the same widened arithmetic on Android. */
static double f64_from_bits(int64_t bits) {
    double value;
    memcpy(&value,&bits,sizeof value);
    return value;
}
INTERNAL int64_t laxis_native_box_f64(struct laxis_environment *env,int64_t bits) {
    if (!isfinite(f64_from_bits(bits))) return -59;
    const int64_t handle=laxis_arena_scalar(env->arena,9,bits);
    return handle<0 ? -53 : handle;
}
INTERNAL int64_t laxis_native_f64_eq(int64_t left,int64_t right) {
    return f64_from_bits(left)==f64_from_bits(right);
}
INTERNAL int64_t laxis_native_add_real(struct laxis_environment *env,
        int64_t left,int64_t right,int64_t left_real,int64_t right_real) {
    const long double a=left_real ? (long double)f64_from_bits(left) : (long double)left;
    const long double b=right_real ? (long double)f64_from_bits(right) : (long double)right;
    const double result=(double)(a+b);
    int64_t bits;
    memcpy(&bits,&result,sizeof bits);
    return laxis_native_box_f64(env,bits);
}

extern struct laxis_native_text_view laxis_arena_bigint_view(void*,int64_t);
extern int64_t laxis_arena_bigint_allocate(void*,const unsigned char*,int64_t);

/* Allocation and byte transport only; the LAXIS kernel computes carry,
 * sign extension and the canonical result width. */
INTERNAL int64_t laxis_native_box_bigint(struct laxis_environment *env,
        const unsigned char *bytes,int64_t length) {
    if (!bytes || length<1 || length>1048576) return -53;
    if (length>1) {
        const unsigned char top=bytes[length-1], below=bytes[length-2];
        if ((top==0 && below<128) || (top==255 && below>=128)) return -52;
    }
    const int64_t handle=laxis_arena_bigint_allocate(env->arena,bytes,length);
    return handle<0 ? -53 : handle;
}
INTERNAL int64_t laxis_native_bigint_equal(void *arena,int64_t left,int64_t right) {
    const struct laxis_native_text_view a=laxis_arena_bigint_view(arena,left);
    const struct laxis_native_text_view b=laxis_arena_bigint_view(arena,right);
    return a.data && b.data && a.length==b.length && memcmp(a.data,b.data,(size_t)a.length)==0;
}
INTERNAL int64_t laxis_native_bigint_width(void *arena,int64_t handle) {
    return (int64_t)laxis_arena_bigint_view(arena,handle).length;
}
INTERNAL int64_t laxis_native_bigint_byte(void *arena,int64_t handle,int64_t index) {
    const struct laxis_native_text_view value=laxis_arena_bigint_view(arena,handle);
    if (!value.data || !value.length || index<0) return -52;
    if ((uint64_t)index<value.length) return value.data[index];
    return value.data[value.length-1]>=128 ? 255 : 0;
}
INTERNAL int64_t laxis_native_word_byte(void *arena,int64_t handle,int64_t index) {
    const int64_t value=laxis_arena_scalar_payload(arena,handle);
    if (index<0) return -52;
    if (index>=8) return value<0 ? 255 : 0;
    return ((uint64_t)value>>(8*(unsigned)index))&255;
}
INTERNAL void *laxis_native_bigint_buffer(int64_t length) {
    return length>0 && length<=1048577 ? malloc((size_t)length) : NULL;
}
INTERNAL int64_t laxis_native_bigint_store(unsigned char *buffer,int64_t index,int64_t byte) {
    buffer[index]=(unsigned char)byte;
    return 0;
}
INTERNAL int64_t laxis_native_bigint_load(const unsigned char *buffer,int64_t index) {
    return buffer[index];
}
INTERNAL int64_t laxis_native_bigint_release(void *buffer,int64_t result) {
    free(buffer);
    return result;
}

INTERNAL int64_t laxis_native_installed(const struct laxis_environment *env) {
    return env->native_count;
}
INTERNAL int64_t laxis_native_pristine(const struct laxis_environment *env) {
    return !env->open && env->committed_frames==1 && env->committed_rows==0;
}
INTERNAL int64_t laxis_native_store_catalogue(struct laxis_environment *env,
        const struct laxis_native_descriptor *entries,int64_t count) {
    env->native_entries=entries;
    env->native_count=count;
    return 0;
}
INTERNAL int64_t laxis_native_descriptor_arity(const struct laxis_native_descriptor *entries,int64_t i) {
    return entries[i].entry ? entries[i].arity : -1;
}
INTERNAL int64_t laxis_native_arity(const struct laxis_environment *env,int64_t i) {
    return env->native_entries[i].arity;
}
INTERNAL void *laxis_native_arena(const struct laxis_environment *env) {
    return env->arena;
}
INTERNAL int64_t laxis_native_arg_kind(struct laxis_environment *env,const int64_t *args,int64_t i) {
    return laxis_arena_kind(env->arena,args[i]);
}
INTERNAL int64_t laxis_native_dispatch(struct laxis_environment *env,int64_t i,
        const int64_t *args,int64_t argc) {
    return env->native_entries[i].entry(env,args,argc);
}
int64_t laxis_native_catalogue_install(struct laxis_environment *env,
        const struct laxis_native_descriptor *entries,int64_t count) {
    return env && env->arena ? laxis_reader_native_install(env,entries,count) : -50;
}
int64_t laxis_native_initializer(struct laxis_environment *env,int64_t index) {
    return env && env->arena && env->open ? laxis_reader_native_initialize(env,index) : -50;
}
/* Private compiler ABI. Descriptors are emitted in relro, never decoded
 * from source, user values or an image. Capture lists hold local handles. */
struct laxis_closure_descriptor { int64_t arity, captures; laxis_native_entry entry; };
struct laxis_closure_slot { const struct laxis_closure_descriptor *code; int64_t captures; };
extern struct laxis_closure_slot laxis_native_closure_slot_read(void *,int64_t);
extern int64_t laxis_native_closure_slot_new(void *,const struct laxis_closure_descriptor *,int64_t);
extern int64_t laxis_arena_car(void *,int64_t);
extern int64_t laxis_arena_cdr(void *,int64_t);

INTERNAL int64_t laxis_native_closure_new(struct laxis_environment *env,
        const struct laxis_closure_descriptor *code,int64_t captures) {
    const int64_t handle=laxis_native_closure_slot_new(env->arena,code,captures);
    return handle<0 ? -53 : handle;
}
INTERNAL int64_t laxis_native_closure_arity(struct laxis_environment *env,int64_t handle) {
    const struct laxis_closure_slot slot=laxis_native_closure_slot_read(env->arena,handle);
    return slot.code ? slot.code->arity : -50;
}
INTERNAL int64_t laxis_native_closure_dispatch(struct laxis_environment *env,int64_t handle,
        const int64_t *args,int64_t argc) {
    const struct laxis_closure_slot slot=laxis_native_closure_slot_read(env->arena,handle);
    if (!slot.code || argc<0 || argc>8 || slot.code->captures<0 ||
        slot.code->captures>8-argc) return -50;
    int64_t actual[8], list=slot.captures;
    for (int64_t i=0;i<argc;++i) actual[i]=args[i];
    for (int64_t i=0;i<slot.code->captures;++i) {
        if (laxis_arena_kind(env->arena,list)!=2) return -52;
        actual[argc+i]=laxis_arena_car(env->arena,list);
        if (laxis_arena_kind(env->arena,actual[argc+i])!=12) return -52;
        list=laxis_arena_cdr(env->arena,list);
    }
    if (list) return -52;
    return slot.code->entry(env,actual,argc+slot.code->captures);
}

extern int64_t laxis_native_cell_slot_new(void *,int64_t);
extern int64_t laxis_native_cell_slot_read(void *,int64_t);
extern int64_t laxis_native_cell_slot_store(void *,int64_t,int64_t);

INTERNAL int64_t laxis_native_cell_new(struct laxis_environment *env,int64_t value) {
    if (laxis_arena_kind(env->arena,value)<0) return -52;
    const int64_t handle=laxis_native_cell_slot_new(env->arena,value);
    return handle<0 ? -53 : handle;
}
INTERNAL int64_t laxis_native_cell_get(struct laxis_environment *env,int64_t cell) {
    const int64_t value=laxis_native_cell_slot_read(env->arena,cell);
    return value<0 ? -52 : value;
}
INTERNAL int64_t laxis_native_cell_set(struct laxis_environment *env,int64_t cell,int64_t value) {
    if (laxis_arena_kind(env->arena,cell)!=12 || laxis_arena_kind(env->arena,value)<0) return -52;
    // Storage older than an open activation transaction cannot be rolled back.
    if (env->open && (uint64_t)cell<=env->saved_slots) return -50;
    return laxis_native_cell_slot_store(env->arena,cell,value);
}

int64_t laxis_native_callable_arity(struct laxis_environment *env,int64_t handle) {
    return env && env->arena ? laxis_reader_native_callable_arity(env,handle) : -50;
}

int64_t laxis_native_function_new(struct laxis_environment *env,int64_t index) {
    return env && env->arena ? laxis_reader_native_make(env,index) : -50;
}
int64_t laxis_native_call(struct laxis_environment *env,int64_t function,int64_t expected,
        const int64_t *args,int64_t argc) {
    return env && env->arena ? laxis_reader_native_apply(env,function,expected,args,argc) : -50;
}
int64_t laxis_native_call_binding(struct laxis_environment *env,int64_t frame,
        const unsigned char *name,int64_t length,int64_t expected,
        const int64_t *args,int64_t argc,int64_t preview) {
    if (!env || !env->arena) return -50;
    const int64_t fn=laxis_environment_lookup(env,frame,name,length,preview);
    return fn < 0 ? fn : laxis_native_call(env,fn,expected,args,argc);
}
