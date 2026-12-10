#ifndef LAXIS_ANDROID_TIMER_CLOCK_H
#define LAXIS_ANDROID_TIMER_CLOCK_H
#include <stdint.h>
struct laxis_timer_clock { int64_t origin; };
/* Calls are per interpreter session. Return -1 for platform failure,
 * -2 for invalid interval, -3 for invalid state. */
int64_t laxis_timer_clock_init(struct laxis_timer_clock*);
int64_t laxis_timer_clock_elapsed(const struct laxis_timer_clock*);
int64_t laxis_timer_clock_wait(const struct laxis_timer_clock*,int64_t deadline);
#endif
