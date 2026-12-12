#include "timer-queue.h"
#include "native-callables.h"
#include <stddef.h>

#define INTERNAL __attribute__((visibility("hidden")))
extern int64_t laxis_reader_timer_schedule(struct laxis_timer_queue*,int64_t,int64_t,
    laxis_timer_callback,void*,int64_t);
extern int64_t laxis_reader_timer_schedule_value(struct laxis_timer_queue*,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_timer_schedule_boxed_value(struct laxis_timer_queue*,int64_t,int64_t,int64_t);
extern int64_t laxis_native_box_i64(struct laxis_environment*,int64_t);
extern int64_t laxis_reader_timer_cancel(struct laxis_timer_queue*,int64_t);
extern int64_t laxis_reader_timer_advance(struct laxis_timer_queue*,int64_t,int64_t);

int64_t laxis_timer_queue_init(struct laxis_timer_queue *q,struct laxis_timer_entry *entries,
        int64_t capacity,const struct laxis_timer_clock *wall) {
    if (!q || !entries || capacity < 1 || capacity > 10000) return -3;
    *q=(struct laxis_timer_queue){.entries=entries,.wall=wall,.capacity=capacity,.next=1};
    return 0;
}
int64_t laxis_timer_queue_init_for_environment(struct laxis_timer_queue *q,
        struct laxis_timer_entry *entries,int64_t capacity,const struct laxis_timer_clock *clock,
        struct laxis_environment *env) {
    if (!env || !env->arena || env->open) return -3;
    const int64_t rc=laxis_timer_queue_init(q,entries,capacity,clock);
    if (rc==0) q->environment=env;
    return rc;
}
static int ready(const struct laxis_timer_queue *q) {
    return q && (!q->environment || (q->environment->arena && !q->environment->open));
}
int64_t laxis_timer_clock_value(const struct laxis_timer_queue *q) {
    return ready(q) ? q->now : -3;
}
int64_t laxis_timer_schedule_value(struct laxis_timer_queue *q,int64_t delay,int64_t periodic,int64_t function) {
    return ready(q) && q->environment ? laxis_reader_timer_schedule_value(q,delay,periodic,function) : -3;
}
INTERNAL int64_t laxis_timer_schedule_boxed_value(struct laxis_timer_queue *q,int64_t delay,
        int64_t periodic,int64_t function) {
    return ready(q) && q->environment ? laxis_reader_timer_schedule_boxed_value(q,delay,periodic,function) : -3;
}
INTERNAL int64_t laxis_timer_box_id(struct laxis_timer_queue *q,int64_t id) {
    return laxis_native_box_i64(q->environment,id);
}
INTERNAL int64_t laxis_timer_value_arity(struct laxis_timer_queue *q,int64_t function) {
    return laxis_native_callable_arity(q->environment,function);
}
int64_t laxis_timer_schedule(struct laxis_timer_queue *q,int64_t delay,int64_t periodic,
        laxis_timer_callback call,void *context) {
    return ready(q) && call ? laxis_reader_timer_schedule(q,delay,periodic,call,context,0) : -3;
}
int64_t laxis_timer_cancel(struct laxis_timer_queue *q,int64_t id) {
    return ready(q) ? laxis_reader_timer_cancel(q,id) : -3;
}
int64_t laxis_timer_advance(struct laxis_timer_queue *q,int64_t duration,int64_t wall) {
    return ready(q) ? laxis_reader_timer_advance(q,duration,wall) : -3;
}
INTERNAL int64_t laxis_timer_field(const struct laxis_timer_queue *q,int64_t field) {
    switch (field) {
        case 0: return q->capacity;
        case 1: return q->next;
        case 2: return q->now;
        case 4: return q->used;
        default: return q->ticking;
    }
}
INTERNAL int64_t laxis_timer_set(struct laxis_timer_queue *q,int64_t field,int64_t value) {
    if (field==2) q->now=value;
    else if (field==4) q->used=value;
    else q->ticking=value;
    return 0;
}
INTERNAL int64_t laxis_timer_row(const struct laxis_timer_queue *q,int64_t i,int64_t field) {
    const struct laxis_timer_entry *e=q->entries+i;
    return field==0 ? e->id : field==1 ? e->due : e->period;
}
INTERNAL int64_t laxis_timer_write(struct laxis_timer_queue *q,int64_t i,int64_t due,
        int64_t period,laxis_timer_callback call,void *context,int64_t function) {
    const int64_t id=q->next++;
    q->entries[i]=(struct laxis_timer_entry){id,due,period,call,context,function};
    return id;
}
INTERNAL int64_t laxis_timer_reschedule(struct laxis_timer_queue *q,int64_t i,int64_t due) {
    if (due<0) q->entries[i]=(struct laxis_timer_entry){0};
    else q->entries[i].due=due;
    return 0;
}
INTERNAL int64_t laxis_timer_invoke(struct laxis_timer_queue *q,int64_t i,int64_t due,int64_t next) {
    const struct laxis_timer_entry e=q->entries[i];
    laxis_timer_reschedule(q,i,next);
    q->now=due;
    if (e.call) return e.call(e.context,due);
    struct laxis_environment *env=q->environment;
    if (!env || env->open) return -3;
    const int64_t arg=laxis_native_box_i64(env,due);
    if (arg<0) return arg;
    const int64_t value=laxis_native_call(env,e.function,-1,&arg,1);
    return value<0 ? value : 0;
}
INTERNAL int64_t laxis_timer_wall_now(struct laxis_timer_queue *q) {
    return laxis_timer_clock_elapsed(q->wall);
}
INTERNAL int64_t laxis_timer_wall_sleep(struct laxis_timer_queue *q,int64_t deadline) {
    return laxis_timer_clock_wait(q->wall,deadline);
}
