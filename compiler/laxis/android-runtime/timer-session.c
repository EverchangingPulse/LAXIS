#include "timer-session.h"
#include "native-callables.h"
#include <string.h>
#define INTERNAL __attribute__((visibility("hidden")))

extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_arena_scalar_payload(void*,int64_t);
extern int64_t laxis_native_box_unit(struct laxis_environment*);
extern int64_t laxis_native_box_i64(struct laxis_environment*,int64_t);
extern int64_t laxis_native_startup_bool(struct laxis_environment*,int64_t);
extern int64_t laxis_reader_timer_project_status(struct laxis_environment*,int64_t,int64_t);

enum { TIMER_PUBLIC=1, TIMER_PRIVATE=2 };
enum { TIMER_AFTER,TIMER_EVERY,TIMER_CANCEL,TIMER_NOW,TIMER_ADVANCE,TIMER_RUN,
    TIMER_SUBSCRIBE,TIMER_UNSUBSCRIBE,TIMER_EMIT };

_Static_assert(sizeof(struct laxis_timer_session)<=256, "private worker timer session ABI");

static int64_t attach(struct laxis_environment *env,struct laxis_timer_session *s,
        struct laxis_timer_entry *timers,int64_t nt,struct laxis_event_entry *events,int64_t ne,
        int64_t exported_api) {
    if (!env || !env->arena || env->open || env->timer_session || !s ||
        !timers || nt<1 || nt>10000 || !events || ne<1 || ne>10000) return -3;
    int64_t status=laxis_timer_clock_init(&s->clock);
    if (status<0) return status;
    status=laxis_timer_queue_init_for_environment(&s->timers,timers,nt,&s->clock,env);
    if (status<0) return status;
    status=laxis_event_init_for_environment(&s->events,events,ne,env);
    if (status<0) return status;
    s->exported_api=exported_api;
    memset(s->functions,0,sizeof s->functions);
    env->timer_session=s;
    return 0;
}

int64_t laxis_timer_session_attach(struct laxis_environment *env,struct laxis_timer_session *s,
        struct laxis_timer_entry *timers,int64_t nt,struct laxis_event_entry *events,int64_t ne) {
    return attach(env,s,timers,nt,events,ne,TIMER_PUBLIC);
}

INTERNAL int64_t laxis_timer_session_attach_private(struct laxis_environment *env,
        struct laxis_timer_session *s,struct laxis_timer_entry *timers,int64_t nt,
        struct laxis_event_entry *events,int64_t ne) {
    return attach(env,s,timers,nt,events,ne,TIMER_PRIVATE);
}

static struct laxis_timer_session *attached_session(struct laxis_environment *env) {
    return env && env->arena && !env->open ? env->timer_session : NULL;
}
static struct laxis_timer_session *session(struct laxis_environment *env) {
    struct laxis_timer_session *s=attached_session(env);
    return s && s->exported_api==TIMER_PUBLIC ? s : NULL;
}
static int is_word(struct laxis_environment *env,int64_t value) {
    return laxis_arena_kind(env->arena,value)==3;
}
static int64_t box(struct laxis_environment *env,int64_t word) {
    return word<0 ? word : laxis_native_box_i64(env,word);
}
static int64_t boolean(struct laxis_environment *env,int64_t word) {
    return word<0 ? word : laxis_native_startup_bool(env,word!=0);
}
/* Private interpreter adapters; they use the session's monotonic clock,
 * not the compiled timer queue's virtual time or callback registry. */
INTERNAL int64_t laxis_native_interpreter_wall_now(struct laxis_environment *env) {
    struct laxis_timer_session *s=session(env);
    return s ? box(env,laxis_timer_clock_elapsed(&s->clock)) : -3;
}
INTERNAL int64_t laxis_native_interpreter_wall_wait(struct laxis_environment *env,int64_t deadline) {
    struct laxis_timer_session *s=session(env);
    if (!s) return -3;
    if (!is_word(env,deadline)) return -52;
    const int64_t status=laxis_timer_clock_wait(&s->clock,laxis_arena_scalar_payload(env->arena,deadline));
    return status<0 ? status : laxis_native_box_unit(env);
}
static int64_t public_status(struct laxis_environment *env,int64_t op,int64_t status) {
    return status<0 ? laxis_reader_timer_project_status(env,op,status) : status;
}
static int64_t public_unavailable(struct laxis_environment *env,int64_t op) {
    const struct laxis_timer_session *s=attached_session(env);
    return s && s->exported_api==TIMER_PRIVATE ? public_status(env,op,-11) : -3;
}
static int64_t schedule(struct laxis_environment *env,int64_t delay,int64_t fn,int64_t periodic) {
    const int64_t op=periodic ? TIMER_EVERY : TIMER_AFTER;
    struct laxis_timer_session *s=session(env);
    if (!s) return public_unavailable(env,op);
    if (!is_word(env,delay)) return public_status(env,op,-9);
    return box(env,public_status(env,op,laxis_timer_schedule_value(&s->timers,
        laxis_arena_scalar_payload(env->arena,delay),periodic,fn)));
}
static int64_t advance(struct laxis_environment *env,int64_t time,int64_t wall) {
    const int64_t op=wall ? TIMER_RUN : TIMER_ADVANCE;
    struct laxis_timer_session *s=session(env);
    if (!s) return public_unavailable(env,op);
    if (!is_word(env,time)) return public_status(env,op,-9);
    return box(env,public_status(env,op,laxis_timer_advance(&s->timers,
        laxis_arena_scalar_payload(env->arena,time),wall)));
}
INTERNAL int64_t laxis_native_timer_after(struct laxis_environment *env,int64_t time,int64_t fn) {
    return schedule(env,time,fn,0);
}
INTERNAL int64_t laxis_native_timer_every(struct laxis_environment *env,int64_t time,int64_t fn) {
    return schedule(env,time,fn,1);
}
INTERNAL int64_t laxis_native_timer_advance(struct laxis_environment *env,int64_t time) {
    return advance(env,time,0);
}
INTERNAL int64_t laxis_native_timer_run(struct laxis_environment *env,int64_t time) {
    return advance(env,time,1);
}
INTERNAL int64_t laxis_native_timer_now(struct laxis_environment *env) {
    struct laxis_timer_session *s=session(env);
    return s ? box(env,laxis_timer_clock_value(&s->timers)) : public_unavailable(env,TIMER_NOW);
}
INTERNAL int64_t laxis_native_timer_cancel(struct laxis_environment *env,int64_t id) {
    struct laxis_timer_session *s=session(env);
    if (!s) return public_unavailable(env,TIMER_CANCEL);
    if (!is_word(env,id)) return public_status(env,TIMER_CANCEL,-9);
    return boolean(env,laxis_timer_cancel(&s->timers,laxis_arena_scalar_payload(env->arena,id)));
}
INTERNAL int64_t laxis_native_event_subscribe(struct laxis_environment *env,int64_t topic,int64_t fn) {
    struct laxis_timer_session *s=session(env);
    if (!s) return public_unavailable(env,TIMER_SUBSCRIBE);
    if (laxis_arena_kind(env->arena,topic)!=7) return public_status(env,TIMER_SUBSCRIBE,-10);
    return box(env,public_status(env,TIMER_SUBSCRIBE,laxis_event_on_value(&s->events,topic,fn)));
}
INTERNAL int64_t laxis_native_event_unsubscribe(struct laxis_environment *env,int64_t id) {
    struct laxis_timer_session *s=session(env);
    if (!s) return public_unavailable(env,TIMER_UNSUBSCRIBE);
    if (!is_word(env,id)) return public_status(env,TIMER_UNSUBSCRIBE,-9);
    return boolean(env,laxis_event_off(&s->events,laxis_arena_scalar_payload(env->arena,id)));
}
INTERNAL int64_t laxis_native_event_list(struct laxis_environment *env,int64_t topic,int64_t value) {
    struct laxis_timer_session *s=session(env);
    if (!s) return public_unavailable(env,TIMER_EMIT);
    if (laxis_arena_kind(env->arena,topic)!=7) return public_status(env,TIMER_EMIT,-10);
    return public_status(env,TIMER_EMIT,laxis_event_emit_list(&s->events,topic,value));
}

/* Translate the standard boxed callable ABI into the existing direct entry
 * ABI. Both forms use the same verified LAXIS queue and event functions. */
#define TIMER_UNARY(name,entry) \
    static int64_t name(struct laxis_environment *env,const int64_t *args,int64_t count) { \
        return count==1 && args ? entry(env,args[0]) : -51; \
    }

#define TIMER_BINARY(name,entry) \
    static int64_t name(struct laxis_environment *env,const int64_t *args,int64_t count) { \
        return count==2 && args ? entry(env,args[0],args[1]) : -51; \
    }

TIMER_BINARY(boxed_after,laxis_native_timer_after)
TIMER_BINARY(boxed_every,laxis_native_timer_every)
TIMER_UNARY(boxed_cancel,laxis_native_timer_cancel)
TIMER_UNARY(boxed_advance,laxis_native_timer_advance)
TIMER_UNARY(boxed_run,laxis_native_timer_run)
TIMER_BINARY(boxed_subscribe,laxis_native_event_subscribe)
TIMER_UNARY(boxed_unsubscribe,laxis_native_event_unsubscribe)
TIMER_BINARY(boxed_emit,laxis_native_event_list)

static int64_t boxed_now(struct laxis_environment *env,const int64_t *args,int64_t count) {
    (void)args;
    return count==0 ? laxis_native_timer_now(env) : -51;
}

INTERNAL int64_t laxis_native_timer_session_function(struct laxis_environment *env,int64_t op) {
    static const struct laxis_closure_descriptor code[]={
        {2,0,boxed_after},{2,0,boxed_every},{1,0,boxed_cancel},{0,0,boxed_now},
        {1,0,boxed_advance},{1,0,boxed_run},{2,0,boxed_subscribe},{1,0,boxed_unsubscribe},
        {2,0,boxed_emit}
    };
    _Static_assert(sizeof code/sizeof code[0]==LAXIS_TIMER_FUNCTION_COUNT,
        "timer callable cache ABI");
    /* Looking up a value is harmless; its eventual call checks access. */
    struct laxis_timer_session *s=attached_session(env);
    if (!s || op<0 || op>=LAXIS_TIMER_FUNCTION_COUNT) return -3;
    int64_t *slot=&s->functions[op];
    if (*slot>0) return *slot;
    const int64_t value=laxis_native_closure_new(env,&code[op],0);
    if (value>0) *slot=value;
    return value;
}
