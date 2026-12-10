#include "native-callables.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
extern int64_t laxis_aot_install_native_entries(struct laxis_environment*);
extern long laxis_arena_init(void *,size_t,size_t,size_t);
extern long laxis_arena_text(void *,const void *,size_t);
extern long laxis_arena_cons(void *,size_t,size_t);
extern long laxis_arena_car(void *,size_t);
extern long laxis_arena_cdr(void *,size_t);
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d\n",__LINE__); exit(1); } } while (0)
static _Alignas(8) unsigned char memory[32+4096*32+16];
static struct laxis_environment env;
static struct laxis_scope_frame frames[8];
static struct laxis_scope_row rows[16];
static void* run(void* unused) {
    (void)unused;
    CHECK(laxis_arena_init(memory,sizeof memory,4096,16)==0);
    CHECK(laxis_environment_init(&env,memory,frames,8,rows,16)==0);
    CHECK(laxis_aot_install_native_entries(&env)==0);
    const long a=laxis_arena_text(memory,"a",1), b=laxis_arena_text(memory,"b",1);
    long xs=0;
    for (int i=0;i<1801;i++) { xs=laxis_arena_cons(memory,a,xs); CHECK(xs>0); }
    const long fn=laxis_native_function_new(&env,0);
    CHECK(fn>0);
    int64_t args[]={xs,a,b};
    long result=laxis_native_call(&env,fn,0,args,3);
    CHECK(result>0 && laxis_arena_car(memory,result)==b);
    CHECK(laxis_arena_car(memory,laxis_arena_cdr(memory,result))==a);
    CHECK(args[0]==xs && args[1]==a && args[2]==b);
    CHECK(laxis_native_call(&env,fn,0,args,2)==-51);
    return NULL;
}
int main(void) {
    pthread_attr_t attr;
    pthread_t t;
    CHECK(pthread_attr_init(&attr)==0);
    CHECK(pthread_attr_setstacksize(&attr,32768)==0);
    CHECK(pthread_create(&t,&attr,run,NULL)==0);
    CHECK(pthread_join(t,NULL)==0);
    puts("PASS: 1801 swaps on 32 KiB stack, caller arguments unchanged");
}
