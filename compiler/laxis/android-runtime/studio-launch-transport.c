#include "studio-launch.h"
#include <limits.h>
#define INTERNAL __attribute__((visibility("hidden")))

extern int64_t laxis_reader_studio_launch(struct laxis_environment*,int64_t,
    struct laxis_timer_session*,struct laxis_timer_entry*,int64_t,
    struct laxis_event_entry*,int64_t,struct laxis_studio_launch_result*);
extern int64_t laxis_reader_studio_apply_layout_preferences(struct laxis_environment*);
extern int64_t laxis_aot_studio_entry(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_arena_kind(void*,int64_t);

INTERNAL int64_t laxis_studio_launch_first(struct laxis_environment *env,int fd,
        struct laxis_studio_launch_result *out) {
    return laxis_studio_first_stage(env,fd,out ? &out->first_stage : 0);
}
INTERNAL int64_t laxis_studio_launch_services(struct laxis_environment *env,
        struct laxis_timer_session *session,struct laxis_timer_entry *timers,int64_t nt,
        struct laxis_event_entry *events,int64_t ne) {
    return laxis_timer_session_attach(env,session,timers,nt,events,ne);
}
INTERNAL int64_t laxis_native_committed_read(struct laxis_environment *env,
        const unsigned char *name,int64_t length) {
    return env && env->timer_session && !env->open
        ? laxis_environment_lookup(env,0,name,length,0) : -50;
}
INTERNAL int64_t laxis_studio_launch_preferences(struct laxis_environment *env,int fd) {
    if (fd<0 || fd==INT_MAX || env->studio_entry_fd_plus_one) return -3;
    env->studio_entry_fd_plus_one=fd+1;
    const int64_t result=laxis_reader_studio_apply_layout_preferences(env);
    env->studio_entry_fd_plus_one=0;
    return result;
}
INTERNAL int64_t laxis_studio_launch_entry(struct laxis_environment *env,int fd) {
    if (fd<0 || fd==INT_MAX || env->studio_entry_fd_plus_one) return -3;
    env->studio_entry_fd_plus_one=fd+1;
    const int64_t value=laxis_aot_studio_entry(env,0,0);
    env->studio_entry_fd_plus_one=0;
    return value<0 ? value : laxis_arena_kind(env->arena,value)>=0 ? value : -52;
}
INTERNAL int64_t laxis_studio_launch_report(struct laxis_studio_launch_result *out,
        int64_t phase,int64_t status,int64_t value) {
    if (out) {
        out->phase=phase;
        out->status=status;
        out->value=value;
    }
    return status;
}
int64_t laxis_studio_launch(struct laxis_environment *env,int fd,
        struct laxis_timer_session *session,struct laxis_timer_entry *timers,int64_t nt,
        struct laxis_event_entry *events,int64_t ne,struct laxis_studio_launch_result *out) {
    if (out) *out=(struct laxis_studio_launch_result){.phase=LAXIS_STUDIO_LAUNCH_SERVICES};
    if (!session || !timers || nt<1 || nt>10000 || !events || ne<1 || ne>10000)
        return laxis_studio_launch_report(out,LAXIS_STUDIO_LAUNCH_SERVICES,-3,0);
    return laxis_reader_studio_launch(env,fd,session,timers,nt,events,ne,out);
}
