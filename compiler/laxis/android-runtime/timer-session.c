#include "timer-session.h"
#define INTERNAL __attribute__((visibility("hidden")))

extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_arena_scalar_payload(void*,int64_t);
extern int64_t laxis_native_box_unit(struct laxis_environment*);
extern int64_t laxis_native_box_i64(struct laxis_environment*,int64_t);
extern int64_t laxis_native_startup_bool(struct laxis_environment*,int64_t);

int64_t laxis_timer_session_attach(struct laxis_environment *env,struct laxis_timer_session *s,
        struct laxis_timer_entry *timers,int64_t nt,struct laxis_event_entry *events,int64_t ne) {
    if (!env || !env->arena || env->open || env->timer_session || !s ||
        !timers || nt<1 || nt>10000 || !events || ne<1 || ne>10000) return -3;
    int64_t status=laxis_timer_clock_init(&s->clock);
    if (status<0) return status;
    status=laxis_timer_queue_init_for_environment(&s->timers,timers,nt,&s->clock,env);
    if (status<0) return status;
    status=laxis_event_init_for_environment(&s->events,events,ne,env);
    if (status<0) return status;
    env->timer_session=s;
    return 0;
}
static struct laxis_timer_session *session(struct laxis_environment *env) {
    return env && env->arena && !env->open ? env->timer_session : 0;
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
static int64_t schedule(struct laxis_environment *env,int64_t delay,int64_t fn,int64_t periodic) {
    struct laxis_timer_session *s=session(env);
    if (!s) return -3;
    if (!is_word(env,delay)) return -52;
    return box(env,laxis_timer_schedule_value(&s->timers,
        laxis_arena_scalar_payload(env->arena,delay),periodic,fn));
}
static int64_t advance(struct laxis_environment *env,int64_t time,int64_t wall) {
    struct laxis_timer_session *s=session(env);
    if (!s) return -3;
    if (!is_word(env,time)) return -52;
    return box(env,laxis_timer_advance(&s->timers,laxis_arena_scalar_payload(env->arena,time),wall));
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
    return s ? box(env,laxis_timer_clock_value(&s->timers)) : -3;
}
INTERNAL int64_t laxis_native_timer_cancel(struct laxis_environment *env,int64_t id) {
    struct laxis_timer_session *s=session(env);
    if (!s) return -3;
    if (!is_word(env,id)) return -52;
    return boolean(env,laxis_timer_cancel(&s->timers,laxis_arena_scalar_payload(env->arena,id)));
}
INTERNAL int64_t laxis_native_event_subscribe(struct laxis_environment *env,int64_t topic,int64_t fn) {
    struct laxis_timer_session *s=session(env);
    return s ? box(env,laxis_event_on_value(&s->events,topic,fn)) : -3;
}
INTERNAL int64_t laxis_native_event_unsubscribe(struct laxis_environment *env,int64_t id) {
    struct laxis_timer_session *s=session(env);
    if (!s) return -3;
    if (!is_word(env,id)) return -52;
    return boolean(env,laxis_event_off(&s->events,laxis_arena_scalar_payload(env->arena,id)));
}
INTERNAL int64_t laxis_native_event_list(struct laxis_environment *env,int64_t topic,int64_t value) {
    struct laxis_timer_session *s=session(env);
    return s ? laxis_event_emit_list(&s->events,topic,value) : -3;
}
