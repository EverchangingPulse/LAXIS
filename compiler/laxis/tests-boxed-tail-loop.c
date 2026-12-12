#include "native-callables.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <float.h>
#include <math.h>
extern int64_t laxis_aot_install_native_entries(struct laxis_environment*);
extern long laxis_arena_init(void *,size_t,size_t,size_t);
extern long laxis_arena_text(void *,const void *,size_t);
extern long laxis_arena_cons(void *,size_t,size_t);
extern long laxis_arena_scalar(void *,int64_t,int64_t);
extern long laxis_arena_scalar_payload(void *,int64_t);
extern long laxis_arena_car(void *,size_t);
extern long laxis_arena_cdr(void *,size_t);
struct bigint_view { const unsigned char *data; uint64_t length; };
extern struct bigint_view laxis_arena_bigint_view(void*,int64_t);
extern int64_t laxis_arena_kind(void*,int64_t);
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d\n",__LINE__); exit(1); } } while (0)
static _Alignas(8) unsigned char memory[32+4096*32+1024];
static struct laxis_environment env;
static struct laxis_scope_frame frames[8];
static struct laxis_scope_row rows[16];
static long pair(long head,long tail) {
    long v=laxis_arena_cons(memory,head,tail);
    CHECK(v>0);
    return v;
}
static long word(long value) {
    long v=laxis_arena_scalar(memory,3,value);
    CHECK(v>0);
    return v;
}
static int64_t real_bits(double value) {
    int64_t bits;
    memcpy(&bits,&value,sizeof bits);
    return bits;
}
static long real(double value) {
    long v=laxis_arena_scalar(memory,9,real_bits(value));
    CHECK(v>0);
    return v;
}
static long symbol(const char *text, int64_t len) {
    long v=laxis_environment_intern(&env,(const unsigned char *)text,len);
    CHECK(v>0);
    return v;
}
static long call(int n,const int64_t *args,int argc) {
    long fn=laxis_native_function_new(&env,n);
    CHECK(fn>0);
    return laxis_native_call(&env,fn,n,args,argc);
}
static void check_big(long handle,const unsigned char *expected,size_t size) {
    CHECK(handle>0 && laxis_arena_kind(memory,handle)==10);
    struct bigint_view v=laxis_arena_bigint_view(memory,handle);
    CHECK(v.data && v.length==size && memcmp(v.data,expected,size)==0);
}
static void bc_find_checks(long text) {
    CHECK(laxis_environment_begin(&env)==0);
    const long first=symbol("first",5), second=symbol("second",6), absent=symbol("absent",6);
    const long i64=symbol(":i64",4), boolean=symbol(":bool",5);
    CHECK(laxis_environment_commit(&env)==0);
    const long left=pair(first,pair(i64,0)), right=pair(second,pair(boolean,0));
    const long rows_value=pair(left,pair(right,0));
    long result=call(1,(int64_t[]){first,rows_value,word(0)},3);
    CHECK(result>0 && laxis_arena_car(memory,result)==i64);
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,result)))==0);
    result=call(1,(int64_t[]){second,rows_value,word(INT64_MAX)},3);
    CHECK(result>0 && laxis_arena_car(memory,result)==boolean);
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,result)))==INT64_MIN);
    CHECK(call(1,(int64_t[]){absent,rows_value,word(3)},3)==0);
    CHECK(call(1,(int64_t[]){second,0,word(3)},3)==0);
    const long bad_row=pair(first,pair(i64,text));
    CHECK(call(1,(int64_t[]){first,pair(bad_row,0),word(0)},3)==-57);

    long copy=laxis_arena_text(memory,"a",1);
    CHECK(copy>0 && copy!=text);
    CHECK(laxis_arena_scalar_payload(memory,call(2,(int64_t[]){copy,text},2))==1);
    CHECK(laxis_arena_scalar_payload(memory,call(2,(int64_t[]){left,pair(first,laxis_arena_cdr(memory,left))},2))==0);
    CHECK(laxis_arena_scalar_payload(memory,call(2,(int64_t[]){first,first},2))==1);
    CHECK(call(3,(int64_t[]){right,word(1)},2)==boolean);
    CHECK(call(3,(int64_t[]){right,word(2)},2)==-58);
    CHECK(call(3,(int64_t[]){right,word(-1)},2)==-58);
    CHECK(call(3,(int64_t[]){right,text},2)==-52);
    CHECK(call(3,(int64_t[]){bad_row,text},2)==-57);
    CHECK(call(4,(int64_t[]){text,word(1)},2)==-52);
    result=call(1,(int64_t[]){second,rows_value,real(1.5)},3);
    CHECK(result>0 && laxis_arena_car(memory,result)==boolean);
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,result)))==real_bits(2.5));
    result=call(4,(int64_t[]){word(9007199254740993L),real(-9007199254740992.0)},2);
    CHECK(result>0 && laxis_arena_scalar_payload(memory,result)==real_bits(1.0));
    result=call(4,(int64_t[]){real(-9007199254740992.0),word(9007199254740993L)},2);
    CHECK(result>0 && laxis_arena_scalar_payload(memory,result)==real_bits(1.0));
    CHECK(call(4,(int64_t[]){real(DBL_MAX),real(DBL_MAX)},2)==-59);
    CHECK(laxis_arena_scalar(memory,9,real_bits(INFINITY))<0);
    CHECK(laxis_arena_scalar(memory,9,real_bits(NAN))<0);
    CHECK(laxis_arena_scalar_payload(memory,call(2,(int64_t[]){word(1),real(1.0)},2))==0);
    CHECK(laxis_arena_scalar_payload(memory,call(2,(int64_t[]){real(-0.0),real(0.0)},2))==1);
    CHECK(laxis_arena_scalar_payload(memory,call(5,NULL,0))==real_bits(1.0000000000000002));
    CHECK(laxis_arena_scalar_payload(memory,call(6,NULL,0))==real_bits(-0.0));
    const long big=call(7,NULL,0), big_negative=call(8,NULL,0);
    check_big(big,(const unsigned char[]){0,0,0,0,0,0,0,0,1},9);
    check_big(big_negative,(const unsigned char[]){0,0,0,0,0,0,0,0,255},9);
    result=call(1,(int64_t[]){second,rows_value,big},3);
    CHECK(result>0 && laxis_arena_car(memory,result)==boolean);
    check_big(laxis_arena_car(memory,laxis_arena_cdr(memory,result)),
        (const unsigned char[]){1,0,0,0,0,0,0,0,1},9);
    check_big(call(4,(int64_t[]){big,big_negative},2),(const unsigned char[]){0},1);
    check_big(call(4,(int64_t[]){word(1),call(9,NULL,0)},2),(const unsigned char[]){128},1);
    check_big(call(4,(int64_t[]){call(10,NULL,0),word(1)},2),(const unsigned char[]){128,0},2);
    check_big(call(4,(int64_t[]){big,word(-1)},2),
        (const unsigned char[]){255,255,255,255,255,255,255,255,0},9);
    CHECK(laxis_arena_scalar_payload(memory,call(2,(int64_t[]){big,call(7,NULL,0)},2))==1);
    CHECK(laxis_arena_scalar_payload(memory,call(2,(int64_t[]){word(127),call(10,NULL,0)},2))==0);
    CHECK(call(4,(int64_t[]){big,real(1.0)},2)==-52);
    CHECK(call(3,(int64_t[]){right,big},2)==-52);


}
static void* run(void* unused) {
    (void)unused;
    CHECK(laxis_arena_init(memory,sizeof memory,4096,1024)==0);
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
    bc_find_checks(a);
    return NULL;
}
static void lexical_assignment_checks(void) {
    const int64_t first=word(17), second=word(42), args[]={first,second};
    const int64_t result=call(11,args,2);
    CHECK(result>0 && laxis_arena_car(memory,result)==second);
    const int64_t tail=laxis_arena_cdr(memory,result);
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,tail))==2);
    CHECK(laxis_arena_cdr(memory,tail)==0);
    CHECK(args[0]==first && args[1]==second);
    CHECK(call(12,args,2)==second);
    CHECK(call(13,args,1)==-52);
}
static void native_dictionary_checks(void) {
    long result=call(20,NULL,0);
    CHECK(result>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,result))==1);
    result=laxis_arena_cdr(memory,result);
    CHECK(result>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,result))==2);
    CHECK(laxis_arena_cdr(memory,result)==0);
    CHECK(call(21,NULL,0)==-52);
    CHECK(call(22,NULL,0)==0);
    puts("PASS: native dictionary preserves operand order, rejects duplicate keys, and supports empty tables");
}

static void native_error_checks(void) {
    long message=laxis_arena_text(memory,"failure",7);
    CHECK(message>0);
    CHECK(call(18,(int64_t[]){message},1)==message);
    CHECK(call(18,(int64_t[]){word(42)},1)==-52);
    CHECK(laxis_arena_scalar_payload(memory,call(19,NULL,0))==17);
    puts("PASS: native error raises text and preserves existing conditions");
}

static void inclusive_compare_checks(void) {
    CHECK(laxis_arena_scalar_payload(memory,call(16,(int64_t[]){word(INT64_MIN),word(INT64_MIN)},2))==1);
    CHECK(laxis_arena_scalar_payload(memory,call(17,(int64_t[]){word(INT64_MAX),word(INT64_MAX)},2))==1);
    const long large=word(9007199254740993L), rounded=real(9007199254740992.0);
    CHECK(laxis_arena_scalar_payload(memory,call(16,(int64_t[]){large,rounded},2))==1);
    CHECK(laxis_arena_scalar_payload(memory,call(17,(int64_t[]){large,rounded},2))==0);
    const long big=call(7,NULL,0);
    CHECK(laxis_arena_scalar_payload(memory,call(17,(int64_t[]){word(INT64_MAX),big},2))==1);
    CHECK(call(16,(int64_t[]){big,real(1.0)},2)==-52);
    CHECK(call(17,(int64_t[]){0,word(0)},2)==-52);
    puts("PASS: native inclusive comparison keeps exact ordering and type errors");
}
static void wide_boxed_checks(void) {
    CHECK(laxis_arena_scalar_payload(memory,call(14,(int64_t[]){word(0)},1))==0);
    CHECK(laxis_arena_scalar_payload(memory,call(14,(int64_t[]){word(94)},1))==94);
    CHECK(laxis_arena_scalar_payload(memory,call(14,(int64_t[]){word(96)},1))==-1);
    long result=call(15,NULL,0);
    for (long expected=1;expected<=180;++expected) {
        CHECK(result>0);
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,result))==expected);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    puts("PASS: wide ARM64 cond and list preserve branch and evaluation order");
}
int main(void) {
    pthread_attr_t attr;
    pthread_t t;
    CHECK(pthread_attr_init(&attr)==0);
    CHECK(pthread_attr_setstacksize(&attr,32768)==0);
    CHECK(pthread_create(&t,&attr,run,NULL)==0);
    CHECK(pthread_join(t,NULL)==0);
    lexical_assignment_checks();
    wide_boxed_checks();
    inclusive_compare_checks();
    native_error_checks();
    native_dictionary_checks();
    puts("PASS: 1801 swaps on 32 KiB stack, caller arguments unchanged; real bc-find and boxed primitives");
}
