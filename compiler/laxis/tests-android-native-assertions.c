#include "timer-session.h"
#include "native-test-session.h"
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

static void check_isolated_runner(void) {
    struct laxis_test_result result={0};
    for (int i=0;i<2;++i) {
        CHECK(laxis_native_test_execute(laxis_aot_install_native_entries,5,2,&result)==0);
        CHECK(result.passed && result.elapsed_ms>=0 && result.length==10 && !strcmp(result.text,"ready\ntrue"));
        CHECK(laxis_native_test_execute(laxis_aot_install_native_entries,5,2,&result)==-3);
        laxis_native_test_result_dispose(&result);
    }
    CHECK(laxis_native_test_execute(laxis_aot_install_native_entries,5,6,&result)==0);
    CHECK(!result.passed && !strcmp(result.text,"7\nError: assertion failed: expected 7, got 11"));
    laxis_native_test_result_dispose(&result);
    CHECK(laxis_native_test_execute(laxis_aot_install_native_entries,5,0,&result)==-51);
    CHECK(!result.text && result.length==0);
    puts("PASS: native test runner isolates clock and callbacks and reports passing and failed entries");
}

int main(void) {
    check_isolated_runner();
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

    const int64_t fail=laxis_native_function_new(&env,3);
    const int64_t mismatch=laxis_native_function_new(&env,4);
    CHECK(fail>0 && mismatch>0);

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
