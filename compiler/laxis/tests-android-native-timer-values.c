#include "timer-queue.h"
#include "event-registry.h"
#include "native-callables.h"
#include <stdio.h>
#include <stdlib.h>

extern int64_t laxis_aot_install_native_entries(struct laxis_environment*);
extern int64_t laxis_arena_init(void *,size_t,size_t,size_t);
extern int64_t laxis_arena_scalar_payload(void *,int64_t);
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d\n",__LINE__); exit(1); } } while (0)
static _Alignas(8) uint64_t memory[(32+128*32+256)/8];
static struct laxis_environment env;
static struct laxis_scope_frame frames[8];
static struct laxis_scope_row rows[16];
struct event_fixture {
    struct laxis_event_registry *events;
    int64_t name, identity, remove, seen[4], used;
};
static int64_t event_sink(void *ctx,int64_t value) {
    struct event_fixture *f=ctx;
    CHECK(f->used<4);
    f->seen[f->used++]=value;
    if (f->remove) {
        CHECK(laxis_event_off(f->events,f->remove)==1);
        CHECK(laxis_event_on_value(f->events,f->name,f->identity)>f->remove);
        f->remove=0;
    }
    return 0;
}
static void check_events(int64_t identity,int64_t failing,int64_t binary) {
    struct laxis_event_registry events;
    struct laxis_event_entry entries[4];
    CHECK(laxis_environment_begin(&env)==0);
    const int64_t topic=laxis_environment_intern(&env,(const unsigned char*)"tick",4);
    const int64_t other=laxis_environment_intern(&env,(const unsigned char*)"other",5);
    CHECK(topic>0 && other>0 && topic!=other);
    CHECK(laxis_environment_commit(&env)==0);
    CHECK(laxis_event_init_for_environment(&events,entries,4,&env)==0);
    CHECK(laxis_event_on_value(&events,identity,identity)==-3);
    CHECK(laxis_event_on_value(&events,topic,0)==-50);
    CHECK(laxis_event_on_value(&events,topic,binary)==-51);
    CHECK(laxis_event_on_value(&events,topic,identity)==1);
    CHECK(laxis_event_on_value(&events,topic,failing)==2);
    CHECK(laxis_event_on_value(&events,other,failing)==3);
    struct event_fixture f={.events=&events,.name=topic,.identity=identity,.remove=2};
    CHECK(laxis_event_emit(&events,topic,9999,event_sink,&f)==-3 && f.used==0);
    CHECK(laxis_environment_begin(&env)==0);
    CHECK(laxis_event_off(&events,2)==-3);
    CHECK(laxis_event_on_value(&events,topic,identity)==-3);
    CHECK(laxis_event_emit(&events,topic,other,event_sink,&f)==-3);
    CHECK(laxis_environment_rollback(&env)==0);
    // Removal skips the pending failing callback. New subscriptions wait for the next emit.
    CHECK(laxis_event_emit(&events,topic,other,event_sink,&f)==1 && f.used==1 && f.seen[0]==other);
    CHECK(laxis_event_emit(&events,topic,0,event_sink,&f)==2 && f.used==3 && f.seen[1]==0 && f.seen[2]==0);
    CHECK(laxis_event_emit(&events,other,topic,event_sink,&f)==-52 && f.used==3 && events.depth==0);
    CHECK(laxis_event_off(&events,3)==1);
    CHECK(laxis_event_emit(&events,other,topic,event_sink,&f)==0);
    puts("PASS: native events use compiled LAXIS, preserve results, and honor subscription mutations");
}
int main(void) {
    CHECK(laxis_arena_init(memory,sizeof memory,128,256)==0);
    CHECK(laxis_environment_init(&env,memory,frames,8,rows,16)==0);
    CHECK(laxis_aot_install_native_entries(&env)==0);
    const int64_t identity=laxis_native_function_new(&env,0);
    const int64_t failing=laxis_native_function_new(&env,1);
    const int64_t binary=laxis_native_function_new(&env,2);
    CHECK(identity>0 && failing>0 && binary>0);

    struct laxis_timer_queue q;
    struct laxis_timer_entry storage[4];
    CHECK(laxis_timer_queue_init(&q,storage,4,NULL)==0);
    CHECK(laxis_timer_schedule_value(&q,1,0,identity)==-3);
    CHECK(laxis_timer_queue_init_for_environment(&q,storage,4,NULL,&env)==0);
    CHECK(laxis_timer_schedule_value(&q,1,0,0)==-50);
    CHECK(laxis_timer_schedule_value(&q,1,0,binary)==-51);
    CHECK(laxis_timer_schedule_value(&q,0,0,identity)==-2);
    CHECK(laxis_environment_begin(&env)==0);
    CHECK(laxis_timer_schedule_value(&q,1,0,identity)==-3);
    CHECK(laxis_timer_advance(&q,1,0)==-3);
    CHECK(laxis_environment_rollback(&env)==0);
    CHECK(laxis_timer_clock_value(&q)==0);

    CHECK(laxis_timer_schedule_value(&q,10,0,identity)==1);
    CHECK(laxis_timer_schedule_value(&q,10,0,failing)==2);
    CHECK(laxis_timer_advance(&q,20,0)==-52);
    CHECK(laxis_timer_clock_value(&q)==10);
    CHECK(laxis_arena_scalar_payload(memory,(int64_t)memory[0]-1)==10);
    CHECK(laxis_arena_scalar_payload(memory,(int64_t)memory[0])==10);
    CHECK(laxis_timer_cancel(&q,1)==0 && laxis_timer_cancel(&q,2)==0);
    const int64_t periodic=laxis_timer_schedule_value(&q,5,1,identity);
    CHECK(periodic==3);
    CHECK(laxis_timer_advance(&q,11,0)==2 && laxis_timer_clock_value(&q)==21);
    CHECK(laxis_arena_scalar_payload(memory,(int64_t)memory[0])==20);
    CHECK(laxis_timer_cancel(&q,periodic)==1);
    CHECK(laxis_timer_advance(&q,77,0)==0 && laxis_timer_clock_value(&q)==98);
    puts("PASS: native timer delivers due times, propagates errors, and cancels periodic callbacks");
    check_events(identity,failing,binary);
}
