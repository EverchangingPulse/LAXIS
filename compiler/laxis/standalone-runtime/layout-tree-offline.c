/* Offline fixture: packs compiled scanner events into arena-backed tokens.
 * The app-side token packer is not yet implemented. This C file is not shipped. */
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
struct Cursor { const uint16_t *tokens; size_t count,position; };
struct View { const unsigned char *data; size_t size; };
long laxis_arena_init(void *,size_t,size_t,size_t);
long laxis_arena_text(void *,const void *,size_t);
struct View laxis_arena_text_view(void *,size_t);
long laxis_arena_car(void *,size_t);
long laxis_arena_cdr(void *,size_t);
long laxis_reader_layout_tree(void *,struct Cursor *);
long laxis_layout_lex(const unsigned char *,size_t,uint16_t *,size_t);
long laxis_startup_layout_read(int,unsigned char *,size_t);
static _Alignas(8) unsigned char arena[32+4096*32+32768];
static unsigned char source[32768];
static uint16_t events[32768],tokens[32768];
static size_t token_count;
#define CHECK(test) do { if (!(test)) { fprintf(stderr,"case at line %d failed\n",__LINE__);return 1; } } while (0)
static int push(uint16_t token) {
    if(token_count>=32768) return 0;
    tokens[token_count++]=token;
    return 1;
}
static int push_span(size_t lo,size_t hi) {
    long v=laxis_arena_text(arena,source+lo,hi-lo);
    return v>0 && v<65534 && push((uint16_t)v);
}
static int pack(size_t n) {
    size_t atom=SIZE_MAX,quoted=SIZE_MAX;
    for(size_t i=0;i<n;++i) {
        uint16_t e=events[i];
        if(e&128) {
            if(atom==SIZE_MAX || !push_span(atom,i)) return 0;
            atom=SIZE_MAX;
        }
        if((e&8) && !push(65534)) return 0;
        if((e&16) && !push(65535)) return 0;
        if(e&32) atom=i;
        if(e&64) quoted=i;
        if(e&256) {
            if(quoted==SIZE_MAX || !push_span(quoted,i+1)) return 0;
            quoted=SIZE_MAX;
        }
    }
    return quoted==SIZE_MAX && (atom==SIZE_MAX || push_span(atom,n));
}
static int output(long node) {
    if(node<0) return 0;
    struct View text=laxis_arena_text_view(arena,(size_t)node);
    if(text.data) return fwrite(text.data,1,text.size,stdout)==text.size;
    putchar('(');
    int first=1;
    while(node) {
        if(!first) putchar(' ');
        if(!output(laxis_arena_car(arena,(size_t)node))) return 0;
        node=laxis_arena_cdr(arena,(size_t)node);
        if(node<0) return 0;
        first=0;
    }
    putchar(')');
    return 1;
}
static long parse(const uint16_t *input,size_t count) {
    struct Cursor cursor={input,count,0};
    return laxis_reader_layout_tree(arena,&cursor);
}
int main(void) {
    int fd=open("workspace",O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    CHECK(fd>=0);
    long n=laxis_startup_layout_read(fd,source,sizeof source);
    CHECK(close(fd)==0 && n>0);
    CHECK(laxis_layout_lex(source,(size_t)n,events,32768)==n);
    CHECK(laxis_arena_init(arena,sizeof arena,4096,32768)==0 && pack((size_t)n));
    long root=parse(tokens,token_count);
    CHECK(root>0 && output(root));
    putchar('\n');
    CHECK(parse(tokens,token_count-1)==-1);
    const uint16_t empty[]={65534,65535}, two_roots[]={65534,65535,65534,65535};
    const uint16_t bogus_handle[]={65534,32767,65535};
    CHECK(parse(empty,2)==0);
    CHECK(parse(two_roots,4)==-1 && parse(bogus_handle,3)==-1);
    uint16_t deep[68];
    for(size_t i=0;i<68;++i) deep[i]=i<34?65534:65535;
    CHECK(parse(deep,68)==-1);
    uint16_t wide[300];
    wide[0]=65534;wide[299]=65535;
    for(size_t i=1;i<299;++i) wide[i]=1;
    CHECK(parse(wide,300)==-1);
    return 0;
}
