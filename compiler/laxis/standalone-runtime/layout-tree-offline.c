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
struct Selection {
    int fd;
    unsigned char *source;
    uint16_t *events,*tokens;
    void *arena;
    const unsigned char *fallback;
    size_t fallback_size;
    struct Cursor cursor;
};
_Static_assert(offsetof(struct Selection,cursor)==56 && sizeof(struct Selection)==80,"native selection ABI");
long laxis_reader_layout_select(struct Selection *);
long laxis_reader_viewport_start(void *,long,long,long,long);
long laxis_reader_viewport_resize(void *,long,long,long,long,long);
struct Wire { unsigned char *data; size_t capacity,count; };
long laxis_reader_studio_json_text(void *,long,struct Wire *);
struct View { const unsigned char *data; size_t size; };
long laxis_arena_init(void *,size_t,size_t,size_t);
long laxis_arena_text(void *,const void *,size_t);
long laxis_arena_scalar(void *,long,long);
long laxis_arena_cons(void *,long,long);
long laxis_reader_studio_json_model(void *,long,struct Wire *);
long laxis_reader_studio_toolbar(void *,long,long,long,struct Wire *);
long laxis_reader_nav_state(long,long,long,long);
long laxis_reader_nav_fragment(void *,long,long,long,long,struct Wire *);
long laxis_reader_nav_dispatch(void *,long,long,long,long);
long laxis_reader_nav_effect(void *,long,long);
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
static _Alignas(8) unsigned char arena[32+8192*32+65536];
static unsigned char source[32768],fallback[32768];
static uint16_t events[32768],tokens[32768];
#define CHECK(test) do { if (!(test)) { fprintf(stderr,"case at line %d failed\n",__LINE__);return 1; } } while (0)
struct TypedEvent { long tag,value; };
struct TypedSink { struct TypedEvent *events; size_t capacity,count; };
long laxis_reader_layout_emit_model(void *,long,struct TypedSink *);
long laxis_layout_value_event(struct TypedSink *sink,long tag,long value) {
    if(sink->count==sink->capacity)return -1;
    sink->events[sink->count++]=(struct TypedEvent){tag,value};
    return 0;
}
static struct TypedEvent typed_events[8192];
static int projection_case(void) {
    const unsigned char document[]="[root -0x20 \"x\\n\\uD83D\\uDE00é\" [true false nil unit] . (tail)]";
    const struct TypedEvent expected[]={
        {1,0},{3,0},{5,'r'},{5,'o'},{5,'o'},{5,'t'},{7,0},{8,-32},
        {4,0},{6,'x'},{6,10},{6,0x1f600},{6,0xe9},{7,0},
        {1,0},{9,1},{9,0},{1,0},{2,0},{10,0},{2,0},
        {3,0},{5,'t'},{5,'a'},{5,'i'},{5,'l'},{7,0},{2,0}
    };
    CHECK(laxis_arena_init(arena,sizeof arena,4096,32768)==0);
    CHECK(laxis_layout_lex(document,sizeof document-1,events,32768)==sizeof document-1);
    struct Pack pack={document,events,sizeof document-1,tokens,32768,0,arena};
    CHECK(laxis_reader_pack_layout(&pack)==0);
    struct Cursor cursor={tokens,pack.count,0};
    long root=laxis_reader_layout_tree(arena,&cursor);
    CHECK(root>0);
    struct TypedSink sink={typed_events,8192,0};
    CHECK(laxis_reader_layout_emit_model(arena,root,&sink)==0);
    CHECK(sink.count==sizeof expected/sizeof expected[0]);
    CHECK(!memcmp(typed_events,expected,sizeof expected));
    sink.capacity=sink.count-1;sink.count=0;
    CHECK(laxis_reader_layout_emit_model(arena,root,&sink)==-1 && sink.count==sink.capacity);
    return 0;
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
static int fixture_write(int fd,const char *path,const char *bytes) {
    int file=openat(fd,path,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0600);
    if(file<0) return 0;
    size_t n=strlen(bytes);
    ssize_t written=write(file,bytes,n);
    return close(file)==0 && written==(ssize_t)n;
}
static int selection_case(struct Selection *ctx,long expected,const char *section) {
    long result=laxis_reader_layout_select(ctx);
    if(expected<0) return result==expected;
    if(result/65536!=expected) return 0;
    long doc=result%65536;
    struct View tag=laxis_arena_text_view(arena,laxis_arena_car(arena,doc));
    if(!tag.data || tag.size!=6 || memcmp(tag.data,"layout",6)) return 0;
    if(!section) return 1;
    long first=laxis_arena_car(arena,laxis_arena_cdr(arena,doc));
    struct View key=laxis_arena_text_view(arena,laxis_arena_car(arena,first));
    return key.data && key.size==strlen(section) && !memcmp(key.data,section,key.size);
}
static int frame_kind(long frame,long variant,const char *kind) {
    if(frame<=0 || frame/65536!=variant) return 0;
    long root=frame%65536;
    struct View tag=laxis_arena_text_view(arena,laxis_arena_car(arena,root));
    return tag.data && tag.size==strlen(kind) && !memcmp(tag.data,kind,tag.size);
}
static int json_wire(void) {
    unsigned char input[256],actual[1024],expect[1024];
    const unsigned char hex[]="0123456789abcdef";
    size_t n=0;
    expect[n++]='"';
    for (unsigned i=0;i<256;++i) {
        input[i]=(unsigned char)i;
        if(i<32) {
            memcpy(expect+n,"\\u00",4);
            n+=4;
            expect[n++]=hex[i>>4];
            expect[n++]=hex[i&15];
        } else {
            if(i=='"' || i=='\\') expect[n++]='\\';
            expect[n++]=(unsigned char)i;
        }
    }
    expect[n++]='"';
    memset(actual,0xff,sizeof actual);
    CHECK(laxis_arena_init(arena,sizeof arena,4096,32768)==0);
    long text=laxis_arena_text(arena,input,sizeof input);
    CHECK(text>0);
    struct Wire out={actual,n,0};
    CHECK(laxis_reader_studio_json_text(arena,text,&out)==0);
    CHECK(out.count==n && !memcmp(expect,actual,n) && actual[n]==0xff);
    out.capacity=n-1;out.count=0;
    memset(actual,0xff,sizeof actual);
    CHECK(laxis_reader_studio_json_text(arena,text,&out)==-1 && out.count==n-1 && actual[n-1]==0xff);
    out.capacity=sizeof actual;out.count=0;
    CHECK(laxis_reader_studio_json_text(arena,0,&out)==-1 && out.count==0);
    CHECK(laxis_reader_studio_json_text(arena,laxis_arena_text(arena,"",0),&out)==0);
    CHECK(out.count==2 && !memcmp(actual,"\"\"",2));
    return 0;
}
static int json_model(void) {
    unsigned char actual[32768];
    const char expected[]="[true,[\"col\",-9223372036854775808,9223372036854775807,false,[],\"x\\u000a\"],0]";
    CHECK(laxis_arena_init(arena,sizeof arena,4096,32768)==0);
    long roots[]={
        laxis_arena_text(arena,"col",3),
        laxis_arena_scalar(arena,3,INT64_MIN),
        laxis_arena_scalar(arena,3,INT64_MAX),
        laxis_arena_scalar(arena,4,0),
        0,
        laxis_arena_text(arena,"x\n",2)
    };
    long nested=0;
    for(size_t i=sizeof roots/sizeof roots[0];i>0;) {
        nested=laxis_arena_cons(arena,roots[--i],nested);
        CHECK(nested>0);
    }
    long root=laxis_arena_cons(arena,laxis_arena_scalar(arena,3,0),0);
    root=laxis_arena_cons(arena,nested,root);
    root=laxis_arena_cons(arena,laxis_arena_scalar(arena,4,1),root);
    struct Wire out={actual,sizeof actual,0};
    CHECK(laxis_reader_studio_json_model(arena,root,&out)==0);
    CHECK(out.count==sizeof expected-1 && !memcmp(actual,expected,out.count));
    out.count=0;out.capacity=sizeof expected-2;
    CHECK(laxis_reader_studio_json_model(arena,root,&out)==-1 && out.count==out.capacity);
    out.count=0;out.capacity=sizeof actual;
    CHECK(laxis_reader_studio_json_model(arena,4097,&out)==-1 && out.count==0);
    CHECK(laxis_arena_scalar(arena,4,2)==-1 && laxis_arena_scalar(arena,2,0)==-1);
    long improper=laxis_arena_cons(arena,root,roots[1]);
    out.count=0;
    CHECK(laxis_reader_studio_json_model(arena,improper,&out)==-1);
    for(int i=0;i<66;++i) {
        root=laxis_arena_cons(arena,root,0);
        CHECK(root>0);
    }
    out.count=0;
    CHECK(laxis_reader_studio_json_model(arena,root,&out)==-1);
    root=0;
    for(int i=0;i<3000;++i) {
        root=laxis_arena_cons(arena,roots[3],root);
        CHECK(root>0);
    }
    out.count=0;
    CHECK(laxis_reader_studio_json_model(arena,root,&out)==0 && out.count==18001);
    return 0;
}
#include "studio-startup-model.inc"
static int json_startup(void) {
    static unsigned char wire[65536];
    CHECK(laxis_arena_init(arena,sizeof arena,8192,65536)==0);
    long root=imported_startup_model();
    CHECK(root>0);
    struct Wire out={wire,sizeof wire,0};
    CHECK(laxis_reader_studio_json_model(arena,root,&out)==0);
    CHECK(out.count==sizeof expected_startup_model-1 && !memcmp(wire,expected_startup_model,out.count));
    return 0;
}
static int navigation(long doc) {
    unsigned char output[2048];
    struct Wire wire={output,sizeof output,0};
    long initial=laxis_reader_nav_state(2,0,3,0);
    CHECK(laxis_reader_nav_fragment(arena,doc,-60,initial,0,&wire)==0);
    CHECK(wire.count==sizeof expected_startup_navigation-1 &&
        !memcmp(output,expected_startup_navigation,wire.count));
#define TEXT(s) laxis_arena_text(arena,s,sizeof(s)-1)
#define PRESENT(s) (memmem(output,wire.count,s,sizeof(s)-1)!=NULL)
    long files=TEXT("adaptive-files"),editor=TEXT("adaptive-editor"),panel=TEXT("panel");
    long console=TEXT("Console"),terminal=TEXT("Terminal"),git=TEXT("Git"),llm=TEXT("ChatGPT");
    long state=laxis_reader_nav_dispatch(arena,initial,1,files,0);
    CHECK(state==laxis_reader_nav_state(1,1,3,0));
    CHECK(laxis_reader_nav_dispatch(arena,state,1,files,0)==initial);
    wire.count=0;
    CHECK(laxis_reader_nav_fragment(arena,doc,-60,state,0,&wire)==0);
    CHECK(PRESENT("\"selected\",\"\342\226\244\\u000aFiles\"") && PRESENT("\"panel\",\"</>\\u000aEditor\""));
    CHECK(laxis_reader_nav_dispatch(arena,state,1,editor,0)==laxis_reader_nav_state(2,1,3,0));
    CHECK(laxis_reader_nav_dispatch(arena,state,0,editor,0)==initial);
    state=laxis_reader_nav_dispatch(arena,initial,1,panel,console);
    CHECK(state==laxis_reader_nav_state(3,0,3,1) && laxis_reader_nav_effect(arena,panel,console)==0);
    wire.count=0;
    CHECK(laxis_reader_nav_fragment(arena,doc,-60,state,0,&wire)==0);
    CHECK(PRESENT("\"selected\",\"\316\273\342\200\272\\u000aConsole\""));
    state=laxis_reader_nav_dispatch(arena,initial,0,panel,terminal);
    CHECK(state==laxis_reader_nav_state(11,0,11,1) && laxis_reader_nav_effect(arena,panel,terminal)==3);
    wire.count=0;
    CHECK(laxis_reader_nav_fragment(arena,doc,-52,state,1,&wire)==0);
    CHECK(PRESENT("\"activity-rail\"") && PRESENT("\"selected\",\"\316\273\342\200\272\",\"panel\",\"Console\""));
    state=laxis_reader_nav_dispatch(arena,initial,1,panel,llm);
    CHECK(state==laxis_reader_nav_state(4,0,4,1) && laxis_reader_nav_effect(arena,panel,llm)==2);
    wire.count=0;
    CHECK(laxis_reader_nav_fragment(arena,doc,-60,state,0,&wire)==0);
    CHECK(PRESENT("\"selected\",\"\342\227\253\\u000aLLM\",\"panel\",\"ChatGPT\""));
    state=laxis_reader_nav_dispatch(arena,initial,1,panel,git);
    CHECK(state==laxis_reader_nav_state(6,0,6,1) && laxis_reader_nav_effect(arena,panel,git)==1);
    wire.count=0;
    CHECK(laxis_reader_nav_fragment(arena,doc,-60,state,0,&wire)==0);
    CHECK(PRESENT("\"selected\",\"\342\216\207\\u000aGit\",\"panel\",\"Git\""));
    CHECK(laxis_reader_nav_dispatch(arena,initial,1,panel,TEXT("unsupported"))==-1);
    CHECK(laxis_reader_nav_dispatch(arena,initial,1,TEXT("run-mode"),0)==-1);
#undef TEXT
#undef PRESENT
    return 0;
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
    CHECK(laxis_arena_init(arena,sizeof arena,8192,65536)==0);
    uint16_t deep[258];
    for(size_t i=0;i<258;++i) deep[i]=i<129?65534:65535;
    CHECK(parse(deep,258)==-1 && parse(deep+1,256)>0);
    uint16_t wide_tokens[1002];
    wide_tokens[0]=65534;wide_tokens[1001]=65535;
    for(size_t i=1;i<1001;++i) wide_tokens[i]=1;
    CHECK(laxis_arena_init(arena,sizeof arena,8192,65536)==0);
    CHECK(laxis_arena_text(arena,"x",1)==1);
    long wide_list=parse(wide_tokens,1002);
    for(size_t i=0;i<1000;++i) {
        CHECK(wide_list>0 && laxis_arena_car(arena,(size_t)wide_list)==1);
        wide_list=laxis_arena_cdr(arena,(size_t)wide_list);
    }
    CHECK(wide_list==0);
    CHECK(manifest_case("[lxd [kind layout] [name \"studio\"] [payload [layout [root []]]]]",0));
    CHECK(manifest_case("[lxd (kind layout] [name \"studio\"]]",-2));
    CHECK(manifest_case("([x)]",-2) && manifest_case("[[x])",-2));
    CHECK(manifest_case("(. (x))",-2) && manifest_case("(x . .)",-2));
    const char pair[]="[first . (second . nil)]";
    CHECK(laxis_layout_lex((const unsigned char*)pair,sizeof pair-1,events,32768)==sizeof pair-1);
    struct Pack dots={(const unsigned char*)pair,events,sizeof pair-1,tokens,32768,0,arena};
    CHECK(laxis_reader_pack_layout(&dots)==0);
    long pair_root=parse(tokens,dots.count);
    CHECK(pair_root>0);
    struct View first=laxis_arena_text_view(arena,laxis_arena_car(arena,pair_root));
    CHECK(first.size==5 && !memcmp(first.data,"first",5));
    long tail=laxis_arena_cdr(arena,pair_root);
    struct View second=laxis_arena_text_view(arena,laxis_arena_car(arena,tail));
    CHECK(second.size==6 && !memcmp(second.data,"second",6) && laxis_arena_cdr(arena,tail)==0);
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
    // Actual disk selection, with separate immutable embedded fallback bytes.
    FILE *asset=fopen("embedded-layout","rb");
    CHECK(asset);
    size_t fallback_size=fread(fallback,1,sizeof fallback,asset);
    CHECK(feof(asset) && !ferror(asset) && fclose(asset)==0 && fallback_size>0);
    int cold=open("cold",O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    int custom=open("custom",O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    CHECK(cold>=0 && custom>=0);
    struct Selection selection={cold,source,events,tokens,arena,fallback,fallback_size,{0}};
    CHECK(selection_case(&selection,3,"styles"));
    CHECK(faccessat(cold,"ide",F_OK,0)!=0);
    long doc=laxis_reader_layout_select(&selection);
    CHECK(doc>0 && navigation(doc)==0);
    unsigned char toolbar[1024];
    struct Wire toolbar_out={toolbar,sizeof toolbar,0};
    long workspace_name=laxis_arena_text(arena,"",0);
    CHECK(workspace_name>0);
    CHECK(laxis_reader_studio_toolbar(arena,doc,-56,workspace_name,&toolbar_out)==0);
    CHECK(toolbar_out.count==sizeof expected_startup_toolbar-1 &&
        !memcmp(toolbar,expected_startup_toolbar,toolbar_out.count));
    long user_name=laxis_arena_text(arena,"Custom",6);
    CHECK(user_name>0);
    toolbar_out.count=0;
    CHECK(laxis_reader_studio_toolbar(arena,doc,-48,user_name,&toolbar_out)==0);
    CHECK(memmem(toolbar,toolbar_out.count,"LAXIS Studio / Custom",21)!=NULL);
    toolbar_out.count=0;toolbar_out.capacity=16;
    CHECK(laxis_reader_studio_toolbar(arena,doc,-48,user_name,&toolbar_out)==-1 && toolbar_out.count<=16);
    toolbar_out.capacity=sizeof toolbar;toolbar_out.count=0;
    CHECK(laxis_reader_studio_toolbar(arena,doc,0,user_name,&toolbar_out)==-1 && toolbar_out.count==0);

    long compact=laxis_reader_viewport_start(arena,doc,599,480,-1);
    long wide=laxis_reader_viewport_resize(arena,doc,compact,600,480,-1);
    long expanded=laxis_reader_viewport_resize(arena,doc,wide,840,480,-1);
    CHECK(frame_kind(compact,1,"col"));
    CHECK(frame_kind(wide,2,"col"));
    CHECK(frame_kind(expanded,3,"col"));
    CHECK(compact%65536!=wide%65536 && wide%65536!=expanded%65536);
    CHECK(laxis_reader_viewport_resize(arena,doc,expanded,840,479,-1)==wide);
    CHECK(laxis_reader_viewport_resize(arena,doc,wide,0,800,-1)==wide);
    CHECK(laxis_reader_viewport_resize(arena,doc,wide,1000,0,-1)==wide);
    CHECK(laxis_reader_viewport_resize(arena,doc,wide,1600,1200,1)==compact);
    CHECK(laxis_reader_viewport_start(arena,doc,390,800,3)==expanded);
    CHECK(laxis_reader_viewport_start(arena,doc,1600,0,-1)==compact);
    CHECK(frame_kind(laxis_reader_viewport_start(arena,doc,1600,1200,0),0,"col"));
    CHECK(laxis_reader_viewport_start(arena,-1,1600,1200,-1)==-1);

    selection.fd=custom;
    CHECK(fixture_write(custom,"ide/layout.lxd",NODES("(part 1 editor)","")));
    CHECK(selection_case(&selection,2,"root"));
    CHECK(fixture_write(custom,"ide/layout-active.lxd",NODES("(part 1 editor)","")));
    CHECK(selection_case(&selection,1,"root"));
    long legacy=laxis_reader_layout_select(&selection);
    CHECK(frame_kind(laxis_reader_viewport_start(arena,legacy,1600,1200,3),0,"part"));
    CHECK(laxis_reader_studio_toolbar(arena,legacy,-48,0,&toolbar_out)==-1 && toolbar_out.count==0);
    CHECK(unlinkat(custom,"ide/layout-active.lxd",0)==0);
    CHECK(fixture_write(custom,"ide/layout-active.lxd",
        NODES("(part 1 editor)","(toolbar (row 1 (col 1 (label 1 \"heading\" \"\\u00e9 \\u20ac \\ud83d\\ude00\\n\")) (field 1 \"Find\" \"search\") (button -48 \"panel\" \"Build\" \"\\u0062uild\" \"x\")))")));
    doc=laxis_reader_layout_select(&selection);
    CHECK(doc>0);
    CHECK(laxis_reader_studio_toolbar(arena,doc,-48,0,&toolbar_out)==0);
    const char custom_toolbar[]="[\"row\",-48,\"toolbar\",\"\",\"\",\"\",[[\"col\",1,\"panel\",\"\",\"\",\"\",[[\"label\",1,\"heading\",\"\303\251 \342\202\254 \360\237\230\200\\u000a\",\"\",\"\",[]]]],[\"field\",1,\"panel\",\"Find\",\"search\",\"\",[]],[\"button\",-48,\"panel\",\"Build\",\"build\",\"x\",[]]]]";
    CHECK(toolbar_out.count==sizeof custom_toolbar-1 && !memcmp(toolbar,custom_toolbar,toolbar_out.count));
    CHECK(unlinkat(custom,"ide/layout-active.lxd",0)==0);
    CHECK(fixture_write(custom,"ide/layout-active.lxd",NODES("(part 1 editor)","(toolbar (part 1 theme))")));
    doc=laxis_reader_layout_select(&selection);
    CHECK(doc>0);
    toolbar_out.count=0;
    CHECK(laxis_reader_studio_toolbar(arena,doc,-48,0,&toolbar_out)==-1);


    CHECK(unlinkat(custom,"ide/layout-active.lxd",0)==0);
    CHECK(fixture_write(custom,"ide/layout-active.lxd","(broken"));
    CHECK(selection_case(&selection,4,"styles"));
    CHECK(laxis_startup_layout_read(custom,source,sizeof source)==7 && !memcmp(source,"(broken",7));
    CHECK(unlinkat(custom,"ide/layout-active.lxd",0)==0);
    CHECK(symlinkat("layout.lxd",custom,"ide/layout-active.lxd")==0);
    CHECK(selection_case(&selection,4,"styles"));
    CHECK(unlinkat(custom,"ide/layout-active.lxd",0)==0);
    CHECK(unlinkat(custom,"ide/layout.lxd",0)==0);
    CHECK(fixture_write(custom,"ide/layout.lxd","(broken"));
    CHECK(selection_case(&selection,3,"styles"));
    selection.fallback_size=1;
    CHECK(selection_case(&selection,-1,NULL));
    CHECK(close(custom)==0 && close(cold)==0);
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
    CHECK(json_wire()==0 && json_model()==0 && json_startup()==0);
    CHECK(projection_case()==0);
    return 0;
}
