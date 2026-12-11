#include "studio-launch.h"
#include <limits.h>
#include <string.h>
#include <sys/stat.h>
#define INTERNAL __attribute__((visibility("hidden")))

extern int64_t laxis_reader_studio_launch(struct laxis_environment*,int64_t,
    struct laxis_timer_session*,struct laxis_timer_entry*,int64_t,
    struct laxis_event_entry*,int64_t,struct laxis_studio_launch_result*);
extern int64_t laxis_reader_studio_apply_layout_preferences(struct laxis_environment*);
extern int64_t laxis_aot_studio_entry(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_native_startup_literal_text(struct laxis_environment*,const unsigned char*,int64_t);
extern int64_t laxis_aot_studio_dispatch(struct laxis_environment*,const int64_t*,int64_t) __attribute__((weak,visibility("hidden")));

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

static int valid_text(struct laxis_studio_text text,int64_t max) {
    return text.length>=0 && text.length<=max && (text.data || !text.length);
}

static int workspace_identity(int fd,struct stat *identity) {
    return fd>=0 && fd<INT_MAX && fstat(fd,identity)==0 && S_ISDIR(identity->st_mode);
}

static int64_t studio_request(struct laxis_environment *env,int fd,int stage,
        struct laxis_studio_text event,struct laxis_studio_text argument,struct laxis_studio_text edited) {
    struct stat identity;
    if (!env || !env->timer_session || env->open || env->studio_entry_fd_plus_one ||
        env->studio_dispatch_stage!=stage || !laxis_aot_studio_dispatch ||
        !workspace_identity(fd,&identity) || (uint64_t)identity.st_dev!=env->studio_workspace_device ||
        (uint64_t)identity.st_ino!=env->studio_workspace_inode) return -50;
    if (!valid_text(event,256) || !event.length ||
        !valid_text(argument,1048576) || !valid_text(edited,1048576)) return -3;
    const struct laxis_studio_text text[]={event,argument,edited};
    int64_t args[3],status=laxis_environment_begin(env);
    if (status<0) return status;
    for (size_t i=0;i<3;++i) {
        args[i]=laxis_native_startup_literal_text(env,text[i].data ? text[i].data : (const unsigned char*)"",text[i].length);
        if (args[i]<0) {
            (void)laxis_environment_rollback(env);
            return args[i];
        }
    }
    status=laxis_environment_commit(env);
    if (status<0) {
        (void)laxis_environment_rollback(env);
        return status;
    }
    env->studio_entry_fd_plus_one=fd+1;
    const int64_t value=laxis_aot_studio_dispatch(env,args,3);
    env->studio_entry_fd_plus_one=0;
    return value<0 ? value : laxis_arena_kind(env->arena,value)>=0 ? value : -52;
}

int64_t laxis_studio_launch_with_init(struct laxis_environment *env,int fd,
        struct laxis_timer_session *session,struct laxis_timer_entry *timers,int64_t nt,
        struct laxis_event_entry *events,int64_t ne,
        struct laxis_studio_text argument,struct laxis_studio_text edited,
        struct laxis_studio_launch_result *out) {
    static const struct laxis_studio_text init={(const unsigned char*)"init",4};
    struct stat identity;
    if (out) *out=(struct laxis_studio_launch_result){.phase=LAXIS_STUDIO_LAUNCH_INIT_REQUEST};
    if (!env || !laxis_aot_studio_dispatch)
        return laxis_studio_launch_report(out,LAXIS_STUDIO_LAUNCH_INIT_REQUEST,-50,0);
    if (!workspace_identity(fd,&identity) || !valid_text(argument,1048576) || !valid_text(edited,1048576))
        return laxis_studio_launch_report(out,LAXIS_STUDIO_LAUNCH_INIT_REQUEST,-3,0);
    const int64_t boot=laxis_studio_launch(env,fd,session,timers,nt,events,ne,out);
    if (boot<0) return boot;
    env->studio_workspace_device=(uint64_t)identity.st_dev;
    env->studio_workspace_inode=(uint64_t)identity.st_ino;
    env->studio_dispatch_stage=1;
    const int64_t result=studio_request(env,fd,1,init,argument,edited);
    env->studio_dispatch_stage=result<0 ? 0 : 2;
    return result<0 ? laxis_studio_launch_report(out,LAXIS_STUDIO_LAUNCH_INIT_REQUEST,result,0)
        : laxis_studio_launch_report(out,LAXIS_STUDIO_LAUNCH_RUNNING,0,result);
}

int64_t laxis_studio_dispatch(struct laxis_environment *env,int fd,
        struct laxis_studio_text event,struct laxis_studio_text argument,struct laxis_studio_text edited) {
    if (event.data && event.length==4 && memcmp(event.data,"init",4)==0) return -3;
    return studio_request(env,fd,2,event,argument,edited);
}
