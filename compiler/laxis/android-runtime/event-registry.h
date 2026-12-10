#ifndef LAXIS_ANDROID_EVENT_REGISTRY_H
#define LAXIS_ANDROID_EVENT_REGISTRY_H
#include <stdint.h>

/* Names and values are canonical handles from the same trusted runtime.
 * Calls/sink return zero or a negative status. Contexts must outlive emit.
 * Callbacks may subscribe or unsubscribe; new handlers wait for the next
 * emission. Do not reset the registry during callbacks. Single owner only. */
typedef int64_t (*laxis_event_callback)(void*,int64_t,int64_t*);
typedef int64_t (*laxis_event_sink)(void*,int64_t);
struct laxis_event_entry {
    int64_t id,name;
    laxis_event_callback call;
    void *context;
};
struct laxis_event_registry {
    struct laxis_event_entry *entries;
    int64_t capacity,used,next,depth;
};
int64_t laxis_event_init(struct laxis_event_registry*,struct laxis_event_entry*,int64_t);
int64_t laxis_event_on(struct laxis_event_registry*,int64_t,laxis_event_callback,void*);
int64_t laxis_event_off(struct laxis_event_registry*,int64_t);
int64_t laxis_event_emit(struct laxis_event_registry*,int64_t,int64_t,laxis_event_sink,void*);
#endif
