#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
struct Record { uint32_t kind, start, end; };
struct Sink { struct Record *records; size_t capacity,count; };
long laxis_arena_init(void *,size_t,size_t,size_t);
long laxis_arena_text(void *,const void *,size_t);
long laxis_reader_inline_lex(void *,long,struct Sink *,long);
static _Alignas(8) unsigned char arena[32+65537+32];
static struct Record records[8192];
static struct Sink sink={records,8192,0};
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"inline lexer line %d failed\n",__LINE__);return 1; } } while(0)
static long scan(const char *text,size_t bytes,long caret) {
    sink.count=0;
    if(laxis_arena_init(arena,sizeof arena,1,65537)!=0)return -2;
    long source=laxis_arena_text(arena,text,bytes);
    if(source<=0)return -2;
    return laxis_reader_inline_lex(arena,source,&sink,caret);
}
#define SCAN(text, caret) scan(text,sizeof(text)-1,caret)
int main(void) {
    CHECK(SCAN("(defn fn-name [word] (+ wor",27)==0);
    const struct Record expected[]={{1,0,1},{3,1,5},{3,6,13},{1,14,15},{3,15,19},
                                    {2,19,20},{1,21,22},{3,22,23},{3,24,27}};
    CHECK(sink.count==sizeof expected/sizeof expected[0]);
    CHECK(!memcmp(sink.records,expected,sizeof expected));
    CHECK(SCAN("'x ,@ys \x60[1] #@ext arg",22)==0);
    CHECK(sink.count==10 && records[0].kind==5 && records[2].kind==5 && records[2].end==5 &&
        records[4].kind==5 && records[8].kind==5);
    CHECK(SCAN("(\"x\\\"y\" z",9)==0 && records[1].kind==4 && records[1].end==7);
    CHECK(SCAN("(\"x\\\"y\" z",4)==-1);
    CHECK(SCAN("(\"unterminated",1)==-1);
    CHECK(SCAN("(;comment\nz)",3)==-1);
    CHECK(SCAN("(;comment\nz)",9)==-1); // comment end position belongs to the comment
    CHECK(SCAN("(;comment\nz)",11)==0 && sink.count==3);
    CHECK(SCAN("(\360\237\230\200 alpha",3)==-1);
    CHECK(SCAN("(\360\237\230\200 alpha",5)==0 && records[1].start==1 && records[1].end==5);
    CHECK(SCAN("(\360\200\200\200 alpha",1)==-1);
    CHECK(SCAN("(\355\240\200 alpha",1)==-1);
    CHECK(SCAN("(#@ alpha",9)==-1);
    CHECK(SCAN("x",0)==-1 && SCAN("x",2)==-1);
    sink.capacity=1;
    CHECK(SCAN("(x",2)==-1 && sink.count==1);
    sink.capacity=8192;
    static char large[65537];
    memset(large,' ',sizeof large);
    large[65535]='x';
    CHECK(scan(large,65536,65536)==0 && sink.count==1);
    CHECK(scan(large,65537,65536)==-1);
    return 0;
}
