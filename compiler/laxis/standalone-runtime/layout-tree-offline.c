/* Offline fixture supplies buffers and observes the compiled runtime path. */
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
struct Cursor { const uint16_t *tokens; size_t count,position; };
struct Pack {
    const unsigned char *source;
    const uint16_t *events;
    size_t bytes;
    uint16_t *tokens;
    size_t capacity,count;
    void *arena;
};
struct View { const unsigned char *data; size_t size; };
long laxis_arena_init(void *,size_t,size_t,size_t);
long laxis_arena_text(void *,const void *,size_t);
struct View laxis_arena_text_view(void *,size_t);
long laxis_arena_car(void *,size_t);
long laxis_arena_cdr(void *,size_t);
long laxis_reader_layout_tree(void *,struct Cursor *);
long laxis_reader_layout_manifest(void *,long);
long laxis_reader_layout_schema(void *,long);
long laxis_reader_layout_size(void *,long);
long laxis_reader_layout_text_valid(void *,long);
long laxis_reader_layout_text_next(void *,long,long);
long laxis_reader_pack_layout(struct Pack *);
long laxis_layout_lex(const unsigned char *,size_t,uint16_t *,size_t);
long laxis_startup_layout_read(int,unsigned char *,size_t);
static _Alignas(8) unsigned char arena[32+4096*32+32768];
static unsigned char source[32768];
static uint16_t events[32768],tokens[32768];
#define CHECK(test) do { if (!(test)) { fprintf(stderr,"case at line %d failed\n",__LINE__);return 1; } } while (0)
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
static int manifest_case(const char *text,int expect) {
    size_t n=strlen(text);
    memcpy(source,text,n);
    if(laxis_layout_lex(source,n,events,32768)!=(long)n) return 0;
    if(laxis_arena_init(arena,sizeof arena,4096,32768)!=0) return 0;
    struct Pack pack={source,events,n,tokens,32768,0,arena};
    if(laxis_reader_pack_layout(&pack)!=0) return 0;
    long tree=parse(tokens,pack.count);
    if(expect==-2) return tree==-1;
    if(tree<=0) return 0;
    if(expect==2 || expect==-1) return (laxis_reader_layout_schema(arena,tree)>0)==(expect==2);
    return (laxis_reader_layout_manifest(arena,tree)>0)==expect;
}
int main(void) {
    int fd=open("workspace",O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    CHECK(fd>=0);
    long n=laxis_startup_layout_read(fd,source,sizeof source);
    CHECK(close(fd)==0 && n>0);
    CHECK(laxis_layout_lex(source,(size_t)n,events,32768)==n);
    CHECK(laxis_arena_init(arena,sizeof arena,4096,32768)==0);
    struct Pack pack={source,events,(size_t)n,tokens,32768,0,arena};
    CHECK(laxis_reader_pack_layout(&pack)==0 && pack.count>0);
    long root=parse(tokens,pack.count);
    CHECK(root>0 && output(root));
    CHECK(laxis_reader_layout_manifest(arena,root)>0);
    CHECK(laxis_reader_layout_schema(arena,root)>0);
    putchar('\n');
    CHECK(parse(tokens,pack.count-1)==-1);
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
    // A cold reader must traverse a maximal whitespace input on a small
    // stack and reject token capacity or malformed event spans.
    for(size_t i=0;i<32768;++i) source[i]=' ';
    CHECK(laxis_layout_lex(source,32768,events,32768)==32768);
    pack.bytes=32768;pack.count=0;
    CHECK(laxis_reader_pack_layout(&pack)==0 && pack.count==0);
    pack.bytes=1;pack.capacity=0;events[0]=8;
    CHECK(laxis_reader_pack_layout(&pack)==-1 && pack.count==0);
    pack.capacity=32768;events[0]=128;
    CHECK(laxis_reader_pack_layout(&pack)==-1 && pack.count==0);
    // This phase validates the envelope, section names and cardinality only.
    // These intentionally empty node payloads are not renderable layouts.
#define BODY "(root ()) (files ()) (search ()) (settings ()) (build ()) (debug ()) (tests ()) (console ()) (other ()) "
#define DOC(extra) "(lxd (kind layout) (name \"studio\") (payload (layout " BODY extra ")))"
    CHECK(manifest_case(DOC(""),1));
    CHECK(manifest_case(DOC("(compact ()) (wide ()) (expanded ())"),1));
    CHECK(manifest_case(DOC("(compact ())"),0));
    CHECK(manifest_case(DOC("(root ())"),0));
    CHECK(manifest_case(DOC("(unknown ())"),0));
    CHECK(manifest_case(DOC("(styles () extra)"),0));
    CHECK(manifest_case("(lxd (kind layout) (name \"\") (payload (layout " BODY ")))",0));
    CHECK(manifest_case("(lxd (kind palette) (name \"studio\") (payload (layout " BODY ")))",0));
    CHECK(manifest_case("(lxd (kind layout) (name 4) (payload (layout " BODY ")))",0));
    CHECK(manifest_case("(lxd (kind layout) (name \"studio\") (payload (layout (root ()))))",0));
    CHECK(manifest_case("(lxd (kind layout) (name \"studio\") (payload (\"layout\" " BODY ")))",0));
    CHECK(manifest_case(DOC("(styles ((gap 6) (border 2) (window-radius 24)))"),1));
    CHECK(manifest_case(DOC("(styles ((gap #x6) (border 0b10) (window-radius +0o30)))"),1));
    CHECK(manifest_case(DOC("(styles ((gap 7)))"),0));
    CHECK(manifest_case(DOC("(styles ((gap 3) (gap 4)))"),0));
    CHECK(manifest_case(DOC("(styles ((gap 3.0)))"),0));
    CHECK(manifest_case(DOC("(styles ((gap -1)))"),0));
    CHECK(manifest_case(DOC("(styles ((gap 1n)))"),0));
    CHECK(manifest_case(DOC("(styles ((unknown 0)))"),0));
#define REST "(files (label 1 \"panel\" \"\")) (search (field 1 \"Search\" \"search\")) " \
  "(settings (nav 1 \"Files\")) (build (tab 1 \"Build\")) (debug (file-tabs 1 horizontal -99)) " \
  "(tests (button 1 \"panel\" \"Run\" \"test\" \"\")) (console (field 1 \"\" \"eval\")) (other (label 1 \"muted\" \"Other\")) "
#define NODES(root,extra) "(lxd (kind layout) (name \"test\") (payload (layout (root " root ") " REST extra ")))"
    CHECK(manifest_case(NODES("(row -2048 (part 1 editor) (when sidebar (part 1 sidebar)))",""),2));
    CHECK(manifest_case(NODES("(row 1 (part 1 editor))","(navigation (destination 1 \"Git\"))"),2));
    CHECK(manifest_case(NODES("(row 1 (part 1 editor))","(toolbar (destination 1 \"Git\"))"),-1));
    CHECK(manifest_case(NODES("(row 1 (part 1 editor) (part 1 editor))",""),-1));
    CHECK(manifest_case(NODES("(row 1 (when sidebar (part 1 sidebar)))",""),-1));
    CHECK(manifest_case(NODES("(row 1 (part 1 editor) (when sidebar (part 1 editor)))",""),-1));
    CHECK(manifest_case(NODES("(row 1 (part 1 editor) (button 1 \"panel\" \"Run\" \"unknown-action\" \"\"))",""),-1));
    CHECK(manifest_case(NODES("(row 1 (part 1 editor) (button 1 panel \"Run\" \"test\" \"\"))",""),-1));
    CHECK(manifest_case(NODES("(row 1 (part 1 editor) (file-tabs 1 horizontal 99))",""),-1));
    CHECK(manifest_case(NODES("(row 1 (part 1 editor) (column 1 (label 1 \"panel\" \"X\")))",""),-1));
    CHECK(manifest_case(NODES("(row 1 (part 1 editor) (row 1))",""),-1));
    CHECK(manifest_case(NODES("(part 0 editor)",""),-1));
    CHECK(manifest_case(NODES("(row 1 (part 1 editor) (button 1 \"p\\u0061nel\" \"R\\n\\r\\t\\b\\f\\\"\\\\un\" \"t\\U00000065st\" \"\\u0000\"))",
                              "(navigation (destination 1 \"\\u0047it\"))"),2));
    CHECK(manifest_case(NODES("(row 1 (part 1 editor) (label 1 \"panel\" \"caf\303\251 \\ud83d\\ude00 \\U0001f600\"))",""),2));
    CHECK(manifest_case("(\"\\q\")",-2));
    CHECK(manifest_case("(\"\\u00q0\")",-2));
    CHECK(manifest_case("(\"\\u000\")",-2));
    CHECK(manifest_case("(\"\\ud800x\")",-2));
    CHECK(manifest_case("(\"\\ud800\\u0000\")",-2));
    CHECK(manifest_case("(\"\\udc00\")",-2));
    CHECK(manifest_case("(\"\\U0000d800\")",-2));
    CHECK(manifest_case("(\"\\U00110000\")",-2));
    CHECK(manifest_case("(\"\\Uffffffff\")",-2));
    CHECK(manifest_case("(\"\300\257\")",-2));
    CHECK(manifest_case("(\"\355\240\200\")",-2));
    CHECK(manifest_case("(\"\364\220\200\200\")",-2));
    CHECK(manifest_case("(\"\342\202\")",-2));
#undef NODES
#undef REST
    const struct { const char *spelling; int valid; } sizes[]={
        {"-2048",1},{"-2049",0},{"100",1},{"101",0},{"0",0},{"-0",0},{"-1",1},
        {"+001",1},{"000000000000000000000000001",1},{"-0X800",1},{"#x-800",1},
        {"#x+64",1},{"0B0101",1},{"0o144",1},{"0o145",0},{"#o8",0},
        {"0b",0},{"922337203685477580799999",0},{"100.0",0},{"100n",0},{"\"13\"",0}
    };
    CHECK(laxis_arena_init(arena,sizeof arena,4096,32768)==0);
    for(size_t i=0;i<sizeof sizes/sizeof sizes[0];++i) {
        long handle=laxis_arena_text(arena,sizes[i].spelling,strlen(sizes[i].spelling));
        CHECK(handle>0 && laxis_reader_layout_size(arena,handle)==sizes[i].valid);
    }
    const struct { const char *spelling; long codepoint, after; } text[] = {
        {"\"\\u0000\"",0,7}, {"\"\\n\"",10,3}, {"\"\\\\\"",92,3},
        {"\"\\\"\"",34,3}, {"\"\302\251\"",169,3}, {"\"\342\202\254\"",8364,4},
        {"\"\360\237\230\200\"",128512,5}, {"\"\\ud83d\\ude00\"",128512,13},
        {"\"\\U0001f600\"",128512,11}, {"\"\\U0010ffff\"",1114111,11}
    };
    for(size_t i=0;i<sizeof text/sizeof text[0];++i) {
        long handle=laxis_arena_text(arena,text[i].spelling,strlen(text[i].spelling));
        CHECK(handle>0 && laxis_reader_layout_text_valid(arena,handle)==1);
        CHECK(laxis_reader_layout_text_next(arena,handle,1)==text[i].after*2097152+text[i].codepoint);
    }
    CHECK(laxis_arena_init(arena,sizeof arena,4096,32768)==0);
    memset(source,'a',sizeof source);
    source[0]=source[sizeof source-1]='"';
    long largest=laxis_arena_text(arena,source,sizeof source);
    CHECK(largest>0 && laxis_reader_layout_text_valid(arena,largest)==1);
    return 0;
}
