#include "runtime-bindings.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int64_t laxis_native_app_dispatch(struct laxis_environment*,const int64_t*);
extern int64_t laxis_arena_init(void*,size_t,size_t,size_t);
extern int64_t laxis_arena_text(void*,const void*,size_t);
extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_arena_scalar_payload(void*,int64_t);
extern int64_t laxis_arena_car(void*,int64_t);
extern int64_t laxis_arena_cdr(void*,int64_t);
struct text_view { const unsigned char *data; uint64_t length; };
extern struct text_view laxis_arena_text_view(void*,int64_t);

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"Standalone entry check failed at %d: %s\n",__LINE__,#x); exit(1); } } while (0)
static _Alignas(8) unsigned char memory[32+4096*32+65536];
static struct laxis_environment env;
static struct laxis_scope_frame frames[16];
static struct laxis_scope_row rows[32];

static void expect_text(int64_t value,const char *expected) {
    const struct text_view text=laxis_arena_text_view(memory,value);
    CHECK(text.data && text.length==strlen(expected) && !memcmp(text.data,expected,text.length));
}
static int64_t take_state(int64_t result,int expected,const char *label) {
    CHECK(result>0 && laxis_arena_kind(memory,result)==2);
    const int64_t state=laxis_arena_car(memory,result), rest=laxis_arena_cdr(memory,result);
    CHECK(laxis_arena_kind(memory,state)==3 && laxis_arena_scalar_payload(memory,state)==expected);
    CHECK(laxis_arena_kind(memory,rest)==2 && laxis_arena_cdr(memory,rest)==0);
    const int64_t node=laxis_arena_car(memory,rest), tail=laxis_arena_cdr(memory,node);
    expect_text(laxis_arena_car(memory,node),"label");
    expect_text(laxis_arena_car(memory,tail),label);
    CHECK(laxis_arena_cdr(memory,tail)==0);
    return state;
}
int main(void) {
    CHECK(laxis_arena_init(memory,sizeof memory,4096,65536)==0);
    CHECK(laxis_environment_init(&env,memory,frames,16,rows,32)==0);
    const int64_t init=laxis_arena_text(memory,"init",4), inc=laxis_arena_text(memory,"increment",9);
    const int64_t blank=laxis_arena_text(memory,"",0);
    CHECK(init>0 && inc>0 && blank>0);
    const int64_t initial=take_state(laxis_native_app_dispatch(&env,(const int64_t[]){init,blank,0}),0,"Count: 0");
    const int64_t updated=take_state(laxis_native_app_dispatch(&env,(const int64_t[]){inc,blank,initial}),1,"Count: 1");
    take_state(laxis_native_app_dispatch(&env,(const int64_t[]){inc,blank,updated}),2,"Count: 2");
    puts("PASS: standalone dispatch executes cross-file ARM64 helpers and returns state plus a model");
    return 0;
}
