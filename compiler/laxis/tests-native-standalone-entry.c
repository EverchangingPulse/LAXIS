#include "runtime-bindings.h"
#include "standalone-app-launch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef LAXIS_STANDALONE_FAKE_JNI
#include <jni.h>
#endif

#ifdef LAXIS_STANDALONE_TEXT_VIEW_TEST
extern int64_t laxis_arena_init(void*,size_t,size_t,size_t);
extern int64_t laxis_arena_scalar(void*,int64_t,int64_t);
extern int64_t laxis_arena_cons(void*,int64_t,int64_t);
extern int64_t laxis_arena_text(void*,const void*,size_t);
extern int64_t laxis_arena_linked_text(void*,const void*,size_t);
extern int64_t laxis_arena_symbol_allocate(void*,const void*,size_t);
extern int64_t laxis_arena_generated_symbol(void*,const void*,size_t);
extern int64_t laxis_reader_json_text_view_selftest(const void*,int64_t,int64_t,int64_t,
    int64_t,int64_t,int64_t,int64_t);

int main(void) {
    _Alignas(8) unsigned char memory[32+24*32+256];
    const unsigned char bytes[]={0,195,169,255};
    if (laxis_arena_init(memory,sizeof memory,24,256)!=0) return 1;
    const int64_t empty=laxis_arena_text(memory,NULL,0);
    const int64_t text=laxis_arena_text(memory,bytes,sizeof bytes);
    const int64_t linked=laxis_arena_linked_text(memory,bytes,sizeof bytes);
    const int64_t symbol=laxis_arena_symbol_allocate(memory,bytes,sizeof bytes);
    const int64_t generated=laxis_arena_generated_symbol(memory,bytes,sizeof bytes);
    const int64_t word=laxis_arena_scalar(memory,3,7);
    const int64_t pair=laxis_arena_cons(memory,text,word);
    if (empty<=0 || text<=0 || linked<=0 || symbol<=0 || generated<=0 || word<=0 || pair<=0 ||
            laxis_reader_json_text_view_selftest(memory,empty,text,linked,symbol,generated,word,pair)!=1)
        return 1;
    puts("PASS: LAXIS standalone JSON views preserve raw byte, linked text, symbol and invalid-handle semantics");
    return 0;
}
#else
extern int64_t laxis_native_app_dispatch(struct laxis_environment*,const int64_t*);
extern int64_t laxis_arena_init(void*,size_t,size_t,size_t);
extern int64_t laxis_arena_text(void*,const void*,size_t);
extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_arena_cons(void*,int64_t,int64_t);
extern int64_t laxis_arena_scalar_payload(void*,int64_t);
extern int64_t laxis_arena_car(void*,int64_t);
extern int64_t laxis_arena_cdr(void*,int64_t);
struct text_view { const unsigned char *data; uint64_t length; };
extern struct text_view laxis_arena_text_view(void*,int64_t);

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"Standalone entry check failed at %d: %s\n",__LINE__,#x); exit(1); } } while (0)
static struct laxis_app_bytes slice(const char *text) {
    return (struct laxis_app_bytes){(const unsigned char*)text,strlen(text)};
}

#ifndef LAXIS_STANDALONE_SESSION_OWNER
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
static int64_t cons(int64_t head,int64_t tail) {
    const int64_t result=laxis_arena_cons(memory,head,tail);
    CHECK(result>0);
    return result;
}
static int64_t text(const char *data,size_t length) {
    const int64_t result=laxis_arena_text(memory,data,length);
    CHECK(result>0);
    return result;
}
static void expect_reply(struct laxis_app_wire *out,int64_t result,const char *expected) {
    CHECK(laxis_native_app_reply(memory,result,out)==0);
    CHECK(out->used==strlen(expected) && !memcmp(out->data,expected,out->used));
}
#ifdef LAXIS_STANDALONE_ALLOC_TEST
/* Test-only linker interception; the installed runtime calls libc directly. */
extern void *__real_malloc(size_t);
extern void __real_free(void*);
static unsigned scratch_allocations,scratch_releases;
static int force_scratch_failure,observe_scratch;
static void *live_scratch;

void *__wrap_malloc(size_t size) {
    if (observe_scratch && size==327680) {
        ++scratch_allocations;
        if (force_scratch_failure) return NULL;
        CHECK(!live_scratch);
        live_scratch=__real_malloc(size);
        return live_scratch;
    }
    return __real_malloc(size);
}
void __wrap_free(void *pointer) {
    if (observe_scratch && pointer && pointer==live_scratch) {
        ++scratch_releases;
        live_scratch=NULL;
    }
    __real_free(pointer);
}
typedef int64_t (*reply_entry)(const void*,int64_t,struct laxis_app_wire*);
static void reply_allocation_checks(reply_entry reply_entry_point,int64_t result) {
    unsigned char storage[256];
    struct laxis_app_wire out={storage,sizeof storage,99};
    scratch_allocations=0;
    scratch_releases=0;
    observe_scratch=1;
    CHECK(reply_entry_point(memory,result,NULL)==-3);
    CHECK(reply_entry_point(NULL,result,&out)==-3 && out.used==0);
    out=(struct laxis_app_wire){NULL,sizeof storage,99};
    CHECK(reply_entry_point(memory,result,&out)==-3 && out.used==0);
    out=(struct laxis_app_wire){storage,0,99};
    CHECK(reply_entry_point(memory,result,&out)==-3 && out.used==0);
    out=(struct laxis_app_wire){storage,524289,99};
    CHECK(reply_entry_point(memory,result,&out)==-3 && out.used==0);
    out=(struct laxis_app_wire){storage,UINT64_MAX,99};
    CHECK(reply_entry_point(memory,result,&out)==-3 && out.used==0);
    CHECK(scratch_allocations==0 && scratch_releases==0);
    force_scratch_failure=1;
    out=(struct laxis_app_wire){storage,sizeof storage,99};
    memset(storage,0xA5,sizeof storage);
    CHECK(reply_entry_point(memory,result,&out)==-53 && out.used==0);
    CHECK(scratch_allocations==1 && scratch_releases==0 && !live_scratch);
    for (size_t i=0;i<sizeof storage;++i) CHECK(storage[i]==0xA5);
    force_scratch_failure=0;
    out.used=99;
    CHECK(reply_entry_point(memory,0,&out)==-1 && out.used==0);
    CHECK(scratch_allocations==2 && scratch_releases==1 && !live_scratch);
    out=(struct laxis_app_wire){storage,12,99};
    CHECK(reply_entry_point(memory,result,&out)==-1 && out.used==0 && storage[0]=='[');
    CHECK(scratch_allocations==3 && scratch_releases==2 && !live_scratch);
    out=(struct laxis_app_wire){storage,524288,99};
    CHECK(reply_entry_point(memory,result,&out)==0);
    const char expected[]="[true,[\"label\",\"Count: 2\"],\"2\"]";
    CHECK(scratch_allocations==4 && scratch_releases==3 && !live_scratch);
    CHECK(out.used==sizeof expected-1 && !memcmp(out.data,expected,out.used));
    observe_scratch=0;
}
#endif
static void reply_checks(int64_t result) {
    unsigned char bytes[256];
    struct laxis_app_wire out={bytes,sizeof bytes,0};
    expect_reply(&out,result,"[true,[\"label\",\"Count: 2\"],\"2\"]");
    const int64_t node=laxis_arena_car(memory,laxis_arena_cdr(memory,result));
    const int64_t state=cons(text("café\n",6),0);
    expect_reply(&out,cons(state,cons(node,0)),
        "[true,[\"label\",\"Count: 2\"],\"(\\\"café\\\\n\\\")\"]");
    const int64_t column=cons(text("column",6),cons(cons(node,0),0));
    expect_reply(&out,cons(0,cons(column,0)),
        "[true,[\"column\",[[\"label\",\"Count: 2\"]]],\"()\"]");
    const int64_t bad=text("\xc0\x80",2);
    const int64_t invalid_label=cons(text("label",5),cons(bad,0));
    CHECK(laxis_native_app_reply(memory,cons(0,cons(invalid_label,0)),&out)<0 && out.used==0);
    const int64_t invalid_state=cons(0,text("not a list",10));
    CHECK(laxis_native_app_reply(memory,cons(invalid_state,cons(node,0)),&out)<0 && out.used==0);
    const int64_t bad_button=cons(text("button",6),cons(text("Start",5),
        cons(text("init",4),cons(text("",0),0))));
    CHECK(laxis_native_app_reply(memory,cons(0,cons(bad_button,0)),&out)<0 && out.used==0);
    out.capacity=12;
    CHECK(laxis_native_app_reply(memory,result,&out)<0 && out.used==0);
    puts("PASS: standalone wire reply preserves canonical state and rejects malformed models");
}


static void launch_checks(void) {
    unsigned char bytes[256];
    struct laxis_app_wire out={bytes,sizeof bytes,0};
    const char *input[]={"", "0", "1", "(-9223372036854775808 true ())"};
    const char *event[]={"init", "increment", "increment", "echo"};
    const char *reply[]={"[true,[\"label\",\"Count: 0\"],\"0\"]","[true,[\"label\",\"Count: 1\"],\"1\"]",
        "[true,[\"label\",\"Count: 2\"],\"2\"]","[true,[\"label\",\"Echo\"],\"(-9223372036854775808 true ())\"]"};
    for (size_t i=0;i<sizeof input/sizeof *input;i++) {
        const int64_t status=laxis_native_app_render(slice(event[i]),slice(""),slice(input[i]),&out);
        if (status) fprintf(stderr,"Standalone launch test %zu returned %lld\n",i,(long long)status);
        CHECK(status==0);
        CHECK(out.used==strlen(reply[i]) && !memcmp(out.data,reply[i],out.used));
    }
    const char *bad[]={"-0", "00", "9223372036854775808", "-9223372036854775809", "(1  2)",
        "(nil)", "nil", "#@eval", "(1 . 2)", "1 2", "(true", "\"\\x\"", "\"\xc0\x80\""};
    for (size_t i=0;i<sizeof bad/sizeof *bad;i++) {
        CHECK(laxis_native_app_render(slice("echo"),slice(""),slice(bad[i]),&out)<0 && out.used==0);
    }
    CHECK(laxis_native_app_render(slice("init"),slice("nonempty"),slice(""),&out)<0 && out.used==0);
    CHECK(laxis_native_app_render(slice("Invalid"),slice(""),slice(""),&out)<0 && out.used==0);
    unsigned char *large=malloc(65536), *reply_data=malloc(65536);
    CHECK(large && reply_data);
    const char item[]="16777219";
    size_t written=0;
    large[written++]='(';
    for (size_t i=0;i<4095;i++) {
        if (i) large[written++]=' ';
        memcpy(large+written,item,sizeof item-1);
        written+=sizeof item-1;
    }
    large[written++]=')';
    struct laxis_app_wire large_reply={reply_data,65536,0};
    CHECK(laxis_native_app_render(slice("echo"),slice(""),
        (struct laxis_app_bytes){large,written},&large_reply)==0);
    const char prefix[]="[true,[\"label\",\"Echo\"],\"";
    CHECK(large_reply.used==sizeof prefix-1+written+2);
    CHECK(!memcmp(reply_data,prefix,sizeof prefix-1));
    CHECK(!memcmp(reply_data+sizeof prefix-1,large,written));
    free(reply_data);
    free(large);
    puts("PASS: standalone launcher restores canonical data into a fresh native runtime on each request");
}

int main(void) {
    CHECK(laxis_arena_init(memory,sizeof memory,4096,65536)==0);
    CHECK(laxis_environment_init(&env,memory,frames,16,rows,32)==0);
    const int64_t init=laxis_arena_text(memory,"init",4), inc=laxis_arena_text(memory,"increment",9);
    const int64_t blank=laxis_arena_text(memory,"",0);
    CHECK(init>0 && inc>0 && blank>0);
    const int64_t initial=take_state(laxis_native_app_dispatch(&env,(const int64_t[]){init,blank,0}),0,"Count: 0");
    const int64_t updated=take_state(laxis_native_app_dispatch(&env,(const int64_t[]){inc,blank,initial}),1,"Count: 1");
    const int64_t last=laxis_native_app_dispatch(&env,(const int64_t[]){inc,blank,updated});
    take_state(last,2,"Count: 2");
    reply_checks(last);
#ifdef LAXIS_STANDALONE_ALLOC_TEST
    reply_allocation_checks(laxis_native_app_reply,last);
    puts("PASS: standalone reply preserves invalid/malloc/truncated statuses and releases one bounded scratch allocation");
#endif
    launch_checks();
    puts("PASS: standalone dispatch executes cross-file ARM64 helpers and returns state plus a model");
    return 0;
}
#else

static void expect_session(struct laxis_app_owner *owner,const char *event,
        const char *argument,const char *state,const char *expected) {
    unsigned char storage[256];
    struct laxis_app_wire out={storage,sizeof storage,0};
    const int64_t status=laxis_native_app_owner_render(owner,slice(event),slice(argument),slice(state),&out);
    if (status) fprintf(stderr,"Standalone owned %s: %lld\n",event,(long long)status);
    CHECK(status==0);
    if (out.used!=strlen(expected) || memcmp(out.data,expected,out.used))
        fprintf(stderr,"Unexpected %s reply: %.*s\n",event,(int)out.used,out.data);
    CHECK(out.used==strlen(expected) && !memcmp(out.data,expected,out.used));
}

#ifdef LAXIS_STANDALONE_FAKE_JNI
extern jlong Java_org_nativelisp_app_LaxisAppActivity_nativeCreateLinkedSession(JNIEnv*,jclass);
extern jboolean Java_org_nativelisp_app_LaxisAppActivity_nativeCloseLinkedSession(JNIEnv*,jclass,jlong);
extern jbyteArray Java_org_nativelisp_app_LaxisAppActivity_nativeRenderLinkedSession(
    JNIEnv*,jclass,jlong,jbyteArray,jbyteArray,jbyteArray);
#define jni_create Java_org_nativelisp_app_LaxisAppActivity_nativeCreateLinkedSession
#define jni_close Java_org_nativelisp_app_LaxisAppActivity_nativeCloseLinkedSession
#define jni_render Java_org_nativelisp_app_LaxisAppActivity_nativeRenderLinkedSession

struct fake_bytes { jsize length; jbyte bytes[512]; };
static int fake_exception, retire_on_copy;
static jlong retiring_token;
static void check_jni_reply(jbyteArray result,const char *expected) {
    CHECK(result);
    struct fake_bytes *array=(void*)result;
    CHECK(array->length==(jsize)strlen(expected));
    CHECK(!memcmp(array->bytes,expected,(size_t)array->length));
    free(array);
}
static jboolean fake_exception_check(JNIEnv *env) {
    (void)env;
    return fake_exception ? JNI_TRUE : JNI_FALSE;
}
static jsize fake_length(JNIEnv *env,jarray value) {
    (void)env;
    return ((struct fake_bytes*)(void*)value)->length;
}
static jbyteArray fake_new(JNIEnv *env,jsize length) {
    (void)env;
    struct fake_bytes *array=calloc(1,sizeof *array);
    CHECK(array && length>=0 && length<=(jsize)sizeof array->bytes);
    array->length=length;
    return (jbyteArray)(void*)array;
}
static void fake_set(JNIEnv *env,jbyteArray value,jsize start,jsize length,const jbyte *source) {
    (void)env;
    struct fake_bytes *array=(void*)value;
    CHECK(start==0 && length==array->length);
    memcpy(array->bytes,source,(size_t)length);
}
static void fake_release(JNIEnv *env,jobject value) {
    (void)env;
    free((void*)value);
}
static void fake_get(JNIEnv *env,jbyteArray value,jsize start,jsize length,jbyte *destination) {
    struct fake_bytes *array=(void*)value;
    CHECK(start==0 && length==array->length);
    if (retire_on_copy) {
        retire_on_copy=0;
        check_jni_reply(jni_render(env,NULL,retiring_token,NULL,NULL,NULL),
            "[false,\"Standalone session is unavailable.\"]");
        CHECK(jni_close(env,NULL,retiring_token)==JNI_TRUE);
        CHECK(jni_close(env,NULL,retiring_token)==JNI_FALSE);
        CHECK(jni_create(env,NULL)==0); /* retired slot still pinned by caller */
    }
    memcpy(destination,array->bytes,(size_t)length);
}
static struct fake_bytes fake_bytes(const char *text) {
    struct fake_bytes bytes={.length=(jsize)strlen(text)};
    CHECK(bytes.length<=(jsize)sizeof bytes.bytes);
    memcpy(bytes.bytes,text,(size_t)bytes.length);
    return bytes;
}
static void expect_jni(JNIEnv *env,jlong token,const char *event,const char *argument,
        const char *state,const char *expected) {
    struct fake_bytes e=fake_bytes(event), a=fake_bytes(argument), s=fake_bytes(state);
    check_jni_reply(jni_render(env,NULL,token,(jbyteArray)(void*)&e,
        (jbyteArray)(void*)&a,(jbyteArray)(void*)&s),expected);
}
static void test_jni_lifecycle(void) {
    static const struct JNINativeInterface interface={
        .ExceptionCheck=fake_exception_check,.GetArrayLength=fake_length,
        .NewByteArray=fake_new,.GetByteArrayRegion=fake_get,.SetByteArrayRegion=fake_set,
        .DeleteLocalRef=fake_release
    };
    JNIEnv jni=&interface;
    const char *closed="[false,\"Standalone session is unavailable.\"]";
    jlong tokens[4]={0};
    for (size_t i=0;i<4;i++) {
        tokens[i]=jni_create(&jni,NULL);
        CHECK(tokens[i]>0 && (!i || tokens[i]>tokens[i-1]));
    }
    CHECK(jni_create(&jni,NULL)==0);
    CHECK(jni_close(&jni,NULL,0)==JNI_FALSE && jni_close(&jni,NULL,-1)==JNI_FALSE);
    expect_jni(&jni,0,"init","","",closed);
    expect_jni(&jni,tokens[0],"register","jni","","[true,[\"label\",\"Register\"],\"1\"]");
    expect_jni(&jni,tokens[1],"tick","","","[true,[\"label\",\"Tick\"],\"0\"]");
    expect_jni(&jni,tokens[0],"tick","","1","[true,[\"label\",\"Tick\"],\"1\"]");
    expect_jni(&jni,tokens[0],"fire","value","1","[true,[\"label\",\"Result\"],\"(\\\"jni:2:value\\\")\"]");
    retiring_token=tokens[0];
    retire_on_copy=1;
    expect_jni(&jni,tokens[0],"register","retired","1",closed);
    const jlong next=jni_create(&jni,NULL);
    CHECK(next>tokens[3]);
    expect_jni(&jni,tokens[0],"fire","stale","",closed);
    expect_jni(&jni,next,"tick","","","[true,[\"label\",\"Tick\"],\"0\"]");
    expect_jni(&jni,next,"fire","fresh","","[true,[\"label\",\"Result\"],\"()\"]");
    fake_exception=1;
    CHECK(jni_create(&jni,NULL)==0 && !jni_render(&jni,NULL,next,NULL,NULL,NULL));
    fake_exception=0;
    CHECK(jni_close(&jni,NULL,next)==JNI_TRUE && jni_close(&jni,NULL,next)==JNI_FALSE);
    for (size_t i=1;i<4;i++) CHECK(jni_close(&jni,NULL,tokens[i])==JNI_TRUE);
    puts("PASS: ARM64 JNI lifecycle bounds sessions, defers in-flight teardown, and rejects stale tokens");
}
#endif

int main(void) {
    struct laxis_app_owner *a=NULL,*b=NULL;
    CHECK(laxis_native_app_owner_create(NULL)==-3);
    CHECK(laxis_native_app_owner_create(&a)==0 && a);
    CHECK(laxis_native_app_owner_create(&a)==-3);
    CHECK(laxis_native_app_owner_create(&b)==0 && b && a!=b);
    expect_session(a,"init","","","[true,[\"label\",\"Init\"],\"0\"]");
    expect_session(a,"register","first","0","[true,[\"label\",\"Register\"],\"1\"]");
    for (size_t i=0;i<256;i++)
        expect_session(a,"fire","before","1","[true,[\"label\",\"Result\"],\"()\"]");
    expect_session(b,"tick","","","[true,[\"label\",\"Tick\"],\"0\"]");
    unsigned char storage[256];
    struct laxis_app_wire out={storage,sizeof storage,0};
    CHECK(laxis_native_app_owner_render(a,slice("tick"),slice(""),slice("invalid"),&out)<0 && out.used==0);
    expect_session(a,"tick","","1","[true,[\"label\",\"Tick\"],\"1\"]");
    expect_session(a,"fire","payload","1","[true,[\"label\",\"Result\"],\"(\\\"first:2:payload\\\")\"]");
    expect_session(b,"fire","other","0","[true,[\"label\",\"Result\"],\"()\"]");
    expect_session(a,"register","abandon","1","[true,[\"label\",\"Register\"],\"2\"]");
    laxis_native_app_owner_close(&a);
    CHECK(!a);
    laxis_native_app_owner_close(&a);
    CHECK(laxis_native_app_owner_render(a,slice("tick"),slice(""),slice("1"),&out)==-3 && out.used==0);
    CHECK(laxis_native_app_owner_create(&a)==0);
    expect_session(a,"init","","","[true,[\"label\",\"Init\"],\"0\"]");
    expect_session(a,"tick","","0","[true,[\"label\",\"Tick\"],\"0\"]");
    expect_session(a,"fire","new","0","[true,[\"label\",\"Result\"],\"()\"]");
    expect_session(a,"register","fresh","0","[true,[\"label\",\"Register\"],\"1\"]");
    size_t renders=0;
    int64_t final=0;
    for (;renders<16385 && final==0;++renders)
        final=laxis_native_app_owner_render(a,slice("fire"),slice(""),slice("0"),&out);
    CHECK(renders>1600 && renders<16385 && final==-53 && out.used==0);
    printf("PASS: owned renderer reports its finite value budget after %zu repeated calls\n",renders);
    expect_session(b,"fire","other","0","[true,[\"label\",\"Result\"],\"()\"]");
    laxis_native_app_owner_close(&a);
    CHECK(laxis_native_app_owner_create(&a)==0);
    expect_session(a,"fill","","","[true,[\"label\",\"Full cache\"],\"0\"]");
    expect_session(a,"init","","0","[true,[\"label\",\"Init\"],\"0\"]");
    expect_session(a,"register","full","0","[true,[\"label\",\"Register\"],\"1\"]");
    expect_session(a,"tick","","1","[true,[\"label\",\"Tick\"],\"1\"]");
    expect_session(a,"fire","payload","1","[true,[\"label\",\"Result\"],\"(\\\"full:2:payload\\\")\"]");
    puts("PASS: standalone literal table saturation falls back without dropping callbacks");
    laxis_native_app_owner_close(&a);
    laxis_native_app_owner_close(&b);
    puts("PASS: real standalone dispatch retains timer closure and subscriptions between renders, isolates peers, and clears on close");
#ifdef LAXIS_STANDALONE_FAKE_JNI
    test_jni_lifecycle();
#endif
}
#endif

#endif
