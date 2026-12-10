#include "event-registry.h"
#include <string.h>
#define INTERNAL __attribute__((visibility("hidden")))

extern int64_t laxis_reader_event_on(struct laxis_event_registry*,int64_t,laxis_event_callback,void*);
extern int64_t laxis_reader_event_off(struct laxis_event_registry*,int64_t);
extern int64_t laxis_reader_event_emit(struct laxis_event_registry*,int64_t,int64_t,laxis_event_sink,void*);

int64_t laxis_event_init(struct laxis_event_registry *r,struct laxis_event_entry *entries,int64_t cap) {
    if (!r || !entries || cap < 1 || cap > 10000) return -3;
    *r=(struct laxis_event_registry){entries,cap,0,1,0};
    return 0;
}
int64_t laxis_event_on(struct laxis_event_registry *r,int64_t name,laxis_event_callback call,void *ctx) {
    return r && call ? laxis_reader_event_on(r,name,call,ctx) : -3;
}
int64_t laxis_event_off(struct laxis_event_registry *r,int64_t id) {
    return r ? laxis_reader_event_off(r,id) : -3;
}
int64_t laxis_event_emit(struct laxis_event_registry *r,int64_t name,int64_t value,
        laxis_event_sink sink,void *ctx) {
    return r && sink ? laxis_reader_event_emit(r,name,value,sink,ctx) : -3;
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
        laxis_event_callback call,void *ctx) {
    const int64_t id=r->next++;
    r->entries[r->used++]=(struct laxis_event_entry){id,name,call,ctx};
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
    int64_t result=0;
    const int64_t status=e.call(e.context,value,&result);
    return status<0 ? status : sink(ctx,result);
}
