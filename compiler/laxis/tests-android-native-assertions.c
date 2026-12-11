#include "timer-session.h"
#include "native-callables.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int64_t laxis_aot_install_native_entries(struct laxis_environment*);
extern int64_t laxis_arena_init(void *,size_t,size_t,size_t);
extern int64_t laxis_arena_kind(void *,int64_t);
extern int64_t laxis_arena_car(void *,int64_t);
extern int64_t laxis_arena_cdr(void *,int64_t);
extern int64_t laxis_arena_scalar_payload(void *,int64_t);
struct text_view { const unsigned char *data; uint64_t length; };
extern struct text_view laxis_arena_text_view(void *,int64_t);
extern struct text_view laxis_arena_symbol_view(void *,int64_t);
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d\n",__LINE__); exit(1); } } while (0)
static _Alignas(8) unsigned char memory[32+2048*32+8192];

static int64_t take(int64_t *list) {
    CHECK(laxis_arena_kind(memory,*list)==2);
    const int64_t head=laxis_arena_car(memory,*list);
    *list=laxis_arena_cdr(memory,*list);
    return head;
}
static void expect_view(struct text_view v,const char *expected) {
    CHECK(v.data && v.length==strlen(expected) && !memcmp(v.data,expected,v.length));
}

int main(void) {
    struct laxis_environment env;
    struct laxis_scope_frame frames[8];
    struct laxis_scope_row rows[16];
    struct laxis_timer_session session;
    struct laxis_timer_entry timers[4];
    struct laxis_event_entry events[4];
    CHECK(laxis_arena_init(memory,sizeof memory,2048,8192)==0);
    CHECK(laxis_environment_init(&env,memory,frames,8,rows,16)==0);
    CHECK(laxis_aot_install_native_entries(&env)==0);
    CHECK(laxis_timer_session_attach(&env,&session,timers,4,events,4)==0);

    const int64_t pass=laxis_native_function_new(&env,1);
    const int64_t fail=laxis_native_function_new(&env,2);
    const int64_t mismatch=laxis_native_function_new(&env,3);
    CHECK(pass>0 && fail>0 && mismatch>0);
    const int64_t ok=laxis_native_call(&env,pass,-1,NULL,0);
    CHECK(ok>0 && laxis_arena_kind(memory,ok)==4 && laxis_arena_scalar_payload(memory,ok)==1);

    int64_t details=laxis_native_call(&env,fail,-1,NULL,0);
    expect_view(laxis_arena_symbol_view(memory,take(&details)),":assertion-error");
    expect_view(laxis_arena_text_view(memory,take(&details)),"assertion failed: expected (one . two), got (one . three)");
    int64_t args=take(&details);
    CHECK(details==0);
    expect_view(laxis_arena_symbol_view(memory,take(&args)),"expected");
    const int64_t expected=take(&args);
    expect_view(laxis_arena_symbol_view(memory,laxis_arena_cdr(memory,expected)),"two");
    expect_view(laxis_arena_symbol_view(memory,take(&args)),"actual");
    const int64_t actual=take(&args);
    expect_view(laxis_arena_symbol_view(memory,laxis_arena_cdr(memory,actual)),"three");
    CHECK(args==0);

    args=laxis_native_call(&env,mismatch,-1,NULL,0);
    expect_view(laxis_arena_symbol_view(memory,take(&args)),"expected");
    CHECK(laxis_arena_kind(memory,take(&args))==3);
    expect_view(laxis_arena_symbol_view(memory,take(&args)),"actual");
    CHECK(laxis_arena_kind(memory,take(&args))==9);
    CHECK(args==0);
    puts("PASS: compiled assertions preserve timer checks, pair equality, condition type, and exact operands");
    return 0;
}
