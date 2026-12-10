/* Test the exact native bridge used by EditorAnalysis, not a second scanner. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
struct Buffer { void *address; int64_t capacity; };
static int64_t capacity(void *env, struct Buffer *b) { (void)env; return b->capacity; }
static void *address(void *env, struct Buffer *b) { (void)env; return b->address; }
static void *api[232]={[230]=address,[231]=capacity};
static void **jni=api;
static struct { int32_t caret; uint32_t width; uint16_t text[1048576]; } input;
static char output[2097152];
long Java_org_nativelisp_studio_EditorAnalysis_nativeEditorAnalyze(
    void *,void *,struct Buffer *,int64_t,struct Buffer *,int64_t);

static long invoke(size_t chars,size_t size) {
    struct Buffer in={&input,8+chars*2};
    struct Buffer out={output,sizeof output};
    return Java_org_nativelisp_studio_EditorAnalysis_nativeEditorAnalyze(&jni,0,&in,in.capacity,&out,size);
}
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"editor fixture line %d failed\n",__LINE__);return 1; } } while(0)
static int same(size_t n,const char *expected) {
    long len=invoke(n,sizeof output);
    return len==(long)strlen(expected) && !memcmp(output,expected,(size_t)len);
}
static size_t ascii(const char *text,int caret,unsigned width) {
    size_t n=strlen(text);
    input.caret=caret;input.width=width;
    for(size_t i=0;i<n;++i)input.text[i]=(uint16_t)(unsigned char)text[i];
    return n;
}
int main(void) {
    CHECK(same(ascii("",0,2),"[true,[[],\"\"]]"));
    CHECK(same(ascii("([)]",3,2),"[true,[[[0,0],[1,1],[2,-1],[3,1]],\"  \"]]"));
    CHECK(same(ascii("( \t)",1,2),"[true,[[[0,0],[3,0]],\"\"]]"));
    CHECK(same(ascii("([\n",3,4),"[true,[[[0,0],[1,1]],\"        \"]]"));
    CHECK(same(ascii("([; ]\n])",4,1),"[true,[[[0,0],[1,1],[6,1],[7,0]],\"\\u0009\\u0009\"]]"));
    CHECK(same(ascii("(\"[\\\"]\")",4,4),"[true,[[[0,0],[7,0]],\"\"]]"));
    input.text[0]='(';input.text[1]=0xd83d;input.text[2]=0xde00;
    input.text[3]='[';input.text[4]=']';input.text[5]=')';
    input.width=2;input.caret=2;
    CHECK(same(6,"[true,[[[0,0],[3,1],[4,1],[5,0]],\"\"]]"));
    input.caret=3;
    CHECK(same(6,"[true,[[[0,0],[3,1],[4,1],[5,0]],\"  \"]]"));
    CHECK(invoke(6,6)==-1);
    input.caret=7;
    CHECK(invoke(6,sizeof output)==-1);
    input.caret=-1;input.width=3;
    CHECK(invoke(6,sizeof output)==-1);
    input.width=2;input.caret=-1;
    for(size_t i=0;i<1048576;++i)input.text[i]=i<65536 ? '(' : ' ';
    long bytes=invoke(1048576,sizeof output);
    CHECK(bytes>0 && bytes<(long)sizeof output);
    CHECK(memmem(output,(size_t)bytes,"[65535,65535]",13)!=NULL);
    CHECK(memmem(output,(size_t)bytes,"[65536,65536]",13)==NULL);
    input.caret=1048576;input.width=4;
    bytes=invoke(1048576,sizeof output);
    CHECK(bytes>516 && output[bytes-3]=='"');
    for(long i=bytes-515;i<bytes-3;++i)CHECK(output[i]==' ');
    struct Buffer overlap={&input,12};
    CHECK(Java_org_nativelisp_studio_EditorAnalysis_nativeEditorAnalyze(&jni,0,&overlap,12,&overlap,12)==-1);
    return 0;
}
