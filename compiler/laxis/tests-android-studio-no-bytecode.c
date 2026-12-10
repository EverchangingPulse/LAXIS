#include "studio-first-stage.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern int64_t laxis_arena_init(void *,size_t,size_t,size_t);
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d\n",__LINE__); exit(1); } } while (0)
static _Alignas(8) unsigned char memory[32+4096*32+65536];
static struct laxis_environment env;
static struct laxis_scope_frame frames[16];
static struct laxis_scope_row rows[256];
int main(int argc,char **argv) {
    CHECK(argc==3);
    const int custom=strcmp(argv[2],"custom")==0;
    const int root=open(argv[1],O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    CHECK(root>=0);
    CHECK(laxis_arena_init(memory,sizeof memory,4096,65536)==0);
    CHECK(laxis_environment_init(&env,memory,frames,16,rows,256)==0);
    struct laxis_studio_first_stage_result result;
    CHECK(laxis_studio_first_stage(&env,root,&result)==0);
    CHECK(result.phase==LAXIS_STUDIO_STAGE_COMPLETE);
    CHECK(laxis_environment_lookup(&env,0,(const unsigned char *)"tabs",4,0)>0);
    const char *names[]={"bc-fail","bc-type?","bc-find","hybrid-form","bytecode-vm-link"};
    for (size_t i=0;i<sizeof names/sizeof names[0];++i)
        CHECK(laxis_environment_lookup(&env,0,(const unsigned char *)names[i],(int64_t)strlen(names[i]),0)<0);
    const int file=openat(root,"src/lib/bytecode.lxs",O_RDONLY|O_CLOEXEC);
    if (custom) {
        static const char expected[]="; customized\n";
        char buffer[sizeof expected]={0};
        CHECK(file>=0 && read(file,buffer,sizeof buffer)==(ssize_t)(sizeof expected-1));
        CHECK(memcmp(expected,buffer,sizeof expected)==0);
        close(file);
        puts("PASS: native startup leaves the existing interpreter file untouched");
    } else {
        CHECK(file<0 && errno==ENOENT && result.files_created==4);
        puts("PASS: native startup neither provisions nor registers interpreter bytecode");
    }
    close(root);
    return 0;
}
