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
extern int64_t laxis_reader_native_source_string(struct laxis_environment *,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_native_source_spans(struct laxis_environment *,int64_t);
extern int64_t laxis_reader_native_source_forms(struct laxis_environment *,int64_t);
extern int64_t laxis_reader_native_wiki_lower(struct laxis_environment *,int64_t);
extern int64_t laxis_reader_native_wiki_words(struct laxis_environment *,int64_t);
extern int64_t laxis_reader_native_wiki_term_p(struct laxis_environment *,int64_t);
extern int64_t laxis_reader_native_dictionary_from_pairs(struct laxis_environment *,int64_t);
extern int64_t laxis_reader_native_dictionary_get(struct laxis_environment *,int64_t,int64_t);
extern int64_t laxis_reader_native_dictionary_get_default(struct laxis_environment *,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_native_dictionary_contains(struct laxis_environment *,int64_t,int64_t);
extern int64_t laxis_native_startup_pair(struct laxis_environment *,int64_t,int64_t);
extern int64_t laxis_arena_scalar_payload(void *,int64_t);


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

static int64_t text_value(const char *text) {
    const int64_t value=laxis_arena_text(memory,(const unsigned char *)text,(int64_t)strlen(text));
    CHECK(value>0);
    return value;
}

static void check_source_strings(void) {
    const char *input=";before \"line\nπ 🌍\\b\\r\\t\\f\\n\\\"\\\\\\u2603\\uD83C\\uDF0D\\U0001f600\\u0000\" after";
    const char expected[]="line\nπ 🌍\b\r\t\f\n\"\\☃🌍😀\0";
    const int64_t begin=(int64_t)(strchr(input,'"')-input);
    const int64_t end=(int64_t)(strrchr(input,'"')-input)+1;
    const int64_t source=text_value(input);
    const int64_t decoded=laxis_reader_native_source_string(&env,source,begin,end);
    const struct text_view result=laxis_arena_text_view(memory,decoded);
    CHECK(decoded>0 && result.data && result.length==sizeof expected-1);
    CHECK(memcmp(result.data,expected,sizeof expected-1)==0);
    CHECK(laxis_reader_native_source_string(&env,source,-1,end)==-52);
    CHECK(laxis_reader_native_source_string(&env,source,begin,INT64_MIN)==-52);
    CHECK(laxis_reader_native_source_string(&env,source,begin,end+7)==-52);
    CHECK(laxis_reader_native_source_string(&env,source,begin,end-1)==-52);
    const int64_t empty=laxis_reader_native_source_string(&env,text_value("\"\""),0,2);
    CHECK(empty>0 && laxis_arena_text_view(memory,empty).length==0);
    const char *invalid[]={"\"\\/\"", "\"\\uD800\"", "\"\\uDC00\"",
        "\"\\U00110000\"", "\"\\uD800\\u2603\"", "\"\xc0\xaf\"", "\"one\" \"two\"",
        "\"\\\""};
    for (size_t i=0;i<sizeof invalid/sizeof *invalid;++i) {
        const int64_t value=text_value(invalid[i]);
        const uint64_t before=((const uint64_t *)memory)[0];
        CHECK(laxis_reader_native_source_string(&env,value,0,(int64_t)strlen(invalid[i]))==-52);
        CHECK(((const uint64_t *)memory)[0]==before);
    }
    puts("PASS: compiler strings decode LAXIS escapes and publish only complete values");
}

static void check_source_spans(void) {
    const char *input="; comment \r\n(defn π (x) x)\n'(1 . two)\n[false \"a\\u2603\"]\n";
    const char *forms[]={"(defn π (x) x)","'(1 . two)","[false \"a\\u2603\"]"};
    const int64_t result=laxis_reader_native_source_spans(&env,text_value(input));
    CHECK(result>0 && laxis_arena_scalar_payload(memory,nth(result,0))==1);
    int64_t spans=nth(result,1);
    for (size_t i=0;i<sizeof forms/sizeof *forms;++i) {
        const int64_t span=laxis_arena_car(memory,spans);
        const int64_t begin=(int64_t)(strstr(input,forms[i])-input);
        CHECK(laxis_arena_scalar_payload(memory,nth(span,0))==begin);
        CHECK(laxis_arena_scalar_payload(memory,nth(span,1))==begin+(int64_t)strlen(forms[i]));
        spans=laxis_arena_cdr(memory,spans);
    }
    CHECK(spans==0);
    const int64_t empty=laxis_reader_native_source_spans(&env,text_value("; comment only"));
    CHECK(empty>0 && laxis_arena_scalar_payload(memory,nth(empty,0))==1 && nth(empty,1)==0);
    const char *bad[]={"(good)\n[bad)","(good)\n#@unknown 42","(good)\n(1 . 2 3)"};
    for (size_t i=0;i<sizeof bad/sizeof *bad;++i) {
        const int64_t value=laxis_reader_native_source_spans(&env,text_value(bad[i]));
        CHECK(value>0 && laxis_arena_scalar_payload(memory,nth(value,0))==0);
        CHECK(laxis_arena_scalar_payload(memory,nth(value,1))==7);
    }
    const char *bad_utf8[]={
        "(good)\n\x80", "(good)\n\xc0\xaf", "(good)\n\xe2\x82",
        "(good)\n\xed\xa0\x80", "(good)\n\xf4\x90\x80\x80",
        "; valid π\x80", "\"valid π\x80\""
    };
    const int64_t bad_utf8_offsets[]={7,7,7,7,7,10,9};
    for (size_t i=0;i<sizeof bad_utf8/sizeof *bad_utf8;++i) {
        const int64_t value=laxis_reader_native_source_spans(&env,text_value(bad_utf8[i]));
        CHECK(value>0 && laxis_arena_scalar_payload(memory,nth(value,0))==0);
        CHECK(laxis_arena_scalar_payload(memory,nth(value,1))==bad_utf8_offsets[i]);
    }
    char many[2*1025+1];
    for (size_t i=0;i<(sizeof many-1)/2;++i) { many[i*2]='1'; many[i*2+1]=' '; }
    many[sizeof many-1]='\0';
    CHECK(laxis_reader_native_source_spans(&env,text_value(many))==-53);
    puts("PASS: compiler form spans preserve exact source bytes and reject incomplete input atomically");
}

static void check_source_forms(void) {
    const char *source="; heading\n'(foo 42 . bar) [true false unit nil \"x\\n\"] `x ,x ,@x -0x10";
    int64_t result=laxis_reader_native_source_forms(&env,text_value(source));
    CHECK(result>0 && laxis_arena_scalar_payload(memory,nth(result,0))==1);
    int64_t rows=nth(result,1), row=laxis_arena_car(memory,rows);
    CHECK(laxis_arena_scalar_payload(memory,nth(row,0))==10);
    int64_t quote=nth(row,2);
    CHECK(matches(laxis_arena_symbol_view(memory,nth(quote,0)),"quote"));
    int64_t inner=nth(quote,1);
    CHECK(matches(laxis_arena_symbol_view(memory,nth(inner,0)),"foo"));
    CHECK(laxis_arena_scalar_payload(memory,nth(inner,1))==42);
    CHECK(matches(laxis_arena_symbol_view(memory,laxis_arena_cdr(memory,laxis_arena_cdr(memory,inner))),"bar"));
    rows=laxis_arena_cdr(memory,rows); row=laxis_arena_car(memory,rows);
    int64_t values=nth(row,2);
    CHECK(laxis_arena_kind(memory,nth(values,0))==4 && laxis_arena_scalar_payload(memory,nth(values,0))==1);
    CHECK(laxis_arena_kind(memory,nth(values,1))==4 && laxis_arena_scalar_payload(memory,nth(values,1))==0);
    CHECK(laxis_arena_kind(memory,nth(values,2))==14 && nth(values,3)==0);
    CHECK(matches(laxis_arena_text_view(memory,nth(values,4)),"x\n"));
    const char *prefixes[]={"quasiquote","unquote","unquote-splicing"};
    for (unsigned i=0;i<3;i++) { rows=laxis_arena_cdr(memory,rows); row=laxis_arena_car(memory,rows);
        CHECK(matches(laxis_arena_symbol_view(memory,nth(nth(row,2),0)),prefixes[i])); }
    rows=laxis_arena_cdr(memory,rows); row=laxis_arena_car(memory,rows);
    CHECK(laxis_arena_scalar_payload(memory,nth(row,2))==-16);
    CHECK(laxis_arena_cdr(memory,rows)==0);
    result=laxis_reader_native_source_forms(&env,text_value("same same -9223372036854775808 9223372036854775807"));
    CHECK(result>0 && laxis_arena_scalar_payload(memory,nth(result,0))==1);
    rows=nth(result,1); int64_t first=nth(laxis_arena_car(memory,rows),2);
    rows=laxis_arena_cdr(memory,rows);
    CHECK(first==nth(laxis_arena_car(memory,rows),2));
    rows=laxis_arena_cdr(memory,rows);
    CHECK(laxis_arena_scalar_payload(memory,nth(laxis_arena_car(memory,rows),2))==INT64_MIN);
    rows=laxis_arena_cdr(memory,rows);
    CHECK(laxis_arena_scalar_payload(memory,nth(laxis_arena_car(memory,rows),2))==INT64_MAX);
    result=laxis_reader_native_source_forms(&env,text_value("123 1.5"));
    CHECK(result>0 && laxis_arena_scalar_payload(memory,nth(result,0))==0);
    CHECK(laxis_arena_scalar_payload(memory,nth(result,1))==4);
    result=laxis_reader_native_source_forms(&env,text_value("(ok) (bad"));
    CHECK(result>0 && laxis_arena_scalar_payload(memory,nth(result,0))==0);
    CHECK(laxis_arena_scalar_payload(memory,nth(result,1))==5);
    puts("PASS: native source forms materialize source ranges, datums and explicit unsupported errors");
}

int main(int argc,char **argv) {
    CHECK(argc==3);
    CHECK(laxis_arena_init(memory,sizeof memory,8192,1048576)==0);
    CHECK(laxis_environment_init(&env,memory,frames,16,rows,256)==0);
    check_source_spans();
    check_source_strings();
    check_source_forms();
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
        const int64_t records=nth(nth(value,3),1);
        if (i==2) {
            for (int64_t tail=records;tail;tail=laxis_arena_cdr(memory,tail)) {
                const int64_t term=laxis_arena_car(memory,laxis_arena_car(memory,tail));
                const int64_t valid=laxis_reader_native_wiki_term_p(&env,term);
                if (valid<1 || !laxis_arena_scalar_payload(memory,valid)) {
                    const struct text_view name=laxis_arena_text_view(memory,term);
                    fprintf(stderr,"Unexpected term result for %.*s\n",(int)name.length,name.data);
                    CHECK(0);
                }
            }
        }
        const int64_t dictionary=laxis_reader_native_dictionary_from_pairs(&env,records);
        CHECK(dictionary>0);
        const int64_t entry=laxis_arena_car(memory,records);
        const int64_t key=laxis_arena_car(memory,entry);
        const int64_t queried=i==1 ? key
            : laxis_arena_text(memory,(const unsigned char *)"array",5);
        CHECK(queried>0 && laxis_reader_native_dictionary_get(&env,dictionary,queried)==
              laxis_arena_cdr(memory,entry));
        const int64_t present=laxis_reader_native_dictionary_contains(&env,dictionary,queried);
        CHECK(present>0 && laxis_arena_scalar_payload(memory,present)==1);
        const unsigned char missing[]="this-is-not-a-wiki-term";
        const int64_t absent=laxis_arena_text(memory,missing,sizeof(missing)-1);
        CHECK(laxis_reader_native_dictionary_get(&env,dictionary,absent)==0);
        CHECK(laxis_reader_native_dictionary_get_default(&env,dictionary,absent,key)==key);
        const int64_t duplicate=laxis_native_startup_pair(&env,entry,
            laxis_native_startup_pair(&env,entry,0));
        CHECK(laxis_reader_native_dictionary_from_pairs(&env,duplicate)<0);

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
    const unsigned char mixed[]="LAxIS É Λ";
    const int64_t mixed_source=laxis_arena_text(memory,mixed,sizeof(mixed)-1);
    const int64_t lowered=laxis_reader_native_wiki_lower(&env,mixed_source);
    CHECK(lowered>0 && matches(laxis_arena_text_view(memory,lowered),"laxis É Λ"));
    CHECK(laxis_reader_native_wiki_lower(&env,lowered)==lowered);
    const unsigned char malformed_utf8[]={0xC0,0x80};
    const int64_t bad_text=laxis_arena_text(memory,malformed_utf8,sizeof(malformed_utf8));
    CHECK(laxis_reader_native_wiki_lower(&env,bad_text)<0);
    const char *test_terms[]={"a b","a  b","A","[]"," é","é","a.b","a ","","kind?"};
    const int expected[]={1,0,0,1,0,1,0,0,0,1};
    for (size_t i=0;i<sizeof expected/sizeof *expected;++i) {
        const int64_t text=laxis_arena_text(memory,(const unsigned char *)test_terms[i],(int64_t)strlen(test_terms[i]));
        const int64_t valid=laxis_reader_native_wiki_term_p(&env,text);
        CHECK(valid>0 && laxis_arena_scalar_payload(memory,valid)==expected[i]);
    }
    const unsigned char query[]=" (IF?) +É, A/B.";
    const int64_t source_query=laxis_arena_text(memory,query,sizeof(query)-1);
    const int64_t tokens=laxis_reader_native_wiki_words(&env,source_query);
    CHECK(pair_count(tokens)==3);
    CHECK(matches(laxis_arena_text_view(memory,nth(tokens,0)),"if?"));
    CHECK(matches(laxis_arena_text_view(memory,nth(tokens,1)),"+É"));
    CHECK(matches(laxis_arena_text_view(memory,nth(tokens,2)),"a/b"));
    CHECK(laxis_reader_native_wiki_words(&env,bad_text)<0);
    puts("PASS: ARM64 decodes and indexes both real Wiki catalogues without evaluating them");
    return 0;
}
