#include "event-registry.h"
#include "native-callables.h"
#include <string.h>
#include <stdlib.h>
#define INTERNAL __attribute__((visibility("hidden")))

extern int64_t laxis_reader_event_on(struct laxis_event_registry*,int64_t,laxis_event_callback,void*,int64_t);
extern int64_t laxis_reader_event_on_value(struct laxis_event_registry*,int64_t,int64_t);
extern int64_t laxis_reader_event_on_boxed_value(struct laxis_event_registry*,int64_t,int64_t);
extern int64_t laxis_native_box_i64(struct laxis_environment*,int64_t);
extern int64_t laxis_reader_event_make_list(struct laxis_environment*,const int64_t*,int64_t,int64_t);
extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_reader_event_off(struct laxis_event_registry*,int64_t);
extern int64_t laxis_reader_event_emit(struct laxis_event_registry*,int64_t,int64_t,laxis_event_sink,void*);

int64_t laxis_event_init(struct laxis_event_registry *r,struct laxis_event_entry *entries,int64_t cap) {
    if (!r || !entries || cap < 1 || cap > 10000) return -3;
    *r=(struct laxis_event_registry){entries,cap,0,1,0,NULL};
    return 0;
}
int64_t laxis_event_init_for_environment(struct laxis_event_registry *r,
        struct laxis_event_entry *entries,int64_t capacity,struct laxis_environment *env) {
    if (!env || !env->arena || env->open) return -3;
    const int64_t status=laxis_event_init(r,entries,capacity);
    if (status==0) r->environment=env;
    return status;
}
static int ready(const struct laxis_event_registry *r) {
    return r && (!r->environment || (r->environment->arena && !r->environment->open));
}
static int topic_valid(const struct laxis_event_registry *r,int64_t name) {
    return !r->environment || laxis_arena_kind(r->environment->arena,name)==7;
}
int64_t laxis_event_on_value(struct laxis_event_registry *r,int64_t name,int64_t function) {
    return ready(r) && r->environment && topic_valid(r,name)
        ? laxis_reader_event_on_value(r,name,function) : -3;
}
INTERNAL int64_t laxis_event_on_boxed_value(struct laxis_event_registry *r,int64_t name,int64_t function) {
    return ready(r) && r->environment && topic_valid(r,name)
        ? laxis_reader_event_on_boxed_value(r,name,function) : -3;
}
INTERNAL int64_t laxis_event_box_id(struct laxis_event_registry *r,int64_t id) {
    return laxis_native_box_i64(r->environment,id);
}
INTERNAL int64_t laxis_event_value_arity(struct laxis_event_registry *r,int64_t function) {
    return laxis_native_callable_arity(r->environment,function);
}
int64_t laxis_event_on(struct laxis_event_registry *r,int64_t name,laxis_event_callback call,void *ctx) {
    return ready(r) && call && topic_valid(r,name) ? laxis_reader_event_on(r,name,call,ctx,0) : -3;
}
int64_t laxis_event_off(struct laxis_event_registry *r,int64_t id) {
    return ready(r) ? laxis_reader_event_off(r,id) : -3;
}
int64_t laxis_event_emit(struct laxis_event_registry *r,int64_t name,int64_t value,
        laxis_event_sink sink,void *ctx) {
    return ready(r) && sink && topic_valid(r,name) &&
        (!r->environment || laxis_arena_kind(r->environment->arena,value)>=0)
        ? laxis_reader_event_emit(r,name,value,sink,ctx) : -3;
}
INTERNAL int64_t laxis_event_field(const struct laxis_event_registry *r,int64_t field) {
    return field==0 ? r->capacity : field==1 ? r->used : field==2 ? r->next : r->depth;
}
INTERNAL int64_t laxis_event_depth(struct laxis_event_registry *r,int64_t delta) {
    r->depth+=delta;
    return 0;
}
INTERNAL int64_t laxis_event_row(const struct laxis_event_registry *r,int64_t i,int64_t field) {
    return field==0 ? r->entries[i].id : r->entries[i].name;
}
INTERNAL int64_t laxis_event_append(struct laxis_event_registry *r,int64_t name,
        laxis_event_callback call,void *ctx,int64_t function) {
    const int64_t id=r->next++;
    r->entries[r->used++]=(struct laxis_event_entry){id,name,call,ctx,function};
    return id;
}
INTERNAL int64_t laxis_event_remove(struct laxis_event_registry *r,int64_t i) {
    const int64_t tail=--r->used-i;
    if (tail) memmove(r->entries+i,r->entries+i+1,(size_t)tail*sizeof(*r->entries));
    r->entries[r->used]=(struct laxis_event_entry){0};
    return 1;
}
INTERNAL int64_t laxis_event_invoke(struct laxis_event_registry *r,int64_t i,int64_t value,
        laxis_event_sink sink,void *ctx) {
    const struct laxis_event_entry e=r->entries[i];
    if (!ready(r)) return -3;
    if (!e.call) {
        const int64_t result=laxis_native_call(r->environment,e.function,-1,&value,1);
        return result<0 ? result : sink(ctx,result);
    }
    int64_t result=0;
    const int64_t status=e.call(e.context,value,&result);
    return status<0 ? status : sink(ctx,result);
}

struct event_results { int64_t *items,used,capacity; };
static int64_t collect_result(void *context,int64_t value) {
    struct event_results *results=context;
    if (results->used>=results->capacity) return -4;
    results->items[results->used++]=value;
    return 0;
}
int64_t laxis_event_emit_list(struct laxis_event_registry *r,int64_t name,int64_t value) {
    if (!ready(r) || !r->environment || !topic_valid(r,name) ||
        laxis_arena_kind(r->environment->arena,value)<0) return -3;
    struct event_results results={NULL,0,r->used};
    if (results.capacity) {
        results.items=malloc((size_t)results.capacity*sizeof(*results.items));
        if (!results.items) return -4;
    }
    const int64_t status=laxis_event_emit(r,name,value,collect_result,&results);
    const int64_t list=status<0 ? status :
        laxis_reader_event_make_list(r->environment,results.items,results.used,0);
    free(results.items);
    return list;
}
INTERNAL int64_t laxis_event_result_at(const int64_t *values,int64_t index) {
    return values[index];
}
