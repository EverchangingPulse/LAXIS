#define _GNU_SOURCE
#include "native-callables.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#define INTERNAL __attribute__((visibility("hidden")))

extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_arena_scalar(void*,int64_t,int64_t);
extern int64_t laxis_arena_scalar_payload(void*,int64_t);

extern int64_t laxis_native_startup_literal_text(struct laxis_environment*,const unsigned char*,int64_t);
extern int64_t laxis_native_primitive_cons(struct laxis_environment*,const int64_t*,int64_t);

struct laxis_native_text_view { const unsigned char *data; uint64_t length; };

extern struct laxis_native_text_view laxis_arena_text_view(void*,int64_t);

extern int64_t laxis_arena_text(void*,const unsigned char*,int64_t);
extern int64_t laxis_arena_cons(void*,int64_t,int64_t);

extern struct laxis_native_text_view laxis_arena_symbol_view(void*,int64_t);
extern int64_t laxis_reader_native_condition_field(struct laxis_environment*,int64_t,int64_t);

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

/* Condition construction uses the same canonical symbol and condition ABI
 * as a raise from compiled source. */
extern int64_t laxis_native_intern_build_symbol(struct laxis_environment*,const unsigned char*,int64_t);
extern int64_t laxis_reader_native_condition_make(struct laxis_environment*,int64_t,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_native_condition_raise(struct laxis_environment*,int64_t);
_Static_assert(sizeof(struct laxis_closure_descriptor) == 24 &&
    offsetof(struct laxis_closure_descriptor, entry) == 16,
    "native Studio primitive closure descriptor ABI");

extern int64_t laxis_native_primitive_symbol(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_native_primitive_unit(struct laxis_environment*,const int64_t*,int64_t);


extern int64_t laxis_reader_native_raise_error_value(struct laxis_environment*,int64_t,int64_t);
INTERNAL int64_t studio_primitive_error(struct laxis_environment *env,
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
INTERNAL int64_t studio_primitive_list(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return laxis_reader_native_map_cons_results(env,args,count,0);
}

extern int64_t laxis_reader_native_text_concat(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_reader_native_append(struct laxis_environment*,const int64_t*,int64_t);

extern int64_t laxis_reader_native_dictionary_from_args(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_reader_native_dictionary_get_default(struct laxis_environment*,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_native_dictionary_set(struct laxis_environment*,int64_t,int64_t,int64_t);

INTERNAL int64_t studio_primitive_dictionary_get(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return (count==2 || count==3) && args
        ? laxis_reader_native_dictionary_get_default(env,args[0],args[1],count==3 ? args[2] : 0)
        : -51;
}
INTERNAL int64_t studio_primitive_dictionary_set(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return count==3 && args ? laxis_reader_native_dictionary_set(env,args[0],args[1],args[2]) : -51;
}

INTERNAL int64_t laxis_native_make_ex_info(struct laxis_environment *env,
        int64_t message,int64_t data,int64_t cause) {
    static const unsigned char name[]=":exception-info";
    const int64_t type=laxis_native_intern_build_symbol(env,name,sizeof name-1);
    return type<0 ? type : laxis_reader_native_condition_make(env,type,message,data,cause);
}
INTERNAL int64_t studio_primitive_condition(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return count>=2 && count<=4 && args
        ? laxis_reader_native_condition_make(env,args[0],args[1],count>=3 ? args[2] : 0,count==4 ? args[3] : 0)
        : -51;
}
INTERNAL int64_t studio_primitive_ex_info(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return (count==2 || count==3) && args
        ? laxis_native_make_ex_info(env,args[0],args[1],count==3 ? args[2] : 0)
        : -51;
}

extern int64_t laxis_native_forward_apply(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_reader_native_forward_funcall(struct laxis_environment*,const int64_t*,int64_t);

extern int64_t laxis_native_primitive_gensym(struct laxis_environment*,const int64_t*,int64_t);

extern int64_t laxis_reader_native_text_codepoint_length(struct laxis_environment*,int64_t);
INTERNAL int64_t studio_primitive_codepoint_length(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_native_text_codepoint_length(env,args[0]) : -51;
}
extern int64_t laxis_reader_native_text_codepoint_ref(struct laxis_environment*,int64_t,int64_t);
INTERNAL int64_t studio_primitive_codepoint_ref(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_native_text_codepoint_ref(env,args[0],args[1]) : -51;
}
extern int64_t laxis_reader_native_text_codepoint_slice(struct laxis_environment*,int64_t,int64_t,int64_t);
INTERNAL int64_t studio_primitive_codepoint_slice(struct laxis_environment *env,
        const int64_t *args,int64_t count) {
    return count==3 ? laxis_reader_native_text_codepoint_slice(env,args[0],args[1],args[2]) : -51;
}

extern int64_t laxis_native_syntax_map_primitive(struct laxis_environment*,const int64_t*,int64_t);

/* Immutable indexed storage and shared scratch allocation are compiled LAXIS. */
extern int64_t *laxis_native_indexed_buffer(int64_t);
extern int64_t laxis_reader_indexed_values(struct laxis_environment*,const int64_t*,int64_t,int64_t);
extern int64_t laxis_reader_indexed_list(struct laxis_environment*,int64_t,int64_t);
extern int64_t laxis_reader_indexed_make_vector(struct laxis_environment*,int64_t,int64_t);
extern int64_t laxis_reader_indexed_count_value(struct laxis_environment*,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_indexed_predicate(struct laxis_environment*,int64_t,int64_t);
extern int64_t laxis_reader_indexed_ref(struct laxis_environment*,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_indexed_set(struct laxis_environment*,int64_t,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_indexed_to_list(struct laxis_environment*,int64_t,int64_t);
INTERNAL int64_t studio_primitive_vector(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return laxis_reader_indexed_values(env,args,count,22);
}
INTERNAL int64_t studio_primitive_list_to_vector(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_list(env,args[0],22) : -51;
}
INTERNAL int64_t studio_primitive_vector_to_list(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_to_list(env,args[0],22) : -51;
}
INTERNAL int64_t studio_primitive_vector_p(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_predicate(env,args[0],22) : -51;
}
INTERNAL int64_t studio_primitive_vector_size(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_count_value(env,args[0],22,0) : -51;
}
INTERNAL int64_t studio_primitive_vector_empty(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_count_value(env,args[0],22,1) : -51;
}
INTERNAL int64_t studio_primitive_vector_ref(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_indexed_ref(env,args[0],args[1],22) : -51;
}
INTERNAL int64_t studio_primitive_vector_set(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==3 ? laxis_reader_indexed_set(env,args[0],args[1],args[2],22) : -51;
}
INTERNAL int64_t studio_primitive_array(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return laxis_reader_indexed_values(env,args,count,23);
}
INTERNAL int64_t studio_primitive_list_to_array(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_list(env,args[0],23) : -51;
}
INTERNAL int64_t studio_primitive_array_to_list(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_to_list(env,args[0],23) : -51;
}
INTERNAL int64_t studio_primitive_array_p(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_predicate(env,args[0],23) : -51;
}
INTERNAL int64_t studio_primitive_array_size(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_count_value(env,args[0],23,0) : -51;
}
INTERNAL int64_t studio_primitive_array_empty(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_count_value(env,args[0],23,1) : -51;
}
INTERNAL int64_t studio_primitive_array_ref(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_indexed_ref(env,args[0],args[1],23) : -51;
}
INTERNAL int64_t studio_primitive_array_set(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==3 ? laxis_reader_indexed_set(env,args[0],args[1],args[2],23) : -51;
}
INTERNAL int64_t studio_primitive_make_vector(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return (count==1 || count==2) ? laxis_reader_indexed_make_vector(env,args[0],count==2 ? args[1] : 0) : -51;
}

extern int64_t laxis_reader_indexed_array_insert(struct laxis_environment*,int64_t,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_indexed_array_remove(struct laxis_environment*,int64_t,int64_t,int64_t);
INTERNAL int64_t studio_primitive_array_append(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_indexed_array_insert(env,args[0],0,args[1],1) : -51;
}
INTERNAL int64_t studio_primitive_array_insert(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==3 ? laxis_reader_indexed_array_insert(env,args[0],args[1],args[2],0) : -51;
}
INTERNAL int64_t studio_primitive_array_remove(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_indexed_array_remove(env,args[0],args[1],0) : -51;
}
INTERNAL int64_t studio_primitive_array_pop(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_indexed_array_remove(env,args[0],0,1) : -51;
}

extern int64_t laxis_reader_array_list_from_values(struct laxis_environment*,const int64_t*,int64_t);
INTERNAL int64_t studio_primitive_array_list(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return laxis_reader_array_list_from_values(env,args,count);
}
extern int64_t laxis_reader_array_list_from_list(struct laxis_environment*,int64_t);
INTERNAL int64_t studio_primitive_list_to_array_list(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_array_list_from_list(env,args[0]) : -51;
}
extern int64_t laxis_reader_array_list_to_list_value(struct laxis_environment*,int64_t);
INTERNAL int64_t studio_primitive_array_list_to_list(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_array_list_to_list_value(env,args[0]) : -51;
}
extern int64_t laxis_reader_array_list_p_value(struct laxis_environment*,int64_t);
INTERNAL int64_t studio_primitive_array_list_p(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_array_list_p_value(env,args[0]) : -51;
}
extern int64_t laxis_reader_array_list_size_value(struct laxis_environment*,int64_t);
INTERNAL int64_t studio_primitive_array_list_size(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_array_list_size_value(env,args[0]) : -51;
}
extern int64_t laxis_reader_array_list_ref_value(struct laxis_environment*,int64_t,int64_t);
INTERNAL int64_t studio_primitive_array_list_ref(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_array_list_ref_value(env,args[0],args[1]) : -51;
}
extern int64_t laxis_reader_array_list_set_value(struct laxis_environment*,int64_t,int64_t,int64_t);
INTERNAL int64_t studio_primitive_array_list_set(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==3 ? laxis_reader_array_list_set_value(env,args[0],args[1],args[2]) : -51;
}
extern int64_t laxis_reader_array_list_add_value(struct laxis_environment*,int64_t,int64_t);
INTERNAL int64_t studio_primitive_array_list_add(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_array_list_add_value(env,args[0],args[1]) : -51;
}
extern int64_t laxis_reader_array_list_pop_value(struct laxis_environment*,int64_t);
INTERNAL int64_t studio_primitive_array_list_pop(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_array_list_pop_value(env,args[0]) : -51;
}
extern int64_t laxis_reader_array_list_reserve_value(struct laxis_environment*,int64_t,int64_t);
INTERNAL int64_t studio_primitive_array_list_reserve(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_array_list_reserve_value(env,args[0],args[1]) : -51;
}

extern int64_t laxis_reader_bounded_queue_make_value(struct laxis_environment*,int64_t);
extern int64_t laxis_reader_bounded_queue_enqueue_value(struct laxis_environment*,int64_t,int64_t);
extern int64_t laxis_reader_bounded_queue_dequeue_value(struct laxis_environment*,int64_t);
INTERNAL int64_t studio_primitive_bounded_queue(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_bounded_queue_make_value(env,args[0]) : -51;
}
INTERNAL int64_t studio_primitive_bounded_queue_enqueue(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==2 ? laxis_reader_bounded_queue_enqueue_value(env,args[0],args[1]) : -51;
}
INTERNAL int64_t studio_primitive_bounded_queue_dequeue(struct laxis_environment *env,const int64_t *args,int64_t count) {
    return count==1 ? laxis_reader_bounded_queue_dequeue_value(env,args[0]) : -51;
}
