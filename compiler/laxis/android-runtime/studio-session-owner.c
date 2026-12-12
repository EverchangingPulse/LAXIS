#include "studio-session-owner.h"

#include <fcntl.h>
#include <stddef.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <unistd.h>

/* A live designer may hold both validated layout trees and its native model.
 * Exhaustion stays checked; never reset an arena under registered closures. */
enum {
    STUDIO_ARENA_SLOTS=16384,
    STUDIO_ARENA_TEXT=1048576,
    STUDIO_SCOPE_FRAMES=1024,
    STUDIO_SCOPE_ROWS=8192,
    STUDIO_TIMER_CAPACITY=1024,
    STUDIO_EVENT_CAPACITY=1024
};
extern int64_t laxis_app_arena_init(void*,size_t,size_t,size_t);

struct laxis_studio_owner {
    struct laxis_environment env;
    struct laxis_timer_session session;
    struct laxis_scope_frame frames[STUDIO_SCOPE_FRAMES];
    struct laxis_scope_row rows[STUDIO_SCOPE_ROWS];
    struct laxis_timer_entry timers[STUDIO_TIMER_CAPACITY];
    struct laxis_event_entry events[STUDIO_EVENT_CAPACITY];
    _Alignas(8) unsigned char memory[32+STUDIO_ARENA_SLOTS*32+STUDIO_ARENA_TEXT];
    atomic_uint busy;
    int fd;
};

void laxis_studio_owner_destroy(struct laxis_studio_owner *owner) {
    if (!owner) return;
    if (owner->fd>=0) close(owner->fd);
    free(owner);
}

int64_t laxis_studio_owner_start(int workspace_fd,
        struct laxis_studio_text argument,struct laxis_studio_text edited,
        laxis_studio_consume consume,void *context,struct laxis_studio_owner **out_owner,
        struct laxis_studio_launch_result *diagnostic) {
    struct laxis_studio_launch_result result={.phase=LAXIS_STUDIO_LAUNCH_SERVICES,.status=-3};
    if (out_owner) *out_owner=NULL;
    if (diagnostic) *diagnostic=result;
    if (!out_owner || !consume || workspace_fd<0) return -3;
    struct laxis_studio_owner *owner=calloc(1,sizeof *owner);
    if (!owner) {
        if (diagnostic) diagnostic->status=-53;
        return -53;
    }
    atomic_init(&owner->busy,0);
    owner->fd=fcntl(workspace_fd,F_DUPFD_CLOEXEC,0);
    int64_t status=owner->fd<0 ? -3 :
        laxis_app_arena_init(owner->memory,sizeof owner->memory,STUDIO_ARENA_SLOTS,STUDIO_ARENA_TEXT);
    if (status>=0) status=laxis_environment_init(&owner->env,owner->memory,owner->frames,
        STUDIO_SCOPE_FRAMES,owner->rows,STUDIO_SCOPE_ROWS);
    if (status>=0) status=laxis_studio_launch_with_init(&owner->env,owner->fd,
        &owner->session,owner->timers,STUDIO_TIMER_CAPACITY,owner->events,STUDIO_EVENT_CAPACITY,
        argument,edited,&result);
    if (status>=0) status=consume(owner->memory,result.value,context);
    result.status=status;
    result.value=0;
    if (diagnostic) *diagnostic=result;
    if (status<0) {
        laxis_studio_owner_destroy(owner);
        return status;
    }
    *out_owner=owner;
    return 0;
}

int64_t laxis_studio_owner_request(struct laxis_studio_owner *owner,
        struct laxis_studio_text event,struct laxis_studio_text argument,
        struct laxis_studio_text edited,laxis_studio_consume consume,void *context) {
    if (!owner || !consume) return -3;
    if (atomic_exchange_explicit(&owner->busy,1,memory_order_acquire)) return -50;
    int64_t value=laxis_studio_dispatch(&owner->env,owner->fd,event,argument,edited);
    if (value>=0) value=consume(owner->memory,value,context);
    atomic_store_explicit(&owner->busy,0,memory_order_release);
    return value;
}

int64_t laxis_studio_owner_query(struct laxis_studio_owner *owner,
        struct laxis_studio_text first,struct laxis_studio_text second,void *out) {
    if (!owner || !out) return -3;
    if (atomic_exchange_explicit(&owner->busy,1,memory_order_acquire)) return -50;
    const int64_t status=laxis_studio_query(&owner->env,owner->fd,first,second,out);
    atomic_store_explicit(&owner->busy,0,memory_order_release);
    return status;
}
