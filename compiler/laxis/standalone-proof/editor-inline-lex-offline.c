#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
struct Record { uint32_t kind, start, end; };
struct Sink { struct Record *records; size_t capacity,count; };
struct Table { uint64_t (*nodes)[12]; size_t capacity,count; };
long laxis_reader_inline_tree(void *,long,struct Sink *,struct Table *,long);
long laxis_inline_node_get(struct Table *,long,long);
long laxis_reader_inline_scope(void *,long,struct Table *,long,long);
long laxis_reader_inline_candidate(void *,long,struct Table *,long);
long laxis_arena_car(void *,long);
long laxis_arena_cdr(void *,long);
struct View { const char *data; size_t length; };
struct View laxis_arena_text_view(void *,long);
static uint64_t nodes[8192][12];
static struct Table table={nodes,8192,0};
long laxis_arena_init(void *,size_t,size_t,size_t);
long laxis_arena_text(void *,const void *,size_t);
long laxis_reader_inline_lex(void *,long,struct Sink *,long);
static _Alignas(8) unsigned char arena[32+8192*32+131072];
static struct Record records[65536];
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
static long parse(const char *text,size_t bytes,long caret) {
    sink.count=0;table.count=0;
    if(laxis_arena_init(arena,sizeof arena,1,65537)!=0)return -2;
    long source=laxis_arena_text(arena,text,bytes);
    if(source<=0)return -2;
    return laxis_reader_inline_tree(arena,source,&sink,&table,caret);
}
#define TREE(text, caret) parse(text,sizeof(text)-1,caret)
static long scope(const char *text,const char *prefix,long scaffold) {
    const char *at=strstr(text,prefix);
    if(!at)return -2;
    const size_t n=strlen(text);
    const long caret=(long)(at-text+strlen(prefix));
    sink.count=0;table.count=0;
    if(laxis_arena_init(arena,sizeof arena,8192,131072)!=0)return -2;
    long source=laxis_arena_text(arena,text,n);
    if(source<=0)return -2;
    long leaf=laxis_reader_inline_tree(arena,source,&sink,&table,caret);
    if(leaf<=0)return leaf;
    if(scaffold==2)return laxis_reader_inline_candidate(arena,source,&table,leaf);
    return laxis_reader_inline_scope(arena,source,&table,scaffold?laxis_inline_node_get(&table,leaf,3):leaf,scaffold);
}
static int local(long list,const char *name) {
    const size_t n=strlen(name);
    while(list>0) {
        struct View view=laxis_arena_text_view(arena,laxis_arena_car(arena,list));
        if(view.data&&view.length==n&&!memcmp(view.data,name,n))return 1;
        list=laxis_arena_cdr(arena,list);
    }
    return 0;
}
struct Wire { char *bytes; size_t capacity,count; };
long laxis_reader_inline_response(void *,long,struct Sink *,struct Table *,long,long,struct Wire *);
static int response(const char *text, const char *caret_after, const char *indent,
                    const char *expected, size_t capacity, long status) {
    char output[1024]={0};
    struct Wire wire={output,capacity,0};
    const char *at=caret_after?strstr(text,caret_after):text+strlen(text);
    if(!at)return 0;
    const size_t caret=at-text+(caret_after?strlen(caret_after):0);
    sink.count=0;table.count=0;
    if(laxis_arena_init(arena,sizeof arena,8192,131072)!=0)return 0;
    const long source=laxis_arena_text(arena,text,strlen(text));
    const long indent_handle=*indent?laxis_arena_text(arena,indent,strlen(indent)):0;
    if(source<=0||indent_handle<0)return 0;
    const long result=laxis_reader_inline_response(arena,source,&sink,&table,indent_handle,caret,&wire);
    if(result==status && (expected?(wire.count==strlen(expected)&&!memcmp(output,expected,wire.count)):
                                    (status<0||wire.count==0)))return 1;
    fprintf(stderr,"response status=%ld, expected=%ld, output=%.*s\n",result,status,(int)wire.count,output);
    return 0;
}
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
    CHECK(TREE("(defn fn-name [word] (+ wor",27)==9 && table.count==9);
    CHECK(nodes[8][3]==7 && nodes[8][4]==1 && nodes[8][1]==24 && nodes[8][2]==27);
    CHECK(nodes[1][10]==4 && nodes[1][7]==3 && nodes[1][8]==7);
    CHECK(nodes[4][5]==']' && nodes[4][6]==1 && nodes[4][2]==20);
    CHECK(nodes[6][5]==')' && nodes[6][6]==0 && nodes[6][2]==27);
    CHECK(laxis_inline_node_get(&table,10,0)==-1 && laxis_inline_node_get(&table,1,12)==-1);
    CHECK(TREE("(print '(alpha) wor)",19)>0 && (nodes[3][6]&2) && (nodes[4][6]&2));
    CHECK(TREE("(print '(alpha) wor)",14)==-1);
    CHECK(TREE("(foo #@expand ' [opaque] after)",30)>0);
    CHECK(TREE("([x)]",3)==-1);
    CHECK(TREE("(x ')",2)==-1);
    CHECK(TREE("(x '",2)==-1);
    CHECK(TREE("(x) '",2)==-1);
    CHECK(TREE("(x] ",2)==-1);
    CHECK(TREE("(x ;; note\n y",13)>0);
    CHECK(TREE("(x) y",2)>0);
    CHECK(TREE("(x)",3)==-1);
    static char deep[129];
    memset(deep,'(',sizeof deep);deep[127]='x';deep[128]='y';
    CHECK(parse(deep,129,129)>0);
    deep[127]='(';
    CHECK(parse(deep,129,129)==-1);
    static char broad[16382];
    for(size_t i=0;i<sizeof broad;i+=2){broad[i]='a';broad[i+1]=' ';}
    sink.capacity=65536;
    CHECK(parse(broad,sizeof broad,sizeof broad-1)>0 && table.count==8192);
    table.capacity=8191;
    CHECK(parse(broad,sizeof broad,sizeof broad-1)==-1);
    table.capacity=8192;
    long locals=scope("(defn greet (message) (list mes"," mes",0);
    CHECK(locals>0 && local(locals,"message") && !local(locals,"greet"));
    locals=scope("(defn greet (message) (let ((other 1) (message 2)) (+ me"," me",0);
    CHECK(locals>0 && local(locals,"message") && local(locals,"other") &&
        laxis_arena_cdr(arena,laxis_arena_cdr(arena,locals))==0);
    CHECK(scope("(foo (let ((source 1)) so"," so",0)==-1);
    CHECK(scope("(defn greet (message) (quote mes"," mes",0)==-1);
    CHECK(scope("(defn greet (message) '(list mes"," mes",0)==-1);
    CHECK(scope("(defn greet (message message) (list mes","(list mes",0)==-1);
    CHECK(scope("(let ((thing (+ wh 1))) thing)"," wh",0)==-1);
    CHECK(scope("(def list 1) (defn greet (message) (list mes"," mes",0)==-1);
    CHECK(scope("(defn greet (list) (list li"," li",0)==-1);
    locals=scope("(defn use-name (message) (call-name mes)) (defn call-name (x) x)"," mes",0);
    CHECK(locals>0 && local(locals,"message"));
    CHECK(scope("(defn use-name (message) (call-name mes)) (defn call-name (x) x) (defn call-name (x) x)"," mes",0)==-1);
    CHECK(scope("(defn use-name (message) (call-name mes)) (defn call-name (x) x)"," mes",1)>0);
    CHECK(scope("(defn use-name (message) (list (if", "(if",1)==-1);
    CHECK(scope("(defn use-name (message) (if", "(if",1)>0);
    long choice=scope("(defn greet (message) (list mes"," mes",2);
    struct View matching=laxis_arena_text_view(arena,choice);
    CHECK(matching.data && matching.length==7 && !memcmp(matching.data,"message",7));
    CHECK(scope("(defn greet (message method) (list me","(list me",2)==0);
    CHECK(scope("(defn greet (message mes) (list mes","(list mes",2)==0);
    CHECK(scope("(defn greet (message) (list m","(list m",2)==0);
    CHECK(scope("(defn greet (message) '(list mes","(list mes",2)==-1);
    CHECK(response("(defn",NULL,"  ","[5,\" function-name (value)\\n  value)\",1,14,\"defn scaffold\"]",1024,0));
    CHECK(response("[defmacro]","defmacro","\t","[9,\" macro-name [form]\\n\\tform\",1,11,\"defmacro scaffold\"]",1024,0));
    CHECK(response("\t[defclass]\r\n","defclass"," ","[10,\" class-name []\\r\\n\\t [value]\",1,11,\"defclass scaffold\"]",1024,0));
    CHECK(response("(defn test (x)\n  [let]\n)","let","\t","[21,\" [[value nil]]\\n  \\tvalue\",9,12,\"let scaffold\"]",1024,0));
    CHECK(response("(if",NULL," ","[3,\" true\\n nil\\n nil)\",1,5,\"if scaffold\"]",1024,0));
    CHECK(response("'function-name 'function-name-2 'value\r\n  (defn",NULL,"\t","[47,\" function-name-3 (value-2)\\r\\n  \\tvalue-2)\",1,16,\"defn scaffold\"]",1024,0));
    CHECK(response("(defn greet (message) (list mes",NULL,"","[31,\"sage\",4,4,\"local name\"]",1024,0));
    CHECK(response(";😀\n(defn greet (message) (list mes",NULL,"","[37,\"sage\",4,4,\"local name\"]",1024,0));
    CHECK(response("(defn greet (message method) (list me",NULL," ",NULL,1024,1));
    CHECK(response("(defn ","defn"," ",NULL,1024,1));
    CHECK(response("(defn)","defn","x",NULL,1024,1));
    CHECK(response("(do (if))","if"," ",NULL,1024,1));
    CHECK(response("(unknown\n (if))","if"," ",NULL,1024,1));
    CHECK(response("'[defclass]","defclass"," ",NULL,1024,1));

    CHECK(response("(let",NULL," ",NULL,2,-1));
    char taken[3000];
    size_t off=(size_t)snprintf(taken,sizeof taken,"'value ");
    for (int n=2; n<=127; ++n)
        off+=(size_t)snprintf(taken+off,sizeof taken-off,"'value-%d ",n);
    memcpy(taken+off,"\n(let",6);
    char latest[200];
    snprintf(latest,sizeof latest,"[%zu,\" ((value-128 nil))\\n value-128)\",13,16,\"let scaffold\"]",off+5);
    CHECK(response(taken,NULL," ",latest,1024,0));
    strcpy(taken+off,"'value-128\n(let");
    CHECK(response(taken,NULL," ",NULL,1024,1));
    return 0;
}
