#define _GNU_SOURCE
#include "native-callables.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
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
struct native_dictionary_row { int64_t key,value; };
extern int64_t laxis_arena_dictionary_allocate(void *,const unsigned char *,int64_t);
extern struct laxis_native_text_view laxis_arena_dictionary_view(void *,int64_t);

INTERNAL struct native_dictionary_row *laxis_native_dictionary_buffer(int64_t capacity) {
    return capacity>0 && capacity<=8192 ? calloc((size_t)capacity,sizeof(struct native_dictionary_row)) : NULL;
}
INTERNAL int64_t laxis_native_dictionary_store(struct native_dictionary_row *rows,
        int64_t at,int64_t key,int64_t value) {
    rows[at]=(struct native_dictionary_row){key,value};
    return 0;
}
INTERNAL int64_t laxis_native_dictionary_scratch_key(const struct native_dictionary_row *rows,int64_t at) {
    return rows[at].key;
}
INTERNAL int64_t laxis_native_dictionary_finish(void *arena,struct native_dictionary_row *rows,
        int64_t capacity,int64_t status) {
    int64_t result=status<0 ? status : laxis_arena_dictionary_allocate(arena,
        (const unsigned char *)rows,capacity*(int64_t)sizeof *rows);
    free(rows);
    return result==-1 ? -53 : result;
}
INTERNAL int64_t laxis_native_dictionary_capacity(void *arena,int64_t value) {
    const struct laxis_native_text_view view=laxis_arena_dictionary_view(arena,value);
    return view.data && view.length>=sizeof(struct native_dictionary_row) &&
        view.length%sizeof(struct native_dictionary_row)==0
        ? (int64_t)(view.length/sizeof(struct native_dictionary_row)) : -52;
}
INTERNAL int64_t laxis_native_dictionary_read(void *arena,int64_t value,int64_t at,int64_t field) {
    const struct laxis_native_text_view view=laxis_arena_dictionary_view(arena,value);
    if (!view.data || at<0 || (uint64_t)at>=view.length/sizeof(struct native_dictionary_row)) return -52;
    struct native_dictionary_row row;
    memcpy(&row,view.data+(size_t)at*sizeof row,sizeof row);
    return field ? row.value : row.key;
}

extern struct laxis_native_text_view laxis_arena_text_view(void*,int64_t);

INTERNAL int64_t laxis_native_text_equal(void *arena,int64_t left,int64_t right) {
    const struct laxis_native_text_view a=laxis_arena_text_view(arena,left);
    const struct laxis_native_text_view b=laxis_arena_text_view(arena,right);
    return a.data && b.data && a.length==b.length && memcmp(a.data,b.data,(size_t)a.length)==0;
}

/* Byte search is length delimited; embedded NUL is ordinary text data. */
INTERNAL int64_t laxis_native_text_search(void *arena,int64_t text,int64_t needle,int64_t prefix) {
    const struct laxis_native_text_view a=laxis_arena_text_view(arena,text);
    const struct laxis_native_text_view b=laxis_arena_text_view(arena,needle);
    if (!b.length) return 1;
    if (b.length>a.length) return 0;
    if (prefix==1) return memcmp(a.data,b.data,(size_t)b.length)==0;
    if (prefix==2) return memcmp(a.data+a.length-b.length,b.data,(size_t)b.length)==0;
    return memmem(a.data,(size_t)a.length,b.data,(size_t)b.length)!=NULL;
}

/* Inputs are checked as text by compiled LAXIS before entering this byte adapter. */
INTERNAL int64_t laxis_native_text_find(void *arena,int64_t text,int64_t needle) {
    const struct laxis_native_text_view a=laxis_arena_text_view(arena,text);
    const struct laxis_native_text_view b=laxis_arena_text_view(arena,needle);
    if (!b.length) return 0;
    if (b.length>a.length) return -1;
    const unsigned char *position=memmem(a.data,(size_t)a.length,b.data,(size_t)b.length);
    return position ? (int64_t)(position-a.data) : -1;
}

extern int64_t laxis_arena_text(void*,const unsigned char*,int64_t);
extern int64_t laxis_arena_cons(void*,int64_t,int64_t);

extern struct laxis_native_text_view laxis_arena_symbol_view(void*,int64_t);
extern int64_t laxis_arena_generated_symbol(void*,const unsigned char*,int64_t);
INTERNAL int64_t laxis_native_gensym_serial(struct laxis_environment *env) {
    return env->native_gensym_serial;
}
INTERNAL int64_t laxis_native_gensym_store(struct laxis_environment *env,int64_t serial) {
    env->native_gensym_serial=serial;
    return serial;
}
INTERNAL int64_t laxis_native_gensym_box(struct laxis_environment *env,int64_t serial) {
    unsigned char name[32];
    const int size=snprintf((char*)name,sizeof name,"%%generated-%lld",(long long)serial);
    if (size<=0 || (size_t)size>=sizeof name) return -53;
    const int64_t value=laxis_arena_generated_symbol(env->arena,name,size);
    return value<0 ? -53 : value;
}

INTERNAL int64_t laxis_native_symbol_hygiene_prefix(void *arena,int64_t value) {
    static const char prefix[]="%hygiene-";
    const struct laxis_native_text_view name=laxis_arena_symbol_view(arena,value);
    return name.data && name.length>=sizeof prefix-1 && memcmp(name.data,prefix,sizeof prefix-1)==0;
}
extern int64_t laxis_reader_native_condition_field(struct laxis_environment*,int64_t,int64_t);
extern int64_t laxis_reader_native_condition_family_match(int64_t,int64_t,int64_t);

/* Ordinals are the bridge to native_condition_family_match in LAXIS. */
static int64_t condition_name_class(struct laxis_native_text_view name) {
    static const char *const names[]={
        "", "condition", "default", "error", "warning", "arithmetic-error",
        "division-by-zero", "runtime-error", "unbound-symbol", "type-error",
        "arity-error", "assertion-error", "host-exception"
    };
    for (size_t i=1;i<sizeof names/sizeof names[0];++i) {
        const size_t size=strlen(names[i]);
        if (name.length==size && memcmp(name.data,names[i],size)==0)
            return (int64_t)i;
    }
    return 0;
}
static struct laxis_native_text_view condition_normal_name(struct laxis_native_text_view name) {
    if (name.length && name.data[0]==':') { ++name.data; --name.length; }
    return name;
}
INTERNAL int64_t laxis_native_condition_matches(struct laxis_environment *env,
        const unsigned char *expected,int64_t length,int64_t condition) {
    if (!expected || length<1 || length>512) return -52;
    const int64_t type=laxis_reader_native_condition_field(env,condition,0);
    if (type<0) return type;
    const struct laxis_native_text_view actual=condition_normal_name(laxis_arena_symbol_view(env->arena,type));
    const struct laxis_native_text_view wanted=condition_normal_name(
        (struct laxis_native_text_view){expected,(uint64_t)length});
    if (!actual.data) return -52;
    const int64_t exact=actual.length==wanted.length &&
        memcmp(actual.data,wanted.data,(size_t)wanted.length)==0;
    return laxis_reader_native_condition_family_match(
        condition_name_class(wanted),condition_name_class(actual),exact);
}

/* Dynamic handler groups are borrowed from live compiled frames. */
struct laxis_native_handler_group {
    struct laxis_native_handler_group *previous;
    int64_t bindings;
};
_Static_assert(sizeof(struct laxis_native_handler_group)==16, "ARM64 handler group ABI");
INTERNAL void laxis_native_handlers_enter(struct laxis_environment *env,
        struct laxis_native_handler_group *group,int64_t bindings) {
    *group=(struct laxis_native_handler_group){env->native_handler_group,bindings};
    env->native_handler_group=group;
}
INTERNAL int64_t laxis_native_handlers_leave(struct laxis_environment *env,
        struct laxis_native_handler_group *group,int64_t result) {
    env->native_handler_group=group->previous;
    return result;
}
INTERNAL struct laxis_native_handler_group *laxis_native_handlers_current(struct laxis_environment *env) {
    return env->native_handler_group;
}
INTERNAL struct laxis_native_handler_group *laxis_native_handlers_previous(struct laxis_native_handler_group *group) {
    return group->previous;
}
INTERNAL int64_t laxis_native_handlers_bindings(struct laxis_native_handler_group *group) {
    return group->bindings;
}
INTERNAL int64_t laxis_native_handlers_publish(struct laxis_environment *env,
        struct laxis_native_handler_group *group) {
    env->native_handler_group=group;
    return 0;
}
INTERNAL int64_t laxis_native_handler_matches(struct laxis_environment *env,int64_t type,int64_t value) {
    const struct laxis_native_text_view name=laxis_arena_symbol_view(env->arena,type);
    if (!name.data || name.length>512) return -52;
    return laxis_native_condition_matches(env,name.data,(int64_t)name.length,value);
}

INTERNAL int64_t laxis_native_condition_type(struct laxis_environment *env,int64_t value) {
    return laxis_reader_native_condition_field(env,value,0);
}
INTERNAL int64_t laxis_native_condition_message(struct laxis_environment *env,int64_t value) {
    return laxis_reader_native_condition_field(env,value,1);
}
INTERNAL int64_t laxis_native_condition_data(struct laxis_environment *env,int64_t value) {
    return laxis_reader_native_condition_field(env,value,2);
}
INTERNAL int64_t laxis_native_condition_cause(struct laxis_environment *env,int64_t value) {
    return laxis_reader_native_condition_field(env,value,3);
}

INTERNAL int64_t laxis_native_startup_read(struct laxis_environment *env,
        const unsigned char *name,int64_t length) {
    return env->open ? laxis_environment_lookup(env,0,name,length,1) : -50;
}
INTERNAL int64_t laxis_native_startup_literal_text(struct laxis_environment *env,
        const unsigned char *bytes,int64_t length) {
    const int64_t handle=laxis_arena_text(env->arena,bytes,length);
    return handle<0 ? -53 : handle;
}
INTERNAL int64_t laxis_native_empty_syntax_text(struct laxis_environment *env) {
    return laxis_native_startup_literal_text(env,NULL,0);
}

/* Compiler-provided stack storage. No arena allocation on entry or exit. */
struct laxis_native_trace_frame {
    struct laxis_native_trace_frame *previous;
    const unsigned char *name;
    int64_t length;
    unsigned depth;
};
_Static_assert(sizeof(struct laxis_native_trace_frame)==32, "ARM64 trace frame ABI");
INTERNAL int64_t laxis_native_trace_enter(struct laxis_environment *env,
        struct laxis_native_trace_frame *frame,const unsigned char *name,int64_t length) {
    enum { STUDIO_NATIVE_FRAME_LIMIT=96 };
    struct laxis_native_trace_frame *previous=env->native_trace_frame;
    const unsigned depth=previous ? previous->depth+1 : 1;
    if (depth>STUDIO_NATIVE_FRAME_LIMIT) return -53;
    *frame=(struct laxis_native_trace_frame){previous,name,length,depth};
    env->native_trace_frame=frame;
    return 0;
}
INTERNAL int64_t laxis_native_trace_leave(struct laxis_environment *env,
        struct laxis_native_trace_frame *frame,int64_t result) {
    env->native_trace_frame=frame->previous;
    return result;
}
INTERNAL struct laxis_native_trace_frame *laxis_native_trace_current(struct laxis_environment *env) {
    return env->open ? NULL : env->native_trace_frame;
}
INTERNAL struct laxis_native_trace_frame *laxis_native_trace_previous(struct laxis_native_trace_frame *frame) {
    return frame->previous;
}
INTERNAL int64_t laxis_native_trace_name(struct laxis_environment *env,struct laxis_native_trace_frame *frame) {
    return laxis_native_startup_literal_text(env,frame->name,frame->length);
}
INTERNAL int64_t laxis_native_trace_label(struct laxis_environment *env,int64_t index) {
    static const char *const labels[]={"<unknown>","function","truncated","older frames omitted"};
    if (index<0 || index>=4) return -52;
    const char *name=labels[index];
    return laxis_native_startup_literal_text(env,(const unsigned char *)name,(int64_t)strlen(name));
}

/* Source reader transport: semantics and classification stay in LAXIS. */
extern int64_t laxis_native_intern_build_symbol(struct laxis_environment*,const unsigned char*,int64_t);
INTERNAL int64_t laxis_native_source_symbol(struct laxis_environment *env,int64_t source,int64_t begin,int64_t end) {
    if (!env || !env->arena || begin<0 || end<=begin || end-begin>128) return -52;
    const struct laxis_native_text_view view=laxis_arena_text_view(env->arena,source);
    if (!view.data || (uint64_t)end>view.length) return -52;
    return laxis_native_intern_build_symbol(env,view.data+begin,end-begin);
}
INTERNAL int64_t laxis_native_source_prefix(struct laxis_environment *env,int64_t kind) {
    static const char *const names[]={"quote","quasiquote","unquote","unquote-splicing"};
    if (kind<0 || kind>3) return -52;
    return laxis_native_intern_build_symbol(env,(const unsigned char*)names[kind],(int64_t)strlen(names[kind]));
}

static int64_t box_immutable_scalar(struct laxis_environment *env,int64_t kind,
        int64_t word,int64_t *committed) {
    if (committed && *committed>0) return *committed;
    const int64_t handle=laxis_arena_scalar(env->arena,kind,word);
    if (handle<0) return -53;
    if (committed && !env->open) *committed=handle;
    return handle;
}
INTERNAL int64_t laxis_native_startup_bool(struct laxis_environment *env,int64_t word) {
    if (word<0 || word>1) return -53;
    return box_immutable_scalar(env,4,word,&env->boxed_boolean[word]);
}
INTERNAL int64_t laxis_native_startup_pair(struct laxis_environment *env,
        int64_t head,int64_t tail) {
    const int64_t handle=laxis_arena_cons(env->arena,head,tail);
    return handle<0 ? -53 : handle;
}

INTERNAL int64_t laxis_native_box_unit(struct laxis_environment *env) {
    return box_immutable_scalar(env,14,0,&env->boxed_unit);
}
INTERNAL int64_t laxis_native_unit_predicate(struct laxis_environment *env,int64_t value) {
    const int64_t kind=laxis_arena_kind(env->arena,value);
    return kind<0 ? -52 : laxis_native_startup_bool(env,kind==14);
}

INTERNAL int64_t laxis_native_symbol_predicate(struct laxis_environment *env,int64_t value) {
    const int64_t kind=laxis_arena_kind(env->arena,value);
    return kind<0 ? -52 : laxis_native_startup_bool(env,kind==7);
}

INTERNAL int64_t laxis_native_box_i64(struct laxis_environment *env,int64_t value) {
    return box_immutable_scalar(env,3,value,NULL);
}
INTERNAL int64_t laxis_native_box_literal_i64(struct laxis_environment *env,int64_t value) {
    int64_t *cached=value>=-8 && value<=128 ? &env->boxed_small_word[value+8] : NULL;
    return box_immutable_scalar(env,3,value,cached);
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
INTERNAL int64_t laxis_native_float_order(int64_t left,int64_t right,
        int64_t left_real,int64_t right_real) {
    if (left_real && right_real) return f64_from_bits(left)<f64_from_bits(right);
    const int64_t word=left_real ? right : left;
    const double real=f64_from_bits(left_real ? left : right);
    if (real>=0x1p63) return !left_real;
    if (real< -0x1p63) return left_real;
    /* A finite f64 in this range can be truncated to a signed machine
     * integer without converting the original integer to a rounded f64. */
    const int64_t truncated=(int64_t)real;
    if (word!=truncated) return left_real ? truncated<word : word<truncated;
    return left_real ? real<(double)truncated : (double)truncated<real;
}
INTERNAL int64_t laxis_native_word_float_eq(int64_t word,int64_t real_bits) {
    const double real=f64_from_bits(real_bits);
    if (!(real>=-0x1p63 && real<0x1p63)) return 0;
    /* Check the integer first so conversion to double cannot round it into
     * equality (for example 2^53+1 and 2^53). */
    return (int64_t)real==word && (double)word==real;
}
/* Byte storage for the compiled LAXIS text writer. */
/* Byte and arena transport only. Line boundaries and indexing policy live in LAXIS. */
extern int64_t laxis_arena_line_index_allocate(void*,const unsigned char*,int64_t);
extern struct laxis_native_text_view laxis_arena_line_index_view(void*,int64_t);

INTERNAL int64_t laxis_native_text_size(void *arena,int64_t text) {
    const struct laxis_native_text_view v=laxis_arena_text_view(arena,text);
    return v.data ? (int64_t)v.length : -52;
}
INTERNAL int64_t laxis_native_text_next_lf(void *arena,int64_t text,int64_t start) {
    const struct laxis_native_text_view v=laxis_arena_text_view(arena,text);
    if (!v.data || start<0 || (uint64_t)start>v.length) return -52;
    const unsigned char *lf=memchr(v.data+start,'\n',(size_t)(v.length-(uint64_t)start));
    return lf ? (int64_t)(lf-v.data) : (int64_t)v.length;
}
INTERNAL int64_t laxis_native_text_byte(void *arena,int64_t text,int64_t i) {
    const struct laxis_native_text_view v=laxis_arena_text_view(arena,text);
    return v.data && i>=0 && (uint64_t)i<v.length ? v.data[i] : -52;
}
INTERNAL int64_t laxis_native_text_copy_slice(struct laxis_environment *env,
        int64_t text,int64_t start,int64_t end) {
    const struct laxis_native_text_view v=laxis_arena_text_view(env->arena,text);
    if (!v.data || start<0 || end<start || (uint64_t)end>v.length) return -52;
    return laxis_native_startup_literal_text(env,v.data+start,end-start);
}

INTERNAL uint32_t *laxis_native_line_buffer(int64_t count) {
    return count>0 && count<=262144 ? calloc((size_t)count,sizeof(uint32_t)) : NULL;
}
INTERNAL int64_t laxis_native_line_store(uint32_t *buffer,int64_t index,int64_t value) {
    buffer[index]=(uint32_t)value;
    return 0;
}
INTERNAL int64_t laxis_native_line_finish(void *arena,uint32_t *buffer,int64_t count) {
    const int64_t result=laxis_arena_line_index_allocate(arena,
        (const unsigned char*)buffer,count*(int64_t)sizeof(uint32_t));
    free(buffer);
    return result<0 ? -53 : result;
}
INTERNAL int64_t laxis_native_line_words(void *arena,int64_t handle) {
    const struct laxis_native_text_view v=laxis_arena_line_index_view(arena,handle);
    return v.data && v.length>=4 && v.length%4==0 ? (int64_t)(v.length/4) : -52;
}
INTERNAL int64_t laxis_native_line_load(void *arena,int64_t handle,int64_t word) {
    const struct laxis_native_text_view v=laxis_arena_line_index_view(arena,handle);
    if (!v.data || word<0 || (uint64_t)word>=v.length/4) return -52;
    uint32_t value;
    memcpy(&value,v.data+word*4,sizeof(value));
    return value;
}

struct native_text_sink { unsigned char *data; size_t length, capacity; };
enum { NATIVE_TEXT_BYTES=1048576 };
INTERNAL struct native_text_sink *laxis_native_text_sink_new(void) {
    return calloc(1,sizeof(struct native_text_sink));
}
static int64_t text_sink_append(struct native_text_sink *sink,const unsigned char *data,size_t size) {
    if (size>NATIVE_TEXT_BYTES-sink->length) return -53;
    if (!size) return 0;
    const size_t total=sink->length+size;
    if (total>sink->capacity) {
        size_t next=sink->capacity ? sink->capacity : 64;
        while (next<total) next*=2;
        unsigned char *buffer=realloc(sink->data,next);
        if (!buffer) return -53;
        sink->data=buffer;
        sink->capacity=next;
    }
    memcpy(sink->data+sink->length,data,size);
    sink->length=total;
    return 0;
}
INTERNAL int64_t laxis_native_text_sink_byte(struct native_text_sink *sink,int64_t byte) {
    const unsigned char value=(unsigned char)byte;
    return text_sink_append(sink,&value,1);
}
INTERNAL int64_t laxis_native_text_sink_value(struct native_text_sink *sink,void *arena,
        int64_t value,int64_t kind) {
    const struct laxis_native_text_view view=kind==1
        ? laxis_arena_text_view(arena,value) : laxis_arena_symbol_view(arena,value);
    return view.data || (!view.length && kind==1)
        ? text_sink_append(sink,view.data,(size_t)view.length) : -52;
}
INTERNAL int64_t laxis_native_text_sink_done(struct laxis_environment *env,
        struct native_text_sink *sink,int64_t status) {
    const int64_t value=status<0 ? status
        : laxis_native_startup_literal_text(env,sink->data,(int64_t)sink->length);
    free(sink->data);
    free(sink);
    return value;
}
INTERNAL int64_t laxis_native_text_arg(const int64_t *args,int64_t index) {
    return args[index];
}
INTERNAL int64_t laxis_native_word_div10(int64_t word) {
    return word/10;
}

INTERNAL int64_t laxis_native_add_real(struct laxis_environment *env,
        int64_t left,int64_t right,int64_t left_real,int64_t right_real,int64_t subtract) {
    const long double a=left_real ? (long double)f64_from_bits(left) : (long double)left;
    const long double b=right_real ? (long double)f64_from_bits(right) : (long double)right;
    const double result=(double)(subtract ? a-b : a+b);
    int64_t bits;
    memcpy(&bits,&result,sizeof bits);
    return laxis_native_box_f64(env,bits);
}

INTERNAL int64_t laxis_native_mul_real(struct laxis_environment *env,
        int64_t left,int64_t right,int64_t left_real,int64_t right_real) {
    const long double a=left_real ? (long double)f64_from_bits(left) : (long double)left;
    const long double b=right_real ? (long double)f64_from_bits(right) : (long double)right;
    const double result=(double)(a*b);
    int64_t bits;
    memcpy(&bits,&result,sizeof bits);
    return laxis_native_box_f64(env,bits);
}

/* Condition construction uses the same canonical symbol and condition ABI
 * as a raise from compiled source. */
extern int64_t laxis_native_intern_build_symbol(struct laxis_environment*,const unsigned char*,int64_t);
extern int64_t laxis_reader_native_condition_make(struct laxis_environment*,int64_t,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_native_condition_raise(struct laxis_environment*,int64_t);
INTERNAL int64_t laxis_native_numeric_condition(struct laxis_environment *env,int64_t overflow) {
    const char *type=overflow ? ":arithmetic-error" : ":division-by-zero";
    const char *message=overflow ? "floating result out of range" : "division by zero";
    const int64_t symbol=laxis_native_intern_build_symbol(env,(const unsigned char*)type,(int64_t)strlen(type));
    if (symbol<0) return symbol;
    const int64_t text=laxis_native_startup_literal_text(env,(const unsigned char*)message,(int64_t)strlen(message));
    if (text<0) return text;
    const int64_t condition=laxis_reader_native_condition_make(env,symbol,text,0,0);
    return condition<0 ? condition : laxis_reader_native_condition_raise(env,condition);
}
INTERNAL int64_t laxis_native_div_real(struct laxis_environment *env,
        int64_t left,int64_t right,int64_t left_real,int64_t right_real,int64_t remainder) {
    const long double a=left_real ? (long double)f64_from_bits(left) : (long double)left;
    const long double b=right_real ? (long double)f64_from_bits(right) : (long double)right;
    if (b==0) return laxis_native_numeric_condition(env,0);
    const double result=(double)(remainder ? fmodl(a,b) : a/b);
    if (!isfinite(result)) return laxis_native_numeric_condition(env,1);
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
INTERNAL int64_t laxis_native_studio_function(struct laxis_environment *env,
        const struct laxis_closure_descriptor *code,int64_t index) {
    if (!env || !env->arena || env->open || !env->timer_session || !code ||
        index<0 || index>=LAXIS_STUDIO_LINKED_FUNCTIONS || code->captures || !code->entry ||
        code->arity<0 || code->arity>8) return -50;
    int64_t handle=env->studio_linked_functions[index];
    if (handle) {
        const struct laxis_closure_slot existing=laxis_native_closure_slot_read(env->arena,handle);
        return existing.code==code ? handle : -50;
    }
    handle=laxis_native_closure_new(env,code,0);
    if (handle>0) env->studio_linked_functions[index]=handle;
    return handle;
}

extern int64_t laxis_reader_native_read_car(struct laxis_environment*,int64_t);
static int64_t studio_car_entry(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 && args ? laxis_reader_native_read_car(env,args[0]) : -51;
}
/* Literal sites are linker-owned addresses, never guest-provided values.
 * Cold-session handles are canonical per site. Disallow transactions so
 * rollback cannot leave a cached reference to an expired arena slot. */
static struct laxis_studio_literal *studio_literal_slot(struct laxis_environment *env,
        const void *site) {
    const size_t count=LAXIS_STUDIO_LITERAL_SLOTS;
    size_t index=((uintptr_t)site>>2)%count;
    for (size_t probed=0;probed<count;++probed) {
        struct laxis_studio_literal *slot=&env->studio_literals[index];
        if (!slot->site || slot->site==site) return slot;
        index=(index+1)%count;
    }
    return NULL;
}
INTERNAL int64_t laxis_native_studio_literal_get(struct laxis_environment *env,const void *site) {
    if (!env || !env->arena || env->open || !env->timer_session || !site) return -50;
    struct laxis_studio_literal *slot=studio_literal_slot(env,site);
    return slot ? slot->value : -53;
}
INTERNAL int64_t laxis_native_studio_literal_put(struct laxis_environment *env,const void *site,
        int64_t value) {
    if (!env || !env->arena || env->open || !env->timer_session || !site ||
        laxis_arena_kind(env->arena,value)!=2) return -50;
    struct laxis_studio_literal *slot=studio_literal_slot(env,site);
    if (!slot) return -53;
    if (slot->site) return slot->value;
    *slot=(struct laxis_studio_literal){site,value};
    return value;
}

INTERNAL int64_t laxis_native_studio_car_function(struct laxis_environment *env) {
    static const struct laxis_closure_descriptor code={1,0,studio_car_entry};
    if (!env || !env->arena || env->open || !env->timer_session) return -50;
    if (env->studio_car_function>0) return env->studio_car_function;
    const int64_t value=laxis_native_closure_new(env,&code,0);
    if (value>0) env->studio_car_function=value;
    return value;
}

/* Canonical fixed-arity values reuse the direct-call primitives.
 * These adapters only unpack the standard closure call ABI. */
#define STUDIO_BINARY_ADAPTER(name,primitive) \
    extern int64_t primitive(struct laxis_environment*,int64_t,int64_t); \
    static int64_t studio_primitive_##name(struct laxis_environment *env, \
            const int64_t *args,int64_t count) { \
        return count==2 && args ? primitive(env,args[0],args[1]) : -51; \
    }
STUDIO_BINARY_ADAPTER(add,laxis_reader_native_value_add)
STUDIO_BINARY_ADAPTER(sub,laxis_reader_native_value_sub)
STUDIO_BINARY_ADAPTER(product,laxis_reader_native_value_product)
STUDIO_BINARY_ADAPTER(less,laxis_reader_native_less)
STUDIO_BINARY_ADAPTER(greater,laxis_reader_native_greater)
STUDIO_BINARY_ADAPTER(at_most,laxis_reader_native_at_most)
STUDIO_BINARY_ADAPTER(at_least,laxis_reader_native_at_least)
STUDIO_BINARY_ADAPTER(equal,laxis_reader_native_numeric_equal)
STUDIO_BINARY_ADAPTER(divide,laxis_reader_native_value_divide)
STUDIO_BINARY_ADAPTER(remainder,laxis_reader_native_value_remainder)
STUDIO_BINARY_ADAPTER(identity,laxis_reader_native_value_eq)
STUDIO_BINARY_ADAPTER(cons,laxis_native_startup_pair)
STUDIO_BINARY_ADAPTER(at,laxis_reader_native_value_at)
STUDIO_BINARY_ADAPTER(dictionary_contains,laxis_reader_native_dictionary_contains)
#undef STUDIO_BINARY_ADAPTER

#define STUDIO_UNARY_ADAPTER(name,primitive) \
    extern int64_t primitive(struct laxis_environment*,int64_t); \
    static int64_t studio_primitive_##name(struct laxis_environment *env, \
            const int64_t *args,int64_t count) { \
        return count==1 && args ? primitive(env,args[0]) : -51; \
    }
STUDIO_UNARY_ADAPTER(not,laxis_reader_native_not)
STUDIO_UNARY_ADAPTER(cdr,laxis_reader_native_read_cdr)
STUDIO_UNARY_ADAPTER(pair_p,laxis_reader_native_pred_cons)
STUDIO_UNARY_ADAPTER(null,laxis_reader_native_pred_null)
STUDIO_UNARY_ADAPTER(proper_list,laxis_reader_native_pred_list)
STUDIO_UNARY_ADAPTER(symbol,laxis_native_symbol_predicate)
STUDIO_UNARY_ADAPTER(number,laxis_reader_native_pred_number)
STUDIO_UNARY_ADAPTER(integer,laxis_reader_native_pred_integer)
STUDIO_UNARY_ADAPTER(float,laxis_reader_native_pred_float)
STUDIO_UNARY_ADAPTER(boolean,laxis_reader_native_pred_boolean)
STUDIO_UNARY_ADAPTER(string,laxis_reader_native_pred_string)
STUDIO_UNARY_ADAPTER(unit,laxis_native_unit_predicate)
STUDIO_UNARY_ADAPTER(bigint,laxis_reader_native_pred_bigint)
STUDIO_UNARY_ADAPTER(length,laxis_reader_native_list_length)
STUDIO_UNARY_ADAPTER(reverse,laxis_reader_native_reverse_list)
STUDIO_UNARY_ADAPTER(to_bigint,laxis_reader_native_bigint)
STUDIO_UNARY_ADAPTER(condition_p,laxis_reader_native_condition_p)
STUDIO_UNARY_ADAPTER(condition_type,laxis_native_condition_type)
STUDIO_UNARY_ADAPTER(ex_message,laxis_native_condition_message)
STUDIO_UNARY_ADAPTER(ex_data,laxis_native_condition_data)
STUDIO_UNARY_ADAPTER(ex_cause,laxis_native_condition_cause)
STUDIO_UNARY_ADAPTER(throw,laxis_reader_native_condition_raise)
STUDIO_UNARY_ADAPTER(condition_trace,laxis_reader_native_condition_trace)
STUDIO_UNARY_ADAPTER(syntax_contextual,laxis_reader_native_syntax_contextual)
STUDIO_UNARY_ADAPTER(syntax_datum,laxis_reader_native_syntax_datum)
STUDIO_UNARY_ADAPTER(syntax_p,laxis_reader_native_syntax_p)
STUDIO_UNARY_ADAPTER(syntax_location,laxis_reader_native_syntax_location)
STUDIO_UNARY_ADAPTER(function_p,laxis_reader_native_function_p)
STUDIO_UNARY_ADAPTER(signal,laxis_reader_native_signal)
#undef STUDIO_UNARY_ADAPTER

extern int64_t laxis_reader_native_raise_error_value(struct laxis_environment*,int64_t,int64_t);
static int64_t studio_primitive_error(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    if (count!=1 || !args) return -51;
    static const unsigned char name[]=":error";
    const int64_t type=laxis_native_intern_build_symbol(env,name,sizeof name-1);
    return type<0 ? type : laxis_reader_native_raise_error_value(env,args[0],type);
}

/* A native variadic primitive receives the checked argument vector directly
 * rather than copying it into the fixed eight-slot capture frame. */
enum { NATIVE_VARIADIC_ARITY=-2, NATIVE_VARIADIC_LIMIT=32 };
extern int64_t laxis_reader_native_map_cons_results(struct laxis_environment*,const int64_t*,int64_t,int64_t);
static int64_t studio_primitive_list(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return laxis_reader_native_map_cons_results(env,args,count,0);
}

extern int64_t laxis_reader_native_text_concat(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_reader_native_append(struct laxis_environment*,const int64_t*,int64_t);

extern int64_t laxis_reader_native_dictionary_from_args(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_reader_native_dictionary_get_default(struct laxis_environment*,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_native_dictionary_set(struct laxis_environment*,int64_t,int64_t,int64_t);

static int64_t studio_primitive_dictionary_get(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return (count==2 || count==3) && args
        ? laxis_reader_native_dictionary_get_default(env,args[0],args[1],count==3 ? args[2] : 0)
        : -51;
}
static int64_t studio_primitive_dictionary_set(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return count==3 && args ? laxis_reader_native_dictionary_set(env,args[0],args[1],args[2]) : -51;
}

INTERNAL int64_t laxis_native_make_ex_info(struct laxis_environment *env,
        int64_t message,int64_t data,int64_t cause) {
    static const unsigned char name[]=":exception-info";
    const int64_t type=laxis_native_intern_build_symbol(env,name,sizeof name-1);
    return type<0 ? type : laxis_reader_native_condition_make(env,type,message,data,cause);
}
static int64_t studio_primitive_condition(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return count>=2 && count<=4 && args
        ? laxis_reader_native_condition_make(env,args[0],args[1],count>=3 ? args[2] : 0,count==4 ? args[3] : 0)
        : -51;
}
static int64_t studio_primitive_ex_info(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return (count==2 || count==3) && args
        ? laxis_native_make_ex_info(env,args[0],args[1],count==3 ? args[2] : 0)
        : -51;
}

extern int64_t laxis_reader_native_forward_apply_into(struct laxis_environment*,const int64_t*,int64_t,int64_t*);
extern int64_t laxis_reader_native_forward_funcall(struct laxis_environment*,const int64_t*,int64_t);
INTERNAL int64_t laxis_native_forward_apply(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    int64_t forwarded[32];
    return laxis_reader_native_forward_apply_into(env,args,count,forwarded);
}

extern int64_t laxis_reader_native_gensym(struct laxis_environment*);
static int64_t studio_primitive_gensym(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    (void)args;
    return count==0 ? laxis_reader_native_gensym(env) : -51;
}

extern int64_t laxis_reader_native_text_codepoint_length(struct laxis_environment*,int64_t);
static int64_t studio_primitive_codepoint_length(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_native_text_codepoint_length(env,args[0]) : -51;
}
extern int64_t laxis_reader_native_text_codepoint_ref(struct laxis_environment*,int64_t,int64_t);
static int64_t studio_primitive_codepoint_ref(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_native_text_codepoint_ref(env,args[0],args[1]) : -51;
}
extern int64_t laxis_reader_native_text_codepoint_slice(struct laxis_environment*,int64_t,int64_t,int64_t);
static int64_t studio_primitive_codepoint_slice(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return count==3 ? laxis_reader_native_text_codepoint_slice(env,args[0],args[1],args[2]) : -51;
}

extern int64_t laxis_reader_native_syntax_map_into(struct laxis_environment*,int64_t,int64_t*);
INTERNAL int64_t laxis_native_syntax_map(struct laxis_environment *env,int64_t value) {
    int64_t state[2]={0,0};
    return laxis_reader_native_syntax_map_into(env,value,state);
}
INTERNAL int64_t laxis_native_syntax_map_pair_label(struct laxis_environment *env,int64_t tail) {
    const unsigned char *label=(const unsigned char*)(tail ? "cdr" : "car");
    return laxis_native_intern_build_symbol(env,label,3);
}
static int64_t studio_primitive_syntax_map(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return count==1 ? laxis_native_syntax_map(env,args[0]) : -51;
}

/* Contiguous indexed storage. Arena ownership, input policy and size
 * semantics are decided by the compiled LAXIS caller. */
extern int64_t laxis_arena_indexed_allocate(void*,const unsigned char*,int64_t,int64_t);
extern struct laxis_native_text_view laxis_arena_indexed_view(void*,int64_t,int64_t);

INTERNAL int64_t *laxis_native_indexed_buffer(int64_t size) {
    if (size<0 || size>131072) return NULL;
    return malloc((size_t)(size ? size : 1)*sizeof(int64_t));
}
INTERNAL int64_t laxis_native_indexed_finish(struct laxis_environment *env,
        int64_t *buffer,int64_t size,int64_t kind,int64_t status) {
    int64_t value=status;
    if (status>=0) {
        const int64_t handle=laxis_arena_indexed_allocate(env->arena,
            (const unsigned char*)buffer,size*(int64_t)sizeof *buffer,kind);
        value=handle<0 ? -53 : handle;
    }
    free(buffer);
    return value;
}
INTERNAL int64_t laxis_native_indexed_size(void *arena,int64_t value,int64_t kind) {
    const struct laxis_native_text_view view=laxis_arena_indexed_view(arena,value,kind);
    return view.data && (view.length%sizeof(int64_t))==0 ? (int64_t)(view.length/sizeof(int64_t)) : -52;
}
INTERNAL int64_t laxis_native_indexed_read(void *arena,int64_t value,int64_t i,int64_t kind) {
    const struct laxis_native_text_view view=laxis_arena_indexed_view(arena,value,kind);
    if (!view.data || i<0 || (uint64_t)i>=view.length/sizeof(int64_t)) return -52;
    int64_t item;
    memcpy(&item,view.data+(size_t)i*sizeof item,sizeof item);
    return item;
}
INTERNAL int64_t laxis_native_indexed_copy_replace(struct laxis_environment *env,
        int64_t value,int64_t i,int64_t item,int64_t kind) {
    const struct laxis_native_text_view view=laxis_arena_indexed_view(env->arena,value,kind);
    if (!view.data || i<0 || (uint64_t)i>=view.length/sizeof item) return -52;
    const int64_t size=(int64_t)(view.length/sizeof item);
    int64_t *buffer=laxis_native_indexed_buffer(size);
    if (!buffer) return -53;
    memcpy(buffer,view.data,(size_t)view.length);
    buffer[i]=item;
    return laxis_native_indexed_finish(env,buffer,size,kind,0);
}
extern int64_t laxis_reader_indexed_values(struct laxis_environment*,const int64_t*,int64_t,int64_t);
extern int64_t laxis_reader_indexed_list(struct laxis_environment*,int64_t,int64_t);
extern int64_t laxis_reader_indexed_make_vector(struct laxis_environment*,int64_t,int64_t);
extern int64_t laxis_reader_indexed_count_value(struct laxis_environment*,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_indexed_predicate(struct laxis_environment*,int64_t,int64_t);
extern int64_t laxis_reader_indexed_ref(struct laxis_environment*,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_indexed_set(struct laxis_environment*,int64_t,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_indexed_to_list(struct laxis_environment*,int64_t,int64_t);
static int64_t studio_primitive_vector(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return laxis_reader_indexed_values(env,args,count,22);
}
static int64_t studio_primitive_list_to_vector(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_list(env,args[0],22) : -51;
}
static int64_t studio_primitive_vector_to_list(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_to_list(env,args[0],22) : -51;
}
static int64_t studio_primitive_vector_p(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_predicate(env,args[0],22) : -51;
}
static int64_t studio_primitive_vector_size(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_count_value(env,args[0],22,0) : -51;
}
static int64_t studio_primitive_vector_empty(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_count_value(env,args[0],22,1) : -51;
}
static int64_t studio_primitive_vector_ref(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_indexed_ref(env,args[0],args[1],22) : -51;
}
static int64_t studio_primitive_vector_set(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==3 ? laxis_reader_indexed_set(env,args[0],args[1],args[2],22) : -51;
}
static int64_t studio_primitive_array(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return laxis_reader_indexed_values(env,args,count,23);
}
static int64_t studio_primitive_list_to_array(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_list(env,args[0],23) : -51;
}
static int64_t studio_primitive_array_to_list(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_to_list(env,args[0],23) : -51;
}
static int64_t studio_primitive_array_p(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_predicate(env,args[0],23) : -51;
}
static int64_t studio_primitive_array_size(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_count_value(env,args[0],23,0) : -51;
}
static int64_t studio_primitive_array_empty(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_count_value(env,args[0],23,1) : -51;
}
static int64_t studio_primitive_array_ref(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_indexed_ref(env,args[0],args[1],23) : -51;
}
static int64_t studio_primitive_array_set(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==3 ? laxis_reader_indexed_set(env,args[0],args[1],args[2],23) : -51;
}
static int64_t studio_primitive_make_vector(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return (count==1 || count==2) ? laxis_reader_indexed_make_vector(env,args[0],count==2 ? args[1] : 0) : -51;
}

extern int64_t laxis_reader_indexed_array_insert(struct laxis_environment*,int64_t,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_indexed_array_remove(struct laxis_environment*,int64_t,int64_t,int64_t);
static int64_t studio_primitive_array_append(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_indexed_array_insert(env,args[0],0,args[1],1) : -51;
}
static int64_t studio_primitive_array_insert(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==3 ? laxis_reader_indexed_array_insert(env,args[0],args[1],args[2],0) : -51;
}
static int64_t studio_primitive_array_remove(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_indexed_array_remove(env,args[0],args[1],0) : -51;
}
static int64_t studio_primitive_array_pop(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_array_remove(env,args[0],0,1) : -51;
}

/* Raw arena transport for single-owner mutable array lists (tag 24).
 * Fields are backing byte offset, live count, and reserved capacity. */
static uint64_t *native_array_list_slot(struct laxis_environment *env,int64_t value) {
    if (!env || !env->arena || value<=0) return NULL;
    uint64_t *header=env->arena;
    if ((uint64_t)value>header[0]) return NULL;
    uint64_t *slot=header+4*(size_t)value;
    return slot[0]==24 ? slot : NULL;
}
static unsigned char *native_array_list_bytes(const struct laxis_environment *env,uint64_t offset) {
    const uint64_t *header=env->arena;
    return (unsigned char*)env->arena+32+32*(size_t)header[1]+(size_t)offset;
}
INTERNAL int64_t laxis_native_array_list_finish(struct laxis_environment *env,
        int64_t *buffer,int64_t size,int64_t status) {
    int64_t result=status;
    if (status>=0) {
        if (env->open) result=-50;
        else {
            const int64_t value=laxis_arena_text(env->arena,(const unsigned char*)buffer,size*(int64_t)sizeof *buffer);
            if (value<0) result=-53;
            else {
                uint64_t *slot=(uint64_t*)env->arena+4*(size_t)value;
                slot[0]=24;
                slot[2]=(uint64_t)size;
                slot[3]=(uint64_t)size;
                result=value;
            }
        }
    }
    free(buffer);
    return result;
}
INTERNAL int64_t laxis_native_array_list_meta(struct laxis_environment *env,int64_t value,int64_t capacity) {
    const uint64_t *slot=native_array_list_slot(env,value);
    return slot ? (int64_t)slot[capacity ? 3 : 2] : -52;
}
INTERNAL int64_t laxis_native_array_list_get(struct laxis_environment *env,int64_t value,int64_t i) {
    const uint64_t *slot=native_array_list_slot(env,value);
    if (!slot || i<0 || (uint64_t)i>=slot[2]) return -52;
    int64_t item;
    memcpy(&item,native_array_list_bytes(env,slot[1])+(size_t)i*sizeof item,sizeof item);
    return item;
}
INTERNAL int64_t laxis_native_array_list_put(struct laxis_environment *env,int64_t value,int64_t i,int64_t item) {
    const uint64_t *slot=native_array_list_slot(env,value);
    if (!slot || i<0 || (uint64_t)i>=slot[3]) return -52;
    if (env->open) return -50;
    memcpy(native_array_list_bytes(env,slot[1])+(size_t)i*sizeof item,&item,sizeof item);
    return 0;
}
INTERNAL int64_t laxis_native_array_list_count(struct laxis_environment *env,int64_t value,int64_t size) {
    uint64_t *slot=native_array_list_slot(env,value);
    if (!slot || size<0 || (uint64_t)size>slot[3]) return -52;
    if (env->open) return -50;
    slot[2]=(uint64_t)size;
    return 0;
}
INTERNAL int64_t laxis_native_array_list_grow(struct laxis_environment *env,int64_t value,int64_t requested) {
    uint64_t *slot=native_array_list_slot(env,value);
    if (!slot || requested<0 || (uint64_t)requested<slot[2]) return -52;
    if (env->open) return -50;
    uint64_t *header=env->arena;
    if (header[2]>header[3] || (uint64_t)requested>(header[3]-header[2])/sizeof(int64_t)) return -53;
    const uint64_t offset=header[2];
    memmove(native_array_list_bytes(env,offset),native_array_list_bytes(env,slot[1]),
        (size_t)slot[2]*sizeof(int64_t));
    header[2]=offset+(uint64_t)requested*sizeof(int64_t);
    slot[1]=offset;
    slot[3]=(uint64_t)requested;
    return 0;
}
extern int64_t laxis_reader_array_list_from_values(struct laxis_environment*,const int64_t*,int64_t);
static int64_t studio_primitive_array_list(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return laxis_reader_array_list_from_values(env,args,count);
}
extern int64_t laxis_reader_array_list_from_list(struct laxis_environment*,int64_t);
static int64_t studio_primitive_list_to_array_list(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_array_list_from_list(env,args[0]) : -51;
}
extern int64_t laxis_reader_array_list_to_list_value(struct laxis_environment*,int64_t);
static int64_t studio_primitive_array_list_to_list(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_array_list_to_list_value(env,args[0]) : -51;
}
extern int64_t laxis_reader_array_list_p_value(struct laxis_environment*,int64_t);
static int64_t studio_primitive_array_list_p(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_array_list_p_value(env,args[0]) : -51;
}
extern int64_t laxis_reader_array_list_size_value(struct laxis_environment*,int64_t);
static int64_t studio_primitive_array_list_size(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_array_list_size_value(env,args[0]) : -51;
}
extern int64_t laxis_reader_array_list_ref_value(struct laxis_environment*,int64_t,int64_t);
static int64_t studio_primitive_array_list_ref(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_array_list_ref_value(env,args[0],args[1]) : -51;
}
extern int64_t laxis_reader_array_list_set_value(struct laxis_environment*,int64_t,int64_t,int64_t);
static int64_t studio_primitive_array_list_set(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==3 ? laxis_reader_array_list_set_value(env,args[0],args[1],args[2]) : -51;
}
extern int64_t laxis_reader_array_list_add_value(struct laxis_environment*,int64_t,int64_t);
static int64_t studio_primitive_array_list_add(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_array_list_add_value(env,args[0],args[1]) : -51;
}
extern int64_t laxis_reader_array_list_pop_value(struct laxis_environment*,int64_t);
static int64_t studio_primitive_array_list_pop(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_array_list_pop_value(env,args[0]) : -51;
}
extern int64_t laxis_reader_array_list_reserve_value(struct laxis_environment*,int64_t,int64_t);
static int64_t studio_primitive_array_list_reserve(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_array_list_reserve_value(env,args[0],args[1]) : -51;
}

/* Ring layout: tag, backing byte offset, capacity, packed head and count. */
static uint64_t *native_ring_slot(struct laxis_environment *env,int64_t value) {
    if (!env || !env->arena || value<=0) return NULL;
    uint64_t *header=env->arena;
    if ((uint64_t)value>header[0]) return NULL;
    uint64_t *slot=header+4*(size_t)value;
    return slot[0]==25 ? slot : NULL;
}
INTERNAL int64_t laxis_native_ring_new(struct laxis_environment *env,int64_t capacity) {
    if (env->open) return -50;
    uint64_t *header=env->arena;
    if (capacity<=0 || header[0]>=header[1] || header[2]>header[3] ||
        (uint64_t)capacity>(header[3]-header[2])/sizeof(int64_t)) return -53;
    uint64_t *slot=header+4*(size_t)(header[0]+1);
    slot[0]=25;
    slot[1]=header[2];
    slot[2]=(uint64_t)capacity;
    slot[3]=0;
    header[2]+=(uint64_t)capacity*sizeof(int64_t);
    return (int64_t)++header[0];
}
INTERNAL int64_t laxis_native_ring_meta(struct laxis_environment *env,int64_t value,int64_t field) {
    const uint64_t *slot=native_ring_slot(env,value);
    if (!slot) return -52;
    return (int64_t)(field==0 ? slot[2] : field==1 ? (uint32_t)slot[3] : slot[3]>>32);
}
INTERNAL int64_t laxis_native_ring_get(struct laxis_environment *env,int64_t value,int64_t i) {
    const uint64_t *slot=native_ring_slot(env,value);
    if (!slot || i<0 || (uint64_t)i>=slot[2]) return -52;
    int64_t item;
    memcpy(&item,native_array_list_bytes(env,slot[1])+(size_t)i*sizeof item,sizeof item);
    return item;
}
INTERNAL int64_t laxis_native_ring_put(struct laxis_environment *env,int64_t value,
        int64_t i,int64_t item,int64_t count,int64_t head) {
    uint64_t *slot=native_ring_slot(env,value);
    if (!slot || i<0 || (uint64_t)i>=slot[2] || count<0 || (uint64_t)count>slot[2] ||
        head<0 || (uint64_t)head>=slot[2]) return -52;
    if (env->open) return -50;
    memcpy(native_array_list_bytes(env,slot[1])+(size_t)i*sizeof item,&item,sizeof item);
    slot[3]=((uint64_t)head<<32)|(uint32_t)count;
    return 0;
}
INTERNAL int64_t laxis_native_ring_fault(struct laxis_environment *env,int64_t message) {
    static const char *const text[]={
        "invalid bounded-queue capacity","collection values must contain only immutable data",
        "expected bounded-queue","empty collection","expected integer"
    };
    if (message<0 || (uint64_t)message>=sizeof text/sizeof text[0]) return -52;
    const int64_t type=laxis_native_intern_build_symbol(env,(const unsigned char*)"error",5);
    if (type<0) return type;
    const int64_t boxed=laxis_native_startup_literal_text(env,(const unsigned char*)text[message],strlen(text[message]));
    return boxed<0 ? boxed : laxis_reader_native_raise_error_value(env,boxed,type);
}
extern int64_t laxis_reader_bounded_queue_make_value(struct laxis_environment*,int64_t);
extern int64_t laxis_reader_bounded_queue_enqueue_value(struct laxis_environment*,int64_t,int64_t);
extern int64_t laxis_reader_bounded_queue_dequeue_value(struct laxis_environment*,int64_t);
static int64_t studio_primitive_bounded_queue(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_bounded_queue_make_value(env,args[0]) : -51;
}
static int64_t studio_primitive_bounded_queue_enqueue(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_bounded_queue_enqueue_value(env,args[0],args[1]) : -51;
}
static int64_t studio_primitive_bounded_queue_dequeue(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_bounded_queue_dequeue_value(env,args[0]) : -51;
}

INTERNAL int64_t laxis_native_studio_primitive_function(struct laxis_environment *env,int64_t op) {
    static const struct laxis_closure_descriptor code[]={
        {2,0,studio_primitive_add},{2,0,studio_primitive_sub},{2,0,studio_primitive_product},
        {2,0,studio_primitive_less},{2,0,studio_primitive_greater},{2,0,studio_primitive_at_most},
        {2,0,studio_primitive_at_least},{2,0,studio_primitive_equal},
        {2,0,studio_primitive_divide},{2,0,studio_primitive_remainder},
        {2,0,studio_primitive_identity},{1,0,studio_primitive_not},
        {2,0,studio_primitive_cons},{1,0,studio_primitive_cdr},
        {NATIVE_VARIADIC_ARITY,0,studio_primitive_list},
        {1,0,studio_primitive_pair_p},{1,0,studio_primitive_null},
        {1,0,studio_primitive_proper_list},{1,0,studio_primitive_symbol},
        {1,0,studio_primitive_number},{1,0,studio_primitive_integer},
        {1,0,studio_primitive_float},{1,0,studio_primitive_boolean},
        {1,0,studio_primitive_string},{1,0,studio_primitive_unit},
        {1,0,studio_primitive_bigint},
        {NATIVE_VARIADIC_ARITY,0,laxis_reader_native_text_concat},
        {1,0,studio_primitive_length},{1,0,studio_primitive_reverse},
        {NATIVE_VARIADIC_ARITY,0,laxis_reader_native_append},{2,0,studio_primitive_at},
        {1,0,studio_primitive_to_bigint},{1,0,studio_primitive_error},
        {NATIVE_VARIADIC_ARITY,0,laxis_reader_native_dictionary_from_args},
        {NATIVE_VARIADIC_ARITY,0,studio_primitive_dictionary_get},
        {3,0,studio_primitive_dictionary_set},{2,0,studio_primitive_dictionary_contains},
        {NATIVE_VARIADIC_ARITY,0,studio_primitive_condition},
        {NATIVE_VARIADIC_ARITY,0,studio_primitive_ex_info},
        {1,0,studio_primitive_condition_p},{1,0,studio_primitive_condition_type},
        {1,0,studio_primitive_ex_message},{1,0,studio_primitive_ex_data},{1,0,studio_primitive_ex_cause},
        {1,0,studio_primitive_throw},{1,0,studio_primitive_condition_trace},
        {1,0,studio_primitive_syntax_contextual},{1,0,studio_primitive_syntax_datum},
        {1,0,studio_primitive_signal},{NATIVE_VARIADIC_ARITY,0,studio_primitive_list},
        {1,0,studio_primitive_syntax_p},{1,0,studio_primitive_syntax_location},
        {1,0,studio_primitive_function_p},
        {NATIVE_VARIADIC_ARITY,0,laxis_native_forward_apply},
        {NATIVE_VARIADIC_ARITY,0,laxis_reader_native_forward_funcall},{0,0,studio_primitive_gensym},
        {1,0,studio_primitive_codepoint_length},{2,0,studio_primitive_codepoint_ref},
        {3,0,studio_primitive_codepoint_slice},{1,0,studio_primitive_syntax_map},
        {NATIVE_VARIADIC_ARITY,0,studio_primitive_vector},{1,0,studio_primitive_list_to_vector},
        {1,0,studio_primitive_vector_to_list},{1,0,studio_primitive_vector_p},
        {1,0,studio_primitive_vector_size},{1,0,studio_primitive_vector_empty},
        {2,0,studio_primitive_vector_ref},{3,0,studio_primitive_vector_set},
        {NATIVE_VARIADIC_ARITY,0,studio_primitive_array},{1,0,studio_primitive_list_to_array},
        {1,0,studio_primitive_array_to_list},{1,0,studio_primitive_array_p},
        {1,0,studio_primitive_array_size},{1,0,studio_primitive_array_empty},
        {2,0,studio_primitive_array_ref},{3,0,studio_primitive_array_set},
        {NATIVE_VARIADIC_ARITY,0,studio_primitive_make_vector},
        {2,0,studio_primitive_array_append},{3,0,studio_primitive_array_insert},
        {2,0,studio_primitive_array_remove},{1,0,studio_primitive_array_pop},
        {NATIVE_VARIADIC_ARITY,0,studio_primitive_array_list},{1,0,studio_primitive_list_to_array_list},
        {1,0,studio_primitive_array_list_to_list},{1,0,studio_primitive_array_list_p},
        {1,0,studio_primitive_array_list_size},{2,0,studio_primitive_array_list_ref},
        {3,0,studio_primitive_array_list_set},{2,0,studio_primitive_array_list_add},
        {1,0,studio_primitive_array_list_pop},{2,0,studio_primitive_array_list_reserve},
        {1,0,studio_primitive_bounded_queue},{2,0,studio_primitive_bounded_queue_enqueue},
        {1,0,studio_primitive_bounded_queue_dequeue}
    };
    _Static_assert(sizeof code/sizeof code[0] ==
        sizeof env->studio_primitive_functions/sizeof env->studio_primitive_functions[0],
        "Studio primitive cache and ABI registry disagree");
    if (!env || !env->arena || env->open || !env->timer_session ||
        op<0 || (uint64_t)op>=sizeof code/sizeof code[0]) return -50;
    int64_t *slot=&env->studio_primitive_functions[op];
    if (*slot>0) return *slot;
    const int64_t value=laxis_native_closure_new(env,&code[op],0);
    if (value>0) *slot=value;
    return value;
}

extern int64_t laxis_reader_native_map_into(struct laxis_environment*,int64_t,int64_t,
    int64_t*,int64_t);
INTERNAL int64_t laxis_native_map_unary_call(struct laxis_environment *env,
        int64_t function,int64_t argument) {
    return laxis_native_call(env,function,-1,&argument,1);
}
INTERNAL int64_t laxis_native_reduce_call(struct laxis_environment *env,
        int64_t function,int64_t left,int64_t right,int64_t count) {
    const int64_t args[]={left,right};
    return laxis_native_call(env,function,-1,count ? args : NULL,count);
}
INTERNAL int64_t laxis_native_map_store(int64_t *results,int64_t index,int64_t value) {
    results[index]=value;
    return 0;
}
INTERNAL int64_t laxis_native_map_storage(struct laxis_environment *env,
        int64_t function,int64_t list,int64_t count) {
    if (count<1 || count>1048576) return -53;
    int64_t *results=malloc((size_t)count*sizeof(*results));
    if (!results) return -53;
    const int64_t value=laxis_reader_native_map_into(env,function,list,results,count);
    free(results);
    return value;
}

extern int64_t laxis_reader_native_filter_into(struct laxis_environment*,int64_t,int64_t,int64_t*);
INTERNAL int64_t laxis_native_filter_storage(struct laxis_environment *env,
        int64_t function,int64_t list,int64_t count) {
    if (count<1 || count>1048576) return -53;
    int64_t *items=malloc((size_t)count*sizeof(*items));
    if (!items) return -53;
    const int64_t value=laxis_reader_native_filter_into(env,function,list,items);
    free(items);
    return value;
}

extern int64_t laxis_reader_native_append_into(struct laxis_environment*,const int64_t*,int64_t,
    int64_t*,int64_t);
INTERNAL int64_t laxis_native_append_storage(struct laxis_environment *env,
        const int64_t *args,int64_t arity,int64_t count) {
    if (count<1 || count>1048576) return -53;
    int64_t *items=malloc((size_t)count*sizeof(*items));
    if (!items) return -53;
    const int64_t value=laxis_reader_native_append_into(env,args,arity,items,count);
    free(items);
    return value;
}

INTERNAL int64_t laxis_native_closure_arity(struct laxis_environment *env,int64_t handle) {
    const struct laxis_closure_slot slot=laxis_native_closure_slot_read(env->arena,handle);
    return slot.code ? slot.code->arity : -50;
}
INTERNAL int64_t laxis_native_closure_dispatch(struct laxis_environment *env,int64_t handle,
        const int64_t *args,int64_t argc) {
    const struct laxis_closure_slot slot=laxis_native_closure_slot_read(env->arena,handle);
    if (!slot.code || !slot.code->entry || argc<0 || (argc && !args)) return -50;
    if (slot.code->arity==NATIVE_VARIADIC_ARITY) {
        if (argc>NATIVE_VARIADIC_LIMIT || slot.code->captures || slot.captures) return -50;
        return slot.code->entry(env,args,argc);
    }
    if (argc>8 || slot.code->captures<0 || slot.code->captures>8-argc) return -50;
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

extern int64_t laxis_native_record_store(void *,int64_t,int64_t,int64_t);
/* The LAXIS record policy has checked the object, slot and value. */
INTERNAL int64_t laxis_native_record_write(struct laxis_environment *env,
        int64_t object,int64_t slot,int64_t value) {
    if (env->open && (uint64_t)object<=env->saved_slots) return -50;
    return laxis_native_record_store(env->arena,object,slot,value);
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
