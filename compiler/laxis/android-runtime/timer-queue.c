#include "timer-queue.h"
#include <stddef.h>

#define INTERNAL __attribute__((visibility("hidden")))
extern int64_t laxis_reader_timer_schedule(struct laxis_timer_queue*,int64_t,int64_t,
    laxis_timer_callback,void*);
extern int64_t laxis_reader_timer_cancel(struct laxis_timer_queue*,int64_t);
extern int64_t laxis_reader_timer_advance(struct laxis_timer_queue*,int64_t,int64_t);

int64_t laxis_timer_queue_init(struct laxis_timer_queue *q,struct laxis_timer_entry *entries,
        int64_t capacity,const struct laxis_timer_clock *wall) {
    if (!q || !entries || capacity < 1 || capacity > 10000) return -3;
    for (int64_t i=0;i<capacity;++i) entries[i]=(struct laxis_timer_entry){0};
    *q=(struct laxis_timer_queue){entries,wall,capacity,1,0,0};
    return 0;
}
int64_t laxis_timer_schedule(struct laxis_timer_queue *q,int64_t delay,int64_t periodic,
        laxis_timer_callback call,void *context) {
    return q && call ? laxis_reader_timer_schedule(q,delay,periodic,call,context) : -3;
}
int64_t laxis_timer_cancel(struct laxis_timer_queue *q,int64_t id) {
    return q ? laxis_reader_timer_cancel(q,id) : -3;
}
int64_t laxis_timer_advance(struct laxis_timer_queue *q,int64_t duration,int64_t wall) {
    return q ? laxis_reader_timer_advance(q,duration,wall) : -3;
}
INTERNAL int64_t laxis_timer_field(const struct laxis_timer_queue *q,int64_t field) {
    switch (field) {
        case 0: return q->capacity;
        case 1: return q->next;
        case 2: return q->now;
        default: return q->ticking;
    }
}
INTERNAL int64_t laxis_timer_set(struct laxis_timer_queue *q,int64_t field,int64_t value) {
    if (field==2) q->now=value;
    else q->ticking=value;
    return 0;
}
INTERNAL int64_t laxis_timer_row(const struct laxis_timer_queue *q,int64_t i,int64_t field) {
    const struct laxis_timer_entry *e=q->entries+i;
    return field==0 ? e->id : field==1 ? e->due : e->period;
}
INTERNAL int64_t laxis_timer_write(struct laxis_timer_queue *q,int64_t i,int64_t due,
        int64_t period,laxis_timer_callback call,void *context) {
    const int64_t id=q->next++;
    q->entries[i]=(struct laxis_timer_entry){id,due,period,call,context};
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
    return e.call(e.context,due);
}
INTERNAL int64_t laxis_timer_wall_now(struct laxis_timer_queue *q) {
    return laxis_timer_clock_elapsed(q->wall);
}
INTERNAL int64_t laxis_timer_wall_sleep(struct laxis_timer_queue *q,int64_t deadline) {
    return laxis_timer_clock_wait(q->wall,deadline);
}
