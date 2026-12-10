#include "studio-first-stage.h"
#include "native-callables.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern int64_t laxis_arena_init(void *,size_t,size_t,size_t);
extern int64_t laxis_arena_cons(void *,int64_t,int64_t);
extern int64_t laxis_arena_scalar(void *,int64_t,int64_t);
extern int64_t laxis_arena_scalar_payload(void *,int64_t);
extern int64_t laxis_arena_car(void *,int64_t);
extern int64_t laxis_arena_cdr(void *,int64_t);
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d\n",__LINE__); exit(1); } } while (0)
static _Alignas(8) unsigned char memory[32+4096*32+65536];
static struct laxis_environment env;
static struct laxis_scope_frame frames[16];
static struct laxis_scope_row rows[256];
static long symbol(const char *text) {
    long v=laxis_environment_intern(&env,(const unsigned char *)text,(int64_t)strlen(text));
    CHECK(v>0);
    return v;
}
static long pair(long a,long b) {
    long v=laxis_arena_cons(memory,a,b);
    CHECK(v>0);
    return v;
}
int main(int argc,char **argv) {
    CHECK(argc==3);
    const int custom=strcmp(argv[2],"custom")==0;
    const int root=open(argv[1],O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    CHECK(root>=0);
    CHECK(laxis_arena_init(memory,sizeof memory,4096,65536)==0);
    CHECK(laxis_environment_init(&env,memory,frames,16,rows,256)==0);
    struct laxis_studio_first_stage_result result;
    const long status=laxis_studio_first_stage(&env,root,&result);
    CHECK(laxis_environment_lookup(&env,0,(const unsigned char *)"tabs",4,0)>0);
    if (custom) {
        CHECK(status==-61 && result.phase==LAXIS_STUDIO_STAGE_IMPORTS && result.record==-1);
        CHECK(laxis_environment_lookup(&env,0,(const unsigned char *)"bc-find",7,0)<0);
        const int file=openat(root,"src/lib/bytecode.lxs",O_RDONLY|O_CLOEXEC);
        static const char expected[]="; customized\n";
        char buffer[sizeof expected]={0};
        CHECK(file>=0 && read(file,buffer,sizeof buffer)==(ssize_t)(sizeof expected-1));
        CHECK(memcmp(expected,buffer,sizeof expected)==0);
        close(file);
        puts("PASS: modified Bytecode left intact and no shipped exports activated");
    } else {
        CHECK(status==0 && result.phase==LAXIS_STUDIO_STAGE_COMPLETE && result.files_created==4);
        CHECK(laxis_environment_lookup(&env,0,(const unsigned char *)"bc-fail",7,0)>0);
        CHECK(laxis_environment_lookup(&env,0,(const unsigned char *)"bc-type?",8,0)>0);
        CHECK(laxis_environment_begin(&env)==0);
        const long first=symbol("first"), second=symbol("second"), type=symbol(":bool");
        CHECK(laxis_environment_commit(&env)==0);
        const long params=pair(pair(first,pair(type,0)),pair(pair(second,pair(type,0)),0));
        const int64_t arguments[]={second,params,laxis_arena_scalar(memory,3,7)};
        const long answer=laxis_native_call_binding(&env,0,(const unsigned char *)"bc-find",7,
            -1,arguments,3,0);
        CHECK(answer>0 && laxis_arena_car(memory,answer)==type);
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,answer)))==8);
        puts("PASS: real Studio startup binds and calls native bc-find");
    }
    close(root);
    return 0;
}
