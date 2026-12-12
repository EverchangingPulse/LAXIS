#include "runtime-bindings.h"
#include "standalone-app-launch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
static struct laxis_app_bytes slice(const char *text) {
    return (struct laxis_app_bytes){(const unsigned char*)text,strlen(text)};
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
    launch_checks();
    puts("PASS: standalone dispatch executes cross-file ARM64 helpers and returns state plus a model");
    return 0;
}
