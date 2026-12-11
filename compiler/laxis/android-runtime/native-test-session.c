#include "native-test-session.h"
#include "timer-session.h"
#include <stdlib.h>
#include <string.h>

enum { TEST_SLOTS=8192, TEST_TEXT=1048576, TEST_FRAMES=1024, TEST_ROWS=8192,
    TEST_TIMERS=1024, TEST_EVENTS=1024 };
struct laxis_test_owner {
    struct laxis_environment env;
    struct laxis_timer_session session;
    struct laxis_scope_frame frames[TEST_FRAMES];
    struct laxis_scope_row rows[TEST_ROWS];
    struct laxis_timer_entry timers[TEST_TIMERS];
    struct laxis_event_entry events[TEST_EVENTS];
    char *log;
    size_t log_size,log_capacity;
    _Alignas(8) unsigned char memory[32+TEST_SLOTS*32+TEST_TEXT];
};
struct test_view { const unsigned char *data; uint64_t length; };
extern int64_t laxis_arena_init(void*,size_t,size_t,size_t);
extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_arena_scalar_payload(void*,int64_t);
extern int64_t laxis_arena_car(void*,int64_t);
extern int64_t laxis_arena_cdr(void*,int64_t);
extern struct test_view laxis_arena_text_view(void*,int64_t);

/* The linked test entry may print, but unrelated environments and
 * concurrent jobs must not write into this run's result. */
static _Thread_local struct laxis_test_owner *active_test;
__attribute__((visibility("hidden")))
int64_t laxis_native_test_append(struct laxis_environment *env,int64_t text) {
    struct laxis_test_owner *owner=active_test;
    if (!owner || env!=&owner->env) return -50;
    const struct test_view view=laxis_arena_text_view(owner->memory,text);
    if (!view.data) return -52;
    if (view.length>TEST_TEXT-owner->log_size) return -53;
    const size_t size=owner->log_size+(size_t)view.length;
    if (size>owner->log_capacity) {
        size_t capacity=owner->log_capacity ? owner->log_capacity : 256;
        while (capacity<size) capacity*=2;
        char *log=realloc(owner->log,capacity);
        if (!log) return -53;
        owner->log=log;
        owner->log_capacity=capacity;
    }
    if (view.length) memcpy(owner->log+owner->log_size,view.data,(size_t)view.length);
    owner->log_size=size;
    return text;
}

static int64_t copy_result(struct laxis_test_owner *owner,int64_t value,
        int64_t elapsed,struct laxis_test_result *result) {
    void *arena=owner->memory;
    if (laxis_arena_kind(arena,value)!=2) return -52;
    const int64_t flag=laxis_arena_car(arena,value);
    const int64_t tail=laxis_arena_cdr(arena,value);
    if (laxis_arena_kind(arena,flag)!=4 || laxis_arena_kind(arena,tail)!=2 ||
        laxis_arena_cdr(arena,tail)!=0) return -52;
    const int64_t passed=laxis_arena_scalar_payload(arena,flag);
    const struct test_view view=laxis_arena_text_view(arena,laxis_arena_car(arena,tail));
    if ((passed!=0 && passed!=1) || !view.data || view.length>TEST_TEXT) return -52;
    if (view.length>TEST_TEXT-owner->log_size) return -53;
    const size_t size=owner->log_size+(size_t)view.length;
    char *text=malloc(size+1);
    if (!text) return -53;
    if (owner->log_size) memcpy(text,owner->log,owner->log_size);
    memcpy(text+owner->log_size,view.data,(size_t)view.length);
    text[size]='\0';
    *result=(struct laxis_test_result){text,size,elapsed,(int)passed};
    return 0;
}

void laxis_native_test_result_dispose(struct laxis_test_result *result) {
    if (!result) return;
    free(result->text);
    *result=(struct laxis_test_result){0};
}

int64_t laxis_native_test_execute(laxis_test_install install,int64_t bridge_index,
        int64_t entry_index,struct laxis_test_result *result) {
    if (!result || result->text || !install || bridge_index<0 || entry_index<0 ||
        bridge_index==entry_index) return -3;
    *result=(struct laxis_test_result){0};
    struct laxis_test_owner *owner=calloc(1,sizeof *owner);
    if (!owner) return -53;
    struct laxis_timer_clock clock;
    int64_t status=laxis_timer_clock_init(&clock);
    if (status>=0) status=laxis_arena_init(owner->memory,sizeof owner->memory,TEST_SLOTS,TEST_TEXT);
    if (status>=0) status=laxis_environment_init(&owner->env,owner->memory,owner->frames,
        TEST_FRAMES,owner->rows,TEST_ROWS);
    if (status>=0) status=laxis_timer_session_attach(&owner->env,&owner->session,
        owner->timers,TEST_TIMERS,owner->events,TEST_EVENTS);
    if (status>=0) status=install(&owner->env);
    if (status>=0) {
        const int64_t bridge=laxis_native_function_new(&owner->env,bridge_index);
        const int64_t entry=laxis_native_function_new(&owner->env,entry_index);
        status=bridge<0 ? bridge : entry<0 ? entry : 0;
        if (status==0 && (laxis_native_callable_arity(&owner->env,bridge)!=1 ||
                laxis_native_callable_arity(&owner->env,entry)!=0)) status=-51;
        if (status==0) {
            struct laxis_test_owner *previous=active_test;
            active_test=owner;
            status=laxis_native_call(&owner->env,bridge,-1,&entry,1);
            active_test=previous;
        }
        if (status>=0) {
            const int64_t elapsed=laxis_timer_clock_elapsed(&clock);
            status=elapsed<0 ? elapsed : copy_result(owner,status,elapsed,result);
        }
    }
    free(owner->log);
    free(owner);
    return status;
}
