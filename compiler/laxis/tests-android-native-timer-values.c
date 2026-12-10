#include "timer-queue.h"
#include "native-callables.h"
#include <stdio.h>
#include <stdlib.h>

extern int64_t laxis_aot_install_native_entries(struct laxis_environment*);
extern int64_t laxis_arena_init(void *,size_t,size_t,size_t);
extern int64_t laxis_arena_scalar_payload(void *,int64_t);
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d\n",__LINE__); exit(1); } } while (0)
static _Alignas(8) uint64_t memory[(32+128*32)/8];
static struct laxis_environment env;
static struct laxis_scope_frame frames[8];
static struct laxis_scope_row rows[16];
int main(void) {
    CHECK(laxis_arena_init(memory,sizeof memory,128,0)==0);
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
}
