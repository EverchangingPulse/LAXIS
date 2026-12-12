#include "studio-launch.h"
#include <limits.h>
#include <string.h>
#include <sys/stat.h>
#define INTERNAL __attribute__((visibility("hidden")))

extern int64_t laxis_reader_studio_launch(struct laxis_environment*,int64_t,
    struct laxis_timer_session*,struct laxis_timer_entry*,int64_t,
    struct laxis_event_entry*,int64_t,struct laxis_studio_launch_result*);
extern int64_t laxis_reader_studio_apply_layout_preferences(struct laxis_environment*);
extern int64_t laxis_aot_studio_adaptive_keys_value(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_origin_path_value(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_origin_copy_alternate(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_chat_budget_expanded_value(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_chat_token_budget_value(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_chat_optimization_value(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_chat_agents_value(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_chat_agent_value(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_profile_value(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_expanded_folders_value(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_adaptive_destinations_value(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_builtins_value(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_layout_style_default_value(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_git_target_value(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_aot_studio_entry(struct laxis_environment*,const int64_t*,int64_t);
extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_arena_linked_text(void*,const unsigned char*,int64_t);
extern int64_t laxis_native_startup_literal_text(struct laxis_environment*,const unsigned char*,int64_t);
extern struct laxis_studio_text laxis_aot_studio_source_view(void)
    __attribute__((weak,visibility("hidden")));

extern struct laxis_studio_text laxis_aot_studio_wiki_source_view(int64_t)
    __attribute__((weak,visibility("hidden")));

enum { STUDIO_SOURCE_LIMIT=1048576 };

/* Bind from the linked image, not the workspace or a caller-provided string.
 * A future verifier must install its own source on a separate candidate
 * environment before dispatching against that candidate. */
static int64_t bind_linked_source(struct laxis_environment *env) {
    if (!env || !env->arena || env->open || env->studio_source_bytes ||
        !laxis_aot_studio_source_view) return -50;
    const struct laxis_studio_text source=laxis_aot_studio_source_view();
    if (!source.data || source.length<1 || source.length>STUDIO_SOURCE_LIMIT) return -52;
    env->studio_source_bytes=source.data;
    env->studio_source_length=source.length;
    return 0;
}

INTERNAL int64_t laxis_native_studio_source(struct laxis_environment *env) {
    if (!env || !env->arena || env->open || !env->studio_entry_fd_plus_one ||
        !env->studio_source_bytes || env->studio_source_length<1 ||
        env->studio_source_length>STUDIO_SOURCE_LIMIT) return -50;
    if (env->studio_source_handle>0) return env->studio_source_handle;
    const int64_t source=laxis_arena_linked_text(env->arena,env->studio_source_bytes,
        env->studio_source_length);
    if (source<1) return -53;
    env->studio_source_handle=source;
    return source;
}

INTERNAL int64_t laxis_native_studio_wiki_source(struct laxis_environment *env,int64_t index) {
    if (!env || !env->arena || env->open || !env->studio_entry_fd_plus_one ||
            !laxis_aot_studio_wiki_source_view || index<0 || index>1) return -50;
    const struct laxis_studio_text source=laxis_aot_studio_wiki_source_view(index);
    if (!source.data || source.length<1 || source.length>262144) return -52;
    const int64_t value=laxis_arena_linked_text(env->arena,source.data,source.length);
    return value<0 ? -53 : value;
}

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
INTERNAL int64_t laxis_native_committed_write(struct laxis_environment *env,
        const unsigned char *name,int64_t length,int64_t value) {
    return env && env->timer_session && !env->open
        ? laxis_environment_assign_root(env,name,length,value) : -50;
}
INTERNAL int64_t laxis_studio_launch_preferences(struct laxis_environment *env,int fd) {
    if (fd<0 || fd==INT_MAX || env->studio_entry_fd_plus_one) return -3;
    env->studio_entry_fd_plus_one=fd+1;
    const int64_t result=laxis_reader_studio_apply_layout_preferences(env);
    env->studio_entry_fd_plus_one=0;
    return result;
}
static int64_t install_scalar_root(struct laxis_environment *env,
        const unsigned char *binding,int64_t length,int64_t value,int64_t kind) {
    if (value<0) return value;
    if (laxis_arena_kind(env->arena,value)!=kind) return -52;
    int64_t status=laxis_environment_begin(env);
    if (status<0) return status;
    const int64_t key=laxis_environment_intern(env,binding,length);
    status=key<0 ? key : laxis_environment_define(env,0,key,value);
    if (status>=0) status=laxis_environment_commit(env);
    if (status<0) {
        (void)laxis_environment_rollback(env);
        return status;
    }
    return status;
}
typedef int64_t (*studio_root_initializer)(struct laxis_environment*,const int64_t*,int64_t);
static int64_t install_list_root(struct laxis_environment *env,
        const unsigned char *binding,int64_t length,studio_root_initializer initialize) {
    int64_t status=laxis_environment_begin(env);
    if (status<0) return status;
    const int64_t value=initialize(env,0,0);
    if (value<0) status=value;
    else if (laxis_arena_kind(env->arena,value)!=2) status=-52;
    else {
        const int64_t key=laxis_environment_intern(env,binding,length);
        status=key<0 ? key : laxis_environment_define(env,0,key,value);
    }
    if (status>=0) status=laxis_environment_commit(env);
    if (status<0) (void)laxis_environment_rollback(env);
    return status;
}
INTERNAL int64_t laxis_studio_launch_entry(struct laxis_environment *env,int fd) {
    if (fd<0 || fd==INT_MAX || env->studio_entry_fd_plus_one) return -3;
    env->studio_entry_fd_plus_one=fd+1;
    static const unsigned char origin_key[]="studio-entry",git_key[]="git-target",
        adaptive_key[]="adaptive-keys",style_key[]="layout-style-default",builtins_key[]="builtins",
        chat_budget_key[]="chat-budget-expanded",chat_token_key[]="chat-token-budget",
        chat_optimization_key[]="chat-optimization-profile",
        chat_agents_key[]="chat-agents",chat_agent_key[]="chat-agent",
        profile_key[]="profile",expanded_folders_key[]="expanded-folders",
        destinations_key[]="adaptive-destinations";
    const int64_t origin_root=install_scalar_root(env,origin_key,sizeof(origin_key)-1,
        laxis_aot_studio_origin_path_value(env,0,0),1);
    const int64_t origin=origin_root<0 ? origin_root : laxis_aot_studio_origin_copy_alternate(env,0,0);
    const int64_t keys=origin<0 ? origin : install_list_root(env,adaptive_key,sizeof(adaptive_key)-1,
        laxis_aot_studio_adaptive_keys_value);
    const int64_t layout=keys<0 ? keys : install_list_root(env,style_key,sizeof(style_key)-1,
        laxis_aot_studio_layout_style_default_value);
    const int64_t builtins=layout<0 ? layout : install_list_root(env,builtins_key,sizeof(builtins_key)-1,
        laxis_aot_studio_builtins_value);
    const int64_t target=builtins<0 ? builtins : install_scalar_root(env,git_key,sizeof(git_key)-1,
        laxis_aot_studio_git_target_value(env,0,0),1);
    const int64_t budget=target<0 ? target : install_scalar_root(env,chat_budget_key,
        sizeof(chat_budget_key)-1,laxis_aot_studio_chat_budget_expanded_value(env,0,0),4);
    const int64_t tokens=budget<0 ? budget : install_scalar_root(env,chat_token_key,
        sizeof(chat_token_key)-1,laxis_aot_studio_chat_token_budget_value(env,0,0),3);
    const int64_t optimization=tokens<0 ? tokens : install_scalar_root(env,chat_optimization_key,
        sizeof(chat_optimization_key)-1,laxis_aot_studio_chat_optimization_value(env,0,0),1);
    /* Initialize the registry outside the binding transaction: its
     * verified LAXIS functions read workspace data and make native calls. */
    const int64_t graph=optimization<0 ? optimization : laxis_aot_studio_chat_agents_value(env,0,0);
    const int64_t agents=graph<0 ? graph : install_scalar_root(env,chat_agents_key,
        sizeof(chat_agents_key)-1,graph,2);
    const int64_t agent=agents<0 ? agents : install_scalar_root(env,chat_agent_key,
        sizeof(chat_agent_key)-1,laxis_aot_studio_chat_agent_value(env,0,0),1);
    const int64_t profile=agent<0 ? agent : install_scalar_root(env,profile_key,
        sizeof(profile_key)-1,laxis_aot_studio_profile_value(env,0,0),7);
    const int64_t folders=profile<0 ? profile : install_list_root(env,expanded_folders_key,
        sizeof(expanded_folders_key)-1,laxis_aot_studio_expanded_folders_value);
    const int64_t destinations=folders<0 ? folders : install_list_root(env,destinations_key,
        sizeof(destinations_key)-1,laxis_aot_studio_adaptive_destinations_value);
    const int64_t value=destinations<0 ? destinations : laxis_aot_studio_entry(env,0,0);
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
    const int64_t source=bind_linked_source(env);
    if (source<0) return laxis_studio_launch_report(out,LAXIS_STUDIO_LAUNCH_SOURCE,source,0);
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

/* Same verified owner and workspace as a normal request, but only the
 * statically linked read-only entry is reachable. Pass borrowed text down
 * unchanged so no request value can be allocated in the owner here. */
extern int64_t laxis_reader_studio_query_input(struct laxis_environment*,
    const uint64_t*,void*) __attribute__((weak,visibility("hidden")));

int64_t laxis_studio_query(struct laxis_environment *env,int fd,
        struct laxis_studio_text first,struct laxis_studio_text second,void *out) {
    struct stat identity;
    if (!env || !env->timer_session || env->open || env->studio_entry_fd_plus_one ||
        env->studio_dispatch_stage!=2 || !laxis_reader_studio_query_input ||
        !workspace_identity(fd,&identity) || (uint64_t)identity.st_dev!=env->studio_workspace_device ||
        (uint64_t)identity.st_ino!=env->studio_workspace_inode) return -50;
    if (!out || !valid_text(first,1048576) || !valid_text(second,1048576)) return -3;
    const uint64_t spans[]={(uintptr_t)first.data,(uint64_t)first.length,
        (uintptr_t)second.data,(uint64_t)second.length};
    env->studio_entry_fd_plus_one=fd+1;
    const int64_t status=laxis_reader_studio_query_input(env,spans,out);
    env->studio_entry_fd_plus_one=0;
    return status;
}
