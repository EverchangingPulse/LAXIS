#ifndef LAXIS_ANDROID_TIMER_SESSION_H
#define LAXIS_ANDROID_TIMER_SESSION_H
#include "runtime-bindings.h"
#include "event-registry.h"
#include "timer-queue.h"

struct laxis_timer_session {
    struct laxis_timer_clock clock;
    struct laxis_timer_queue timers;
    struct laxis_event_registry events;
};
/* Single owner. Storage and environment must outlive the session. Attach once
 * before running interactive native code; do not attach during activation. */
int64_t laxis_timer_session_attach(struct laxis_environment*,struct laxis_timer_session*,
    struct laxis_timer_entry*,int64_t,struct laxis_event_entry*,int64_t);
#endif
