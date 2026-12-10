#ifndef LAXIS_ANDROID_TIMER_QUEUE_H
#define LAXIS_ANDROID_TIMER_QUEUE_H
#include "timer-clock.h"

/* A trusted native producer owns the queue and callback contexts. A callback
 * returns zero on success or a negative status. Only the owning thread may
 * use the queue; callbacks may schedule/cancel, but cannot advance it. */
typedef int64_t (*laxis_timer_callback)(void *context,int64_t due);
struct laxis_timer_entry {
    int64_t id,due,period;
    laxis_timer_callback call;
    void *context;
};
struct laxis_timer_queue {
    struct laxis_timer_entry *entries;
    const struct laxis_timer_clock *wall;
    int64_t capacity,next,now,ticking;
};
int64_t laxis_timer_queue_init(struct laxis_timer_queue*,struct laxis_timer_entry*,
    int64_t capacity,const struct laxis_timer_clock*);
int64_t laxis_timer_schedule(struct laxis_timer_queue*,int64_t delay,int64_t periodic,
    laxis_timer_callback,void*);
int64_t laxis_timer_cancel(struct laxis_timer_queue*,int64_t id);
int64_t laxis_timer_advance(struct laxis_timer_queue*,int64_t duration,int64_t wall);
#endif
