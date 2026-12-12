/* Offline AAPCS64 checks. No C object from this test is shipped. */
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct View { const unsigned char *data; size_t size; };
long laxis_arena_init(void *,size_t,size_t,size_t);
long laxis_arena_text(void *,const void *,size_t);
struct View laxis_arena_text_view(void *,size_t);
long laxis_arena_cons(void *,size_t,size_t);
long laxis_arena_car(void *,size_t);
long laxis_arena_cdr(void *,size_t);
#define CHECK(condition) do { if (!(condition)) { fprintf(stderr,"case at line %d failed\n",__LINE__);return 1; } } while (0)
#ifndef LAXIS_TEST_HEAP_ROOTS
int main(void) {
    _Alignas(8) unsigned char memory[32+7*32+16], snapshot[sizeof memory];
    memset(memory,0x71,sizeof memory);
    memcpy(snapshot,memory,sizeof memory);
    CHECK(laxis_arena_init(memory,sizeof memory-1,7,16)==-1);
    CHECK(laxis_arena_init(memory+1,sizeof memory-1,7,0)==-1);
    CHECK(laxis_arena_init(memory,sizeof memory,4097,0)==-1);
    CHECK(laxis_arena_init(memory,sizeof memory,1,1048577)==-1);
    CHECK(memcmp(memory,snapshot,sizeof memory)==0);
    CHECK(laxis_arena_init(memory,sizeof memory,7,16)==0);
    CHECK(laxis_arena_car(memory,0)==0 && laxis_arena_cdr(memory,0)==0);
    CHECK(laxis_arena_text_view(memory,1).data==NULL);
    char original[]={'a',0,'b','\n'};
    CHECK(laxis_arena_text(memory,original,4)==1);
    original[0]='x';
    struct View first=laxis_arena_text_view(memory,1);
    CHECK(first.size==4 && memcmp(first.data,"a\0b\n",4)==0);
    CHECK(laxis_arena_text(memory,first.data,4)==2);
    CHECK(laxis_arena_text(memory,NULL,0)==3);
    CHECK(laxis_arena_text_view(memory,3).data!=NULL && laxis_arena_text_view(memory,3).size==0);
    CHECK(laxis_arena_cons(memory,2,0)==4);
    CHECK(laxis_arena_cons(memory,1,4)==5);
    CHECK(laxis_arena_car(memory,5)==1 && laxis_arena_cdr(memory,5)==4);
    CHECK(laxis_arena_car(memory,4)==2 && laxis_arena_cdr(memory,4)==0);
    CHECK(laxis_arena_car(memory,1)==-1 && laxis_arena_cdr(memory,SIZE_MAX)==-1);
    CHECK(laxis_arena_text_view(memory,5).data==NULL);
    memcpy(snapshot,memory,sizeof memory);
    CHECK(laxis_arena_cons(memory,6,0)==-1);
    CHECK(laxis_arena_text(memory,NULL,1)==-1);
    CHECK(laxis_arena_text(memory,"oversized",9)==-1);
    CHECK(laxis_arena_text(memory,(void *)(UINTPTR_MAX-2),4)==-1);
    CHECK(memcmp(memory,snapshot,sizeof memory)==0);
    CHECK(laxis_arena_text(memory,"12345678",8)==6);
    CHECK(laxis_arena_text(memory,"X",1)==-1);
    CHECK(laxis_arena_cons(memory,5,6)==7);  /* dotted pair */
    CHECK(laxis_arena_cdr(memory,7)==6);
    CHECK(laxis_arena_cons(memory,0,0)==-1);
    CHECK(laxis_arena_text_view(memory,6).size==8);
    CHECK(laxis_arena_init(memory,sizeof memory,7,16)==0);
    CHECK(laxis_arena_car(memory,7)==-1 && laxis_arena_text_view(memory,6).data==NULL);
    return 0;
}
#else
/* Test-only ABI oracle; assertions run against the real native LAXIS code. */
#include "runtime-bindings.h"
#include "timer-session.h"
#define CHECK_OFFSET(s,f,w) _Static_assert(offsetof(struct s,f)==8*(w), #f)
CHECK_OFFSET(laxis_environment,studio_watch_frame,2070);
CHECK_OFFSET(laxis_environment,native_trace_frame,2307);
CHECK_OFFSET(laxis_environment,native_handler_group,2308);
CHECK_OFFSET(laxis_timer_session,timers,1);
CHECK_OFFSET(laxis_timer_session,events,9);
CHECK_OFFSET(laxis_timer_session,functions,16);
_Static_assert(sizeof(struct laxis_timer_session)==25*8,"timer session");
CHECK_OFFSET(laxis_environment,frames,1); CHECK_OFFSET(laxis_environment,rows,2);
CHECK_OFFSET(laxis_environment,frame_capacity,3); CHECK_OFFSET(laxis_environment,row_capacity,4);
CHECK_OFFSET(laxis_environment,frames_used,5); CHECK_OFFSET(laxis_environment,rows_used,6);
CHECK_OFFSET(laxis_environment,committed_frames,7); CHECK_OFFSET(laxis_environment,committed_rows,8);
CHECK_OFFSET(laxis_environment,open,9); CHECK_OFFSET(laxis_environment,timer_session,14);
CHECK_OFFSET(laxis_timer_queue,ticking,5); CHECK_OFFSET(laxis_timer_queue,used,6);
CHECK_OFFSET(laxis_timer_queue,environment,7);
CHECK_OFFSET(laxis_event_registry,used,2); CHECK_OFFSET(laxis_event_registry,depth,4);
CHECK_OFFSET(laxis_event_registry,environment,5);
CHECK_OFFSET(laxis_timer_entry,function,5); CHECK_OFFSET(laxis_event_entry,function,4);
_Static_assert(sizeof(struct laxis_environment)==2310*8,"env");
_Static_assert(sizeof(struct laxis_timer_entry)==48 && sizeof(struct laxis_event_entry)==40,"rows");
extern int64_t laxis_reader_native_heap_capture_partial_roots(void*,int64_t,int64_t*,int64_t);
extern int64_t laxis_arena_symbol_allocate(void*,const unsigned char*,int64_t);
extern int64_t laxis_native_closure_slot_new(void*,int64_t,int64_t);
extern int64_t laxis_reader_heap_roots_fixture(int64_t*,int64_t,int64_t);
#define words(a) (sizeof(a)/sizeof((a)[0]))
static int64_t arena[4+128*4+32], out[129];
static struct laxis_environment env;
static struct laxis_scope_frame frames[4];
static struct laxis_scope_row rows[8];
static struct laxis_timer_entry timers[4];
static struct laxis_event_entry events[4];
static struct laxis_timer_session session;
#define snapshot() laxis_reader_native_heap_capture_partial_roots(&env,words(arena),out,words(out))
int main(void) {
    CHECK(!laxis_arena_init(arena,sizeof arena,128,256));
    int64_t name=laxis_arena_symbol_allocate(arena,(const unsigned char*)"name",4);
    int64_t topic=laxis_arena_symbol_allocate(arena,(const unsigned char*)"topic",5);
    int64_t value=laxis_arena_cons(arena,0,0);
    int64_t garbage=laxis_arena_cons(arena,0,0);
    int64_t tc=laxis_native_closure_slot_new(arena,65536,0);
    int64_t ec=laxis_native_closure_slot_new(arena,65536,0);
    int64_t removed=laxis_native_closure_slot_new(arena,65536,0);
    rows[0]=(struct laxis_scope_row){0,name,0,-1};
    rows[1]=(struct laxis_scope_row){1,name,value,-1};
    rows[2]=(struct laxis_scope_row){0,name,value,0};
    frames[0]=(struct laxis_scope_frame){-1,2};
    frames[1]=(struct laxis_scope_frame){0,1};
    env=(struct laxis_environment){.arena=arena,.frames=frames,.rows=rows,.frame_capacity=4,.row_capacity=8,
        .frames_used=2,.committed_frames=2,.rows_used=3,.committed_rows=3,.timer_session=&session};
    session.timers=(struct laxis_timer_queue){.entries=timers,.capacity=4,.used=2,.environment=&env};
    session.events=(struct laxis_event_registry){.entries=events,.capacity=4,.used=1,.environment=&env};
    timers[1]=(struct laxis_timer_entry){.id=2,.function=tc};
    timers[2]=(struct laxis_timer_entry){.id=3,.function=removed}; /* excluded tail */
    events[0]=(struct laxis_event_entry){.id=2,.name=topic,.function=ec};
    events[1]=(struct laxis_event_entry){.id=3,.name=topic,.function=removed};
    env.boxed_unit=garbage; // Demonstrate explicitly partial output, not collectible.
    struct laxis_environment oldenv=env;
    struct laxis_timer_session oldsession=session;
    int64_t oldarena[words(arena)]; memcpy(oldarena,arena,sizeof arena);
    CHECK(snapshot()==8);
    CHECK(laxis_reader_heap_roots_fixture(out,8,1)==1);
    CHECK(!memcmp(&env,&oldenv,sizeof env) && !memcmp(&session,&oldsession,sizeof session));
    CHECK(!memcmp(arena,oldarena,sizeof arena));
    env.open=1; CHECK(snapshot()==-50); env.open=0;
    env.rows_used++; CHECK(snapshot()==-50); env.rows_used--;
    env.studio_watch_frame_class=tc; CHECK(snapshot()==-50); env.studio_watch_frame_class=0;
    session.events.depth=1; CHECK(snapshot()==-50); session.events.depth=0;
    session.timers.ticking=1; CHECK(snapshot()==-50); session.timers.ticking=0;
    session.events.environment=NULL; CHECK(snapshot()==-50); session.events.environment=&env;
    events[0].context=&env; CHECK(snapshot()==-52); events[0].context=NULL;
    events[0].name=value; CHECK(snapshot()==-52); events[0].name=topic;
    timers[1].function=999; CHECK(snapshot()==-52); timers[1].function=tc;
    rows[2].previous=INT64_MAX; CHECK(snapshot()==-52); rows[2].previous=0;
    frames[0].head=INT64_MAX; CHECK(snapshot()==-52); frames[0].head=2;
    CHECK(laxis_reader_native_heap_capture_partial_roots(&env,words(arena),(int64_t*)timers,12)==-53);
    CHECK(timers[1].id==2 && timers[1].function==tc);
    CHECK(laxis_reader_native_heap_capture_partial_roots(&env,words(arena),(int64_t*)rows,12)==-53);
    CHECK(rows[2].name==name);
    timers[1]=(struct laxis_timer_entry){0};
    session.events.used=0;
    CHECK(snapshot()==8 && laxis_reader_heap_roots_fixture(out,8,0)==1);
    puts("PASS heap partial roots: actual LP64 owner layouts and slots, bindings, timer/event removal, active/foreign state rejection, aliases and owner unchanged");
}
#endif
