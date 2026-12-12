#ifndef LAXIS_ANDROID_TIMER_SESSION_H
#define LAXIS_ANDROID_TIMER_SESSION_H
#include "runtime-bindings.h"
#include "event-registry.h"
#include "timer-queue.h"

enum { LAXIS_TIMER_FUNCTION_COUNT=9 };
struct laxis_timer_session {
    struct laxis_timer_clock clock;
    struct laxis_timer_queue timers;
    struct laxis_event_registry events;
    int64_t exported_api;
    int64_t functions[LAXIS_TIMER_FUNCTION_COUNT];
};
/* Single owner. Storage and environment must outlive the session. Attach once
 * before running interactive native code; do not attach during activation. */
int64_t laxis_timer_session_attach(struct laxis_environment*,struct laxis_timer_session*,
    struct laxis_timer_entry*,int64_t,struct laxis_event_entry*,int64_t);
/* Private native workers keep the callable ABI but receive no timer/event
 * capability. A worker cannot share or create public scheduling effects. */
int64_t laxis_timer_session_attach_private(struct laxis_environment*,struct laxis_timer_session*,
    struct laxis_timer_entry*,int64_t,struct laxis_event_entry*,int64_t);
#endif
