#include "runtime-bindings.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct text_view { const unsigned char *data; uint64_t length; };
extern int64_t laxis_arena_init(void *,size_t,size_t,size_t);
extern int64_t laxis_arena_text(void *,const unsigned char *,int64_t);
extern struct text_view laxis_arena_symbol_view(void *,int64_t);
extern struct text_view laxis_arena_text_view(void *,int64_t);
extern int64_t laxis_arena_car(void *,int64_t);
extern int64_t laxis_arena_cdr(void *,int64_t);
extern int64_t laxis_arena_kind(void *,int64_t);
extern int64_t laxis_native_wiki_read_data(struct laxis_environment *,int64_t);

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"Wiki datum: %s failed at %d\n",#x,__LINE__); exit(1); } } while (0)
static _Alignas(8) unsigned char memory[32+8192*32+1048576];
static struct laxis_environment env;
static struct laxis_scope_frame frames[16];
static struct laxis_scope_row rows[256];

/* The preference transport also references workspace IO. This test passes
 * the real checked-in data as input and must never use that other path. */
int64_t laxis_native_studio_workspace_read(struct laxis_environment *unused,int64_t name) {
    (void)unused; (void)name;
    CHECK(0);
    return -1;
}

static int64_t file_value(const char *path) {
    FILE *f=fopen(path,"rb");
    CHECK(f && fseek(f,0,SEEK_END)==0);
    const long n=ftell(f);
    CHECK(n>0 && n<=262144 && fseek(f,0,SEEK_SET)==0);
    unsigned char *bytes=malloc((size_t)n);
    CHECK(bytes && fread(bytes,1,(size_t)n,f)==(size_t)n);
    fclose(f);
    const int64_t value=laxis_arena_text(memory,bytes,n);
    free(bytes);
    CHECK(value>0);
    return value;
}

static int matches(struct text_view view,const char *s) {
    return view.data && view.length==strlen(s) && memcmp(view.data,s,(size_t)view.length)==0;
}

static int64_t nth(int64_t datum,unsigned n) {
    while (n--) datum=laxis_arena_cdr(memory,datum);
    return laxis_arena_car(memory,datum);
}

static unsigned pair_count(int64_t v) {
    if (laxis_arena_kind(memory,v)!=2) return 0;
    return 1+pair_count(laxis_arena_car(memory,v))+pair_count(laxis_arena_cdr(memory,v));
}

int main(int argc,char **argv) {
    CHECK(argc==3);
    CHECK(laxis_arena_init(memory,sizeof memory,8192,1048576)==0);
    CHECK(laxis_environment_init(&env,memory,frames,16,rows,256)==0);
    for (int i=1;i<argc;++i) {
        const int64_t source=file_value(argv[i]);
        CHECK(i!=1 || laxis_arena_text_view(memory,source).length>32768);
        const int64_t value=laxis_native_wiki_read_data(&env,source);
        if (value<0) fprintf(stderr,"Wiki data decode status: %lld\n",(long long)value);
        CHECK(value>0 && !env.open);
        const char *label=i==1 ? "wiki-entries" : "wiki-terms";
        CHECK(matches(laxis_arena_symbol_view(memory,nth(value,0)),"lxd"));
        CHECK(matches(laxis_arena_symbol_view(memory,nth(nth(value,1),1)),label));
        CHECK(matches(laxis_arena_text_view(memory,nth(nth(value,2),1)),label));
        CHECK(pair_count(value)==(i==1 ? 1509u : 1189u));
    }
    const unsigned char data[]="(lxd) (extra)";
    const int64_t malformed=laxis_arena_text(memory,data,sizeof(data)-1);
    const uint64_t before=((const uint64_t *)memory)[0];
    CHECK(laxis_native_wiki_read_data(&env,malformed)<0 && !env.open && ((const uint64_t *)memory)[0]==before);
    const unsigned char numeric[]="(lxd (payload (prefix 17)))";
    const int64_t numeric_source=laxis_arena_text(memory,numeric,sizeof(numeric)-1);
    const uint64_t before_numeric=((const uint64_t *)memory)[0];
    CHECK(laxis_native_wiki_read_data(&env,numeric_source)<0 && !env.open &&
          ((const uint64_t *)memory)[0]==before_numeric);
    puts("PASS: ARM64 decodes both real Wiki catalogues, including the 135 KB entries file, without evaluating them");
    return 0;
}
