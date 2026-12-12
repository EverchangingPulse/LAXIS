#ifndef LAXIS_ANDROID_EVENT_REGISTRY_H
#define LAXIS_ANDROID_EVENT_REGISTRY_H
#include <stdint.h>

/* Names and values are canonical handles from the same trusted runtime.
 * Calls/sink return zero or a negative status. Contexts must outlive emit.
 * Callbacks may subscribe or unsubscribe; new handlers wait for the next
 * emission. Do not reset the registry during callbacks. Single owner only. */
struct laxis_environment;
typedef int64_t (*laxis_event_callback)(void*,int64_t,int64_t*);
typedef int64_t (*laxis_event_sink)(void*,int64_t);
struct laxis_event_entry {
    int64_t id,name;
    laxis_event_callback call;
    void *context;
    int64_t function; /* Arena handle when call is NULL. */
};
struct laxis_event_registry {
    struct laxis_event_entry *entries;
    int64_t capacity,used,next,depth;
    struct laxis_environment *environment;
};
int64_t laxis_event_init(struct laxis_event_registry*,struct laxis_event_entry*,int64_t);
/* Dedicated, stable environment. Topics must be interned in this arena.
 * Value registration/emission requires no open arena transaction. */
int64_t laxis_event_init_for_environment(struct laxis_event_registry*,struct laxis_event_entry*,int64_t,
    struct laxis_environment*);
int64_t laxis_event_on_value(struct laxis_event_registry*,int64_t name,int64_t function);
/* Internal language entry: returns the boxed ID, not the raw row ID. */
int64_t laxis_event_on_boxed_value(struct laxis_event_registry*,int64_t,int64_t);
int64_t laxis_event_on(struct laxis_event_registry*,int64_t,laxis_event_callback,void*);
int64_t laxis_event_off(struct laxis_event_registry*,int64_t);
int64_t laxis_event_emit(struct laxis_event_registry*,int64_t,int64_t,laxis_event_sink,void*);
int64_t laxis_event_emit_list(struct laxis_event_registry*,int64_t name,int64_t value);
#endif
