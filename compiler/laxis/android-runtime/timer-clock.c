#define _POSIX_C_SOURCE 200809L
#include "timer-clock.h"
#include <errno.h>
#include <time.h>

extern int64_t laxis_unit_0_timer_clock_elapsed(int64_t,int64_t);
extern int64_t laxis_unit_0_timer_clock_deadline(int64_t,int64_t,int64_t);

static int64_t monotonic_milliseconds(void) {
    struct timespec value;
    if (clock_gettime(CLOCK_MONOTONIC,&value) != 0 || value.tv_sec < 0 ||
            value.tv_sec > (INT64_MAX-999)/1000 || value.tv_nsec < 0 || value.tv_nsec >= 1000000000)
        return -1;
    return (int64_t)value.tv_sec*1000 + value.tv_nsec/1000000;
}
int64_t laxis_timer_clock_init(struct laxis_timer_clock *clock) {
    if (!clock) return -3;
    clock->origin=monotonic_milliseconds();
    return clock->origin < 0 ? -1 : 0;
}
int64_t laxis_timer_clock_elapsed(const struct laxis_timer_clock *clock) {
    if (!clock || clock->origin<0) return -3;
    const int64_t now=monotonic_milliseconds();
    return now<0 ? -1 : laxis_unit_0_timer_clock_elapsed(now,clock->origin);
}
int64_t laxis_timer_clock_wait(const struct laxis_timer_clock *clock,int64_t deadline) {
    if (!clock || clock->origin<0) return -3;
    const int64_t now=monotonic_milliseconds();
    if (now<0) return -1;
    const int64_t end=laxis_unit_0_timer_clock_deadline(now,clock->origin,deadline);
    if (end<0) return end;
    if (end==now) return 0;
    const struct timespec target={.tv_sec=(time_t)(end/1000), .tv_nsec=(long)((end%1000)*1000000)};
    int status;
    do { status=clock_nanosleep(CLOCK_MONOTONIC,TIMER_ABSTIME,&target,0); } while (status==EINTR);
    return status==0 ? 0 : -1;
}
