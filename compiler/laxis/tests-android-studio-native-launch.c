#include "studio-launch.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

struct text_view { const unsigned char *data; uint64_t length; };
extern struct text_view laxis_arena_symbol_view(void*,int64_t);
extern struct text_view laxis_arena_text_view(void*,int64_t);
extern int64_t laxis_arena_text(void*,const unsigned char*,int64_t);
extern int64_t laxis_native_layout_preferences(struct laxis_environment*,int64_t);
extern int64_t laxis_native_layout_preference_values(struct laxis_environment*,int64_t);
extern int64_t laxis_native_layout_panel_values(struct laxis_environment*,int64_t);
extern int64_t laxis_native_studio_workspace_read(struct laxis_environment*,int64_t);
extern int64_t laxis_app_arena_init(void *,size_t,size_t,size_t);
extern int64_t laxis_arena_kind(void *,int64_t);
extern int64_t laxis_arena_car(void*,int64_t);
extern int64_t laxis_arena_cdr(void*,int64_t);
extern int64_t laxis_arena_scalar_payload(void*,int64_t);
extern struct laxis_studio_text laxis_aot_studio_wiki_source_view(int64_t);
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d\n",__LINE__); exit(1); } } while (0)
enum { STUDIO_TEST_SLOTS=16384, STUDIO_TEST_TEXT=1048576 };
static _Alignas(8) unsigned char memory[32+STUDIO_TEST_SLOTS*32+STUDIO_TEST_TEXT];
static struct laxis_environment env;
static struct laxis_scope_frame frames[16];
static struct laxis_scope_row rows[256];
static struct laxis_timer_session session;
static struct laxis_timer_entry timers[4];
static struct laxis_event_entry events[4];

static struct laxis_studio_text str(const char *text) {
    return (struct laxis_studio_text){(const unsigned char*)text,(int64_t)strlen(text)};
}

static void expect_text(int64_t handle,const char *expected) {
    const struct text_view view=laxis_arena_text_view(memory,handle);
    if (!view.data || view.length!=strlen(expected) || memcmp(view.data,expected,view.length)) {
        fprintf(stderr,"Expected text <%s>, got handle %lld: <%.*s>\n",expected,(long long)handle,
            view.length<160 ? (int)view.length : 160,view.data ? (const char*)view.data : "");
        exit(1);
    }
}

static int64_t layout_payload(int64_t reply,int success) {
    CHECK(reply>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,reply))==success);
    const int64_t tail=laxis_arena_cdr(memory,reply);
    CHECK(tail>0 && laxis_arena_cdr(memory,tail)==0);
    return laxis_arena_car(memory,tail);
}

static void expect_symbol(int64_t value,const char *name) {
    const struct text_view v=laxis_arena_symbol_view(memory,value);
    CHECK(v.data && v.length==strlen(name) && !memcmp(v.data,name,v.length));
}

static int provide_memory;
int laxis_platform_read_memory(int64_t values[6]) {
    const int64_t sample[]={1048575,3145728,4194305,5242880,6291456,1};
    if (!provide_memory) return 0;
    memcpy(values,sample,sizeof sample);
    return 1;
}

static int ui_actions_test(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-file-menu"),empty,empty);
    const char *menu[]={"choose","Project & Files","file-command"};
    for (size_t i=0;i<sizeof menu/sizeof *menu;++i) {
        expect_text(laxis_arena_car(memory,reply),menu[i]);
        reply=laxis_arena_cdr(memory,reply);
    }
    int64_t rows=laxis_arena_car(memory,reply);
    expect_text(laxis_arena_car(memory,laxis_arena_car(memory,rows)),"SAVE");
    int row_count=1;
    while (laxis_arena_cdr(memory,rows)>0) { rows=laxis_arena_cdr(memory,rows); ++row_count; }
    CHECK(row_count==24);
    expect_text(laxis_arena_car(memory,laxis_arena_car(memory,rows)),"Close current tab");
    reply=laxis_studio_dispatch(&env,fd,str("ui-prompt"),str("8"),empty);
    const char *prompt[]={"prompt","Go to line","Line number","editor-line-value","8"};
    for (size_t i=0;i<sizeof prompt/sizeof *prompt;++i) {
        expect_text(laxis_arena_car(memory,reply),prompt[i]);
        reply=laxis_arena_cdr(memory,reply);
    }
    CHECK(reply==0);
    const int64_t line=laxis_studio_dispatch(&env,fd,str("ui-line"),str(" #x20 ; comment"),empty);
    CHECK(laxis_arena_scalar_payload(memory,line)==32);
    const char *invalid[]={"0","-1","1.5","2 3","9223372036854775808"};
    for (size_t i=0;i<sizeof invalid/sizeof *invalid;++i) {
        const int64_t value=laxis_studio_dispatch(&env,fd,str("ui-line"),str(invalid[i]),empty);
        CHECK(value>0 && laxis_arena_scalar_payload(memory,value)==0);
    }
    provide_memory=1;
    expect_text(laxis_studio_dispatch(&env,fd,str("ui-memory"),empty,empty),
        "Java heap in use: 0 MiB\nJava heap limit: 3 MiB\nNative heap allocated: 4 MiB\nProcess PSS: 5 MiB"
        "\nSystem memory available: 6 MiB\nSystem low memory: yes\n\nFigures overlap. Android can reclaim the app before the heap limit.");
    provide_memory=0;
    expect_text(laxis_studio_dispatch(&env,fd,str("ui-memory"),empty,empty),
        "Memory information is unavailable: Android memory service is unavailable");
    puts("PASS: compiled memory report formats Android counters and handles a missing platform provider");
    reply=laxis_studio_dispatch(&env,fd,str("ui-projects"),empty,empty);
    if (reply<0) fprintf(stderr,"Project picker returned %lld\n",(long long)reply);
    CHECK(reply>0);
    const char *chooser[]={"choose","Open workspace project","switch-project"};
    for (size_t i=0;i<sizeof chooser/sizeof *chooser;++i) {
        expect_text(laxis_arena_car(memory,reply),chooser[i]);
        reply=laxis_arena_cdr(memory,reply);
    }
    const int64_t choices=laxis_arena_car(memory,reply);
    const int64_t row=laxis_arena_car(memory,choices);
    expect_text(laxis_arena_car(memory,row),"good-project");
    expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,row)),"good-project");
    CHECK(laxis_arena_cdr(memory,choices)==0);
    puts("PASS: native project picker includes valid manifests and excludes invalid versions and symlink source paths");
    const char *pickers[][5]={
        {"open","Open workspace file","open","src/lib/picker-module.lxs",""},
        {"entry","Select APK entry file","select-entry","tests/picker-test.lxs",""},
        {"library","Select library to build","build-selected","src/lib/picker-module.lxs","src/lib/"},
        {"test","Select test file","test-selected","tests/picker-test.lxs","tests/"}
    };
    for (size_t i=0;i<sizeof pickers/sizeof *pickers;++i) {
        reply=laxis_studio_dispatch(&env,fd,str("ui-source-picker"),str(pickers[i][0]),empty);
        if (reply<0) fprintf(stderr,"Source picker %s returned %lld (slots=%llu, text=%llu)\n",
            pickers[i][0],(long long)reply,(unsigned long long)((const uint64_t *)memory)[0],
            (unsigned long long)((const uint64_t *)memory)[2]);
        CHECK(reply>0);
        expect_text(laxis_arena_car(memory,reply),"choose");
        reply=laxis_arena_cdr(memory,reply);
        expect_text(laxis_arena_car(memory,reply),pickers[i][1]);
        reply=laxis_arena_cdr(memory,reply);
        expect_text(laxis_arena_car(memory,reply),pickers[i][2]);
        int64_t rows=laxis_arena_car(memory,laxis_arena_cdr(memory,reply));
        const size_t prefix=strlen(pickers[i][4]), expected=strlen(pickers[i][3]);
        int found=0;
        while (rows>0) {
            const int64_t choice=laxis_arena_car(memory,rows);
            const int64_t path=laxis_arena_car(memory,laxis_arena_cdr(memory,choice));
            const struct text_view v=laxis_arena_text_view(memory,path);
            CHECK(v.data && v.length>=prefix && !memcmp(v.data,pickers[i][4],prefix));
            CHECK(v.length<9 || memcmp(v.data,"projects/",9));
            if (v.length==expected && !memcmp(v.data,pickers[i][3],expected)) found=1;
            rows=laxis_arena_cdr(memory,rows);
        }
        CHECK(found && rows==0);
    }
    puts("PASS: all four native source pickers preserve their scopes and action tags");
    const char *imports[][3]={
        {"picker-import.lxs\n(def imported 42)", "Imported src/picker-import.lxs", "(def imported 42)"},
        {"picker-import.lxs\n(def imported 99)", "Import refused: file already exists: src/picker-import.lxs", "(def imported 42)"},
        {"../outside.lxs\n(def imported 99)", "Invalid imported filename", "(def imported 42)"}
    };
    for (size_t i=0;i<sizeof imports/sizeof *imports;++i) {
        reply=laxis_studio_dispatch(&env,fd,str("ui-import"),str(imports[i][0]),empty);
        CHECK(reply>0);
        expect_text(laxis_arena_car(memory,reply),imports[i][1]);
        reply=laxis_arena_cdr(memory,reply);
        expect_text(laxis_arena_car(memory,reply),"src/picker-import.lxs");
        reply=laxis_arena_cdr(memory,reply);
        expect_text(laxis_arena_car(memory,reply),imports[i][2]);
    }
    puts("PASS: native document import opens new files and refuses duplicates and path traversal");
    puts("PASS: native file menu, prompt and positive line-number behavior preserve their existing request shapes");
    return 0;
}

static int stock_test_dispatch(int fd,int stale) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-stock-test"),empty,empty);
    if (reply<0) fprintf(stderr,"Stock test action returned %lld\n",(long long)reply);
    CHECK(reply>0);
    expect_text(laxis_arena_car(memory,reply),stale ?
        "FAIL tests/core.lxs\nBundled native test image is unavailable or out of date." :
        "PASS tests/core.lxs\ntrue");
    reply=laxis_arena_cdr(memory,reply);
    expect_text(laxis_arena_car(memory,reply),stale ? "Test failed" : "Test passed");
    reply=laxis_arena_cdr(memory,reply);
    expect_text(laxis_arena_car(memory,reply),"Tests");
    CHECK(laxis_timer_clock_value(&session.timers)==0);
    puts(stale ? "PASS: Studio does not run the bundled image after its dependency changes" :
        "PASS: the compiled Studio test action runs the exact bundled test image");
    return 0;
}

static int scalar_ir_dispatch(int fd,const char *kind) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-scalar-ir"),str(kind),empty);
    if (reply<0) fprintf(stderr,"Scalar IR preview returned %lld\n",(long long)reply);
    CHECK(reply>0);
    const int64_t success=laxis_arena_car(memory,reply);
    CHECK(laxis_arena_kind(memory,success)==4);
    reply=laxis_arena_cdr(memory,reply);
    if (!strcmp(kind,"invalid") || !strcmp(kind,"duplicate")) {
        CHECK(laxis_arena_scalar_payload(memory,success)==0);
        expect_text(laxis_arena_car(memory,reply),!strcmp(kind,"duplicate") ?
            "Expected a distinct ordinary :i64 parameter" : "native operand type mismatch");
    } else {
        CHECK(laxis_arena_scalar_payload(memory,success)==1);
        expect_symbol(laxis_arena_car(memory,reply),":i64");
        const int64_t code=laxis_arena_car(memory,laxis_arena_cdr(memory,reply));
        const struct text_view assembly=laxis_arena_text_view(memory,code);
        CHECK(assembly.data && assembly.length>0);
        CHECK(fwrite(assembly.data,1,(size_t)assembly.length,stdout)==assembly.length);
    }
    return 0;
}

static int file_build_dispatch(int fd,int rejected) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-file-build"),empty,empty);
    if (reply<0) fprintf(stderr,"File build action returned %lld\n",(long long)reply);
    CHECK(reply>0);
    expect_text(laxis_arena_car(memory,reply),rejected ?
        "Native ARM64 assembly preview (not linked).\n  FAIL src/scalar-preview.lxs — Form 2 at byte 44: Unsupported scalar IR operation\n" :
        "Native ARM64 assembly preview (not linked).\n  PASS src/scalar-preview.lxs -> build-asm/src/scalar-preview.lxs/module.S\n");
    reply=laxis_arena_cdr(memory,reply);
    expect_text(laxis_arena_car(memory,reply),rejected ? "Native assembly incomplete" : "ARM64 assembly written (unlinked)");
    reply=laxis_arena_cdr(memory,reply);
    expect_text(laxis_arena_car(memory,reply),"Output");
    return 0;
}

static int pin_chat_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    for (int i=0;i<3;i++) {
        const int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-pin-chat"),empty,empty);
        CHECK(reply>0);
        const int64_t pinned=laxis_arena_car(memory,reply);
        CHECK(laxis_arena_kind(memory,pinned)==4);
        CHECK(laxis_arena_scalar_payload(memory,pinned)==(i!=1));
        const int64_t tail=laxis_arena_cdr(memory,reply);
        const int64_t opened=laxis_arena_car(memory,tail);
        CHECK(laxis_arena_kind(memory,opened)==4 && laxis_arena_scalar_payload(memory,opened)==1);
        int64_t action=laxis_arena_car(memory,laxis_arena_cdr(memory,tail));
        if (i==0) {
            expect_text(laxis_arena_car(memory,action),"chat-status");
            action=laxis_arena_cdr(memory,action);
            expect_text(laxis_arena_car(memory,action),"");
            const int64_t use_shell=laxis_arena_car(memory,laxis_arena_cdr(memory,action));
            CHECK(laxis_arena_kind(memory,use_shell)==4 && laxis_arena_scalar_payload(memory,use_shell)==0);
        } else CHECK(action==0);
    }
    puts("PASS: native chat pinning requests status once per Studio session");
    return 0;
}

static int scalar_run_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const char *programs[]={"(- (* (+ 5 7) (- 9 2)) (* -3 2))",
        "(+ 9223372036854775807 1)","(- 4 4)","(defn func ((x :i64)) :i64 (+ x 1))"};
    const char *results[]={"\n90\n","\n-9223372036854775808\n","\n0\n",
        "\nNative Run needs a closed i64 expression, not a function definition\n"};
    for (size_t i=0;i<sizeof programs/sizeof *programs;++i) {
        int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-scalar-run"),str(programs[i]),empty);
        if (reply<0) fprintf(stderr,"Scalar Run returned %lld\n",(long long)reply);
        CHECK(reply>0);
        const struct text_view log=laxis_arena_text_view(memory,laxis_arena_car(memory,reply));
        const size_t size=strlen(results[i]);
        CHECK(log.data && log.length>=size && !memcmp(log.data+log.length-size,results[i],size));
        reply=laxis_arena_cdr(memory,reply);
        expect_text(laxis_arena_car(memory,reply),i==3 ? "Native Run failed" : "Native Run succeeded");
        reply=laxis_arena_cdr(memory,reply);
        expect_text(laxis_arena_car(memory,reply),i==3 ? "Problems" : "Console");
    }
    CHECK(laxis_studio_dispatch(&env,fd,str("ui-scalar-run-reject-words"),empty,empty)==-52);
    puts("PASS: Studio Run executes checked ARM64 instructions and refuses invalid or non-scalar input");
    return 0;
}

static int project_profile_dispatch(int fd,int existing) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t profile=laxis_studio_dispatch(&env,fd,str("ui-project-data"),str("current"),empty);
    expect_symbol(profile,existing ? "Release" : "Debug");
    int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-project-data"),str("workspace"),empty);
    if (reply<0) fprintf(stderr,"Workspace descriptor returned %lld\n",(long long)reply);
    CHECK(reply>0);
    const int64_t ok=laxis_arena_car(memory,reply);
    CHECK(laxis_arena_kind(memory,ok)==4 && laxis_arena_scalar_payload(memory,ok)==!existing);
    reply=laxis_arena_cdr(memory,reply);
    if (existing) {
        expect_text(laxis_arena_car(memory,reply),"Workspace references a missing or invalid project");
    } else {
        expect_symbol(laxis_arena_car(memory,laxis_arena_car(memory,reply)),"workspace");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,reply)),"Workspace.lxw");
        reply=laxis_studio_dispatch(&env,fd,str("ui-project-data"),str("choose"),empty);
        const char *names[]={"choose","Build configuration","set-profile"};
        for (size_t i=0;i<sizeof names/sizeof *names;++i) {
            expect_text(laxis_arena_car(memory,reply),names[i]);
            reply=laxis_arena_cdr(memory,reply);
        }
        expect_symbol(laxis_studio_dispatch(&env,fd,str("ui-project-data"),str("Release"),empty),"Release");
        expect_symbol(laxis_studio_dispatch(&env,fd,str("ui-project-data"),str("invalid"),empty),"Release");
    }
    puts(existing ? "PASS: Studio restores the saved profile and rejects an invalid workspace member" :
        "PASS: Studio validates workspace descriptors and persists an allowed profile");
    return 0;
}

static int project_plan_dispatch(int fd,const char *kind) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-project-plan"),str("projects/planner/planner.lxp"),empty);
    if (reply<0) fprintf(stderr,"Project plan returned %lld\n",(long long)reply);
    CHECK(reply>0);
    const int64_t ok=laxis_arena_car(memory,reply);
    const int accepted=!strcmp(kind,"ok");
    CHECK(laxis_arena_kind(memory,ok)==4 && laxis_arena_scalar_payload(memory,ok)==accepted);
    int64_t rows=laxis_arena_car(memory,laxis_arena_cdr(memory,reply));
    if (accepted) {
        const char *paths[]={"projects/dependency/dependency.lxp","projects/planner/modules/base/base.lxd","projects/planner/planner.lxp"};
        const char *sources[]={"projects/dependency/src/dep.lxs","projects/planner/src/base.lxs","projects/planner/src/main.lxs"};
        for (size_t i=0;i<sizeof paths/sizeof *paths;++i) {
            const int64_t row=laxis_arena_car(memory,rows);
            expect_text(laxis_arena_car(memory,row),paths[i]);
            const int64_t source_list=laxis_arena_car(memory,laxis_arena_cdr(memory,laxis_arena_cdr(memory,row)));
            expect_text(laxis_arena_car(memory,source_list),sources[i]);
            CHECK(laxis_arena_cdr(memory,source_list)==0);
            rows=laxis_arena_cdr(memory,rows);
        }
        CHECK(rows==0);
    } else if (!strcmp(kind,"version")) {
        expect_text(rows,"Version mismatch: projects/dependency/dependency.lxp requires 1.0.0 but found 2.0.0");
    } else if (!strcmp(kind,"cycle")) {
        const struct text_view diagnostic=laxis_arena_text_view(memory,rows);
        const char *prefix="Circular dependency: ";
        CHECK(diagnostic.data && diagnostic.length>strlen(prefix) && !memcmp(diagnostic.data,prefix,strlen(prefix)));
    } else {
        expect_text(rows,"Missing or invalid source in projects/planner/modules/base/base.lxd");
    }
    printf("PASS: native project plan %s\n",kind);
    return 0;
}

static int view_contains(struct text_view view,const char *needle) {
    const size_t size=strlen(needle);
    if (!view.data || view.length<size) return 0;
    for (size_t i=0;i<=view.length-size;i++)
        if (!memcmp(view.data+i,needle,size)) return 1;
    return 0;
}

static int laxon_roundtrip_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const char *input=" {\"quoted\\\"key\":[{},[],-0,1e+90,null,false,\"x\\n\\u0000\\uD83D\\uDE00\\\\\"]} ";
    const char *expected="{\"quoted\\\"key\":[{},[],-0,1e+90,null,false,\"x\\u000a\\u0000\xf0\x9f\x98\x80\\\\\"]}";
    int64_t result=laxis_studio_dispatch(&env,fd,str("ui-laxon-roundtrip"),str(input),empty);
    if (result<0) fprintf(stderr,"LaxON writer returned %lld\n",(long long)result);
    CHECK(result>0);
    expect_text(result,expected);
    result=laxis_studio_dispatch(&env,fd,str("ui-laxon-roundtrip"),str(expected),empty);
    CHECK(result>0);
    expect_text(result,expected);
    CHECK(laxis_studio_dispatch(&env,fd,str("ui-laxon-forged-number"),str("1,\"forged\":true"),empty)<0);
    puts("PASS: LaxON native writer round-trips typed values and refuses forged number tokens");
    return 0;
}

static int laxon_dom_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const char *input="{\"id\":42,\"items\":[\"\xc3\xa9\",null, true,false,0.001e+90,[]],\"mixed\":1,\"mixed\":2}";
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-laxon-dom"),str(input),empty);
    if (rows<0) fprintf(stderr,"LaxON document returned %lld\n",(long long)rows);
    CHECK(rows>0);
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,rows))==42);
    rows=laxis_arena_cdr(memory,rows);
    int64_t items=laxis_arena_car(memory,rows);
    expect_text(laxis_arena_car(memory,items),"é");
    items=laxis_arena_cdr(memory,items);
    const struct text_view n=laxis_arena_symbol_view(memory,laxis_arena_car(memory,items));
    CHECK(n.data && n.length==9 && !memcmp(n.data,"json-null",9));
    items=laxis_arena_cdr(memory,items);
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,items))==1);
    items=laxis_arena_cdr(memory,items);
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,items))==0);
    items=laxis_arena_cdr(memory,items);
    const int64_t exact=laxis_arena_car(memory,items);
    expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,exact)),"0.001e+90");
    items=laxis_arena_cdr(memory,items);
    const int64_t empty_array=laxis_arena_car(memory,items);
    const struct text_view tag=laxis_arena_symbol_view(memory,laxis_arena_car(memory,empty_array));
    CHECK(tag.data && tag.length==10 && !memcmp(tag.data,"json-array",10));
    CHECK(laxis_arena_car(memory,laxis_arena_cdr(memory,empty_array))==0);
    rows=laxis_arena_cdr(memory,rows);
    expect_text(laxis_arena_car(memory,rows),"fallback");
    expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,rows)),"fallback");
    const char *bad[]={"[1,]","{\"x\":1,}","{\"x\" 1}","{} body","[true false]","{","[null\v]"};
    for (size_t i=0;i<sizeof(bad)/sizeof(bad[0]);i++)
        CHECK(laxis_studio_dispatch(&env,fd,str("ui-laxon-dom"),str(bad[i]),empty)<0);
    puts("PASS: LaxON native JSON objects and arrays keep exact values and reject malformed sequences");
    return 0;
}

static int laxon_number_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const struct { const char *input; const char *token; int has_word; int64_t word; } cases[]={
        {" -9223372036854775808,", "-9223372036854775808", 1, INT64_MIN},
        {" 9223372036854775807}", "9223372036854775807", 1, INT64_MAX},
        {" -9223372036854775809", "-9223372036854775809", 0, 0},
        {" 9223372036854775808", "9223372036854775808", 0, 0},
        {" 0.123456789012345678e+99 ", "0.123456789012345678e+99", 0, 0},
        {" -0]", "-0", 1, 0}
    };
    for (size_t i=0;i<sizeof(cases)/sizeof(cases[0]);i++) {
        const int64_t result=laxis_studio_dispatch(&env,fd,str("ui-laxon-number"),str(cases[i].input),empty);
        if (result<0) fprintf(stderr,"LaxON number returned %lld for %s\n",(long long)result,cases[i].input);
        CHECK(result>0);
        expect_text(laxis_arena_car(memory,result),cases[i].token);
        const int64_t rest=laxis_arena_cdr(memory,result), word=laxis_arena_car(memory,rest);
        if (cases[i].has_word) CHECK(word>0 && laxis_arena_scalar_payload(memory,word)==cases[i].word);
        else CHECK(word==0);
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,rest)))
            ==(int64_t)strlen(cases[i].token)+1);
    }
    const char *bad[]={" +1"," 01"," -01"," -.1"," 1."," 1E+"," 1x"," 1\v"," 1\f"};
    for (size_t i=0;i<sizeof(bad)/sizeof(bad[0]);i++)
        CHECK(laxis_studio_dispatch(&env,fd,str("ui-laxon-number"),str(bad[i]),empty)==-52);
    puts("PASS: LaxON native JSON number decoder preserves exact digits and rejects invalid grammar");
    return 0;
}

static int laxon_string_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const char *input=" \"caf\xc3\xa9\\/\\uD83D\\uDE00\\u0000\\n\" :";
    const unsigned char expected[]="caf\xc3\xa9/\xf0\x9f\x98\x80\0\n";
    int64_t result=laxis_studio_dispatch(&env,fd,str("ui-laxon-string"),str(input),empty);
    if (result<0) fprintf(stderr,"LaxON string returned %lld\n",(long long)result);
    CHECK(result>0);
    const struct text_view decoded=laxis_arena_text_view(memory,laxis_arena_car(memory,result));
    CHECK(decoded.data && decoded.length==sizeof(expected)-1 && !memcmp(decoded.data,expected,decoded.length));
    const int64_t offset=laxis_arena_scalar_payload(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,result)));
    CHECK(offset==(int64_t)strlen(input)-2);
    const char *bad[]={" \"\\uD83D\"", " \"\\uDE00\"", " \"\\u00X0\"", " \"\\x10\"",
        " \"raw\ncontrol\"", " \"\xc0\xaf\"", " \"unterminated", " x"};
    for (size_t i=0;i<sizeof(bad)/sizeof(bad[0]);i++)
        CHECK(laxis_studio_dispatch(&env,fd,str("ui-laxon-string"),str(bad[i]),empty)==-52);
    puts("PASS: LaxON native JSON string decoder validates Unicode, offsets and malformed input");
    return 0;
}

static int valid_utf8_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const struct { const char *input; int expected; } cases[]={
        {"",1}, {"ASCII and é 😀",1}, {"\xc0\xaf",0}, {"\xe2\x82",0},
        {"\xed\xa0\x80",0}, {"\xf4\x90\x80\x80",0}, {"\x80",0}
    };
    for (size_t i=0;i<sizeof(cases)/sizeof(cases[0]);i++) {
        const int64_t result=laxis_studio_dispatch(&env,fd,str("ui-valid-utf8"),str(cases[i].input),empty);
        CHECK(result>0 && laxis_arena_scalar_payload(memory,result)==cases[i].expected);
    }
    puts("PASS: native snapshot UTF-8 validation rejects malformed sequences without rewriting bytes");
    return 0;
}

static int git_admin_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-git-admin-guarded"),empty,empty);
    if (rows<0) fprintf(stderr,"Git administration returned %lld\n",(long long)rows);
    CHECK(rows>0);
    int64_t values[7];
    for(size_t i=0;i<7;i++) {
        values[i]=laxis_arena_car(memory,rows);
        rows=laxis_arena_cdr(memory,rows);
    }
    expect_text(laxis_arena_car(memory,values[0]),"choose");
    expect_text(values[1],"git branch -d -- 'topic'");
    CHECK(values[2]==0 && values[3]==0);
    expect_text(values[4],"Use an HTTPS URL without embedded credentials.");
    expect_text(laxis_arena_car(memory,values[5]),"choose");
    expect_text(values[6],"git remote add 'origin' 'https://github.com/account/repo.git'");
    puts("PASS: native Git administration cancels cleanly and rejects remotes with embedded credentials");
    return 0;
}

static int callable_slots_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-callable-slots"),empty,empty);
    if (rows<0) fprintf(stderr,"Studio callable slots returned %lld\n",(long long)rows);
    CHECK(rows>0);
    const int64_t expected[]={1,0,42,43};
    for(size_t i=0;i<4;i++) {
        const int64_t item=laxis_arena_car(memory,rows);
        CHECK(laxis_arena_kind(memory,item)==(i<2?4:3));
        CHECK(laxis_arena_scalar_payload(memory,item)==expected[i]);
        rows=laxis_arena_cdr(memory,rows);
    }
    puts("PASS: native callable slots preserve identity and distinguish different functions");
    return 0;
}

static int device_capabilities_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-device-capabilities"),empty,empty);
    if (rows<0) fprintf(stderr,"Device report returned %lld\n",(long long)rows);
    CHECK(rows>0);
    const int64_t request=laxis_arena_car(memory,rows);
    expect_text(laxis_arena_car(memory,request),"device-capabilities");
    CHECK(laxis_arena_cdr(memory,request)==0);
    rows=laxis_arena_cdr(memory,rows);
    const int64_t notice=laxis_arena_car(memory,rows);
    expect_text(laxis_arena_car(memory,notice),"layout-notice");
    const struct text_view valid=laxis_arena_text_view(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,notice)));
    CHECK(view_contains(valid,"time — available") && view_contains(valid,"camera-photo — permission-required"));
    rows=laxis_arena_cdr(memory,rows);
    const int64_t invalid=laxis_arena_car(memory,rows);
    const struct text_view report=laxis_arena_text_view(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,invalid)));
    CHECK(view_contains(report,"report was invalid") && !view_contains(report,"camera-photo"));
    puts("PASS: native Device capabilities validates the platform report without granting access");
    return 0;
}

static int numeric_functions_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    for (int repeat=0;repeat<2;++repeat) {
        int64_t result=laxis_studio_dispatch(&env,fd,str("ui-numeric-functions"),empty,empty);
        if (result<0) fprintf(stderr,"Numeric function dispatch returned %lld\n",(long long)result);
        const int64_t expected[]={1,13,-5,63,1,0,1,1,1};
        for (size_t i=0;i<sizeof expected/sizeof expected[0];++i) {
            CHECK(result>0);
            CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,result))==expected[i]);
            result=laxis_arena_cdr(memory,result);
        }
        CHECK(result==0);
    }
    puts("PASS: native arithmetic and comparison values are canonical and retain checked behavior");
    return 0;
}

static int native_bounded_queue_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-bounded-queue");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
    if (result<0) fprintf(stderr,"Bounded queue dispatch returned %lld\n",(long long)result);
    for (int i=0;i<11;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    expect_text(laxis_studio_dispatch(&env,fd,event,str("capacity"),empty),"invalid bounded-queue capacity");
    expect_text(laxis_studio_dispatch(&env,fd,event,str("size"),empty),"invalid bounded-queue capacity");
    expect_text(laxis_studio_dispatch(&env,fd,event,str("capacity-type"),empty),"expected integer");
    expect_text(laxis_studio_dispatch(&env,fd,event,str("type"),empty),"expected bounded-queue");
    puts("PASS: native bounded FIFO preserves order, wraps, returns backpressure and signals typed errors");
    return 0;
}

static int native_array_list_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-array-list");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    for (int attempt=0;attempt<2;++attempt) {
        int64_t result=laxis_studio_dispatch(&env,fd,event,attempt ? str("growth") : empty,empty);
        if (result<0) fprintf(stderr,"Array-list dispatch returned %lld\n",(long long)result);
        for (int i=0;i<(attempt ? 4 : 10);++i) {
            CHECK(result>0);
            const int64_t answer=laxis_arena_car(memory,result);
            CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
            result=laxis_arena_cdr(memory,result);
        }
        CHECK(result==0);
    }
    const char *checks[]={"bounds","pop","kind","mutable","reserve"};
    for (size_t i=0;i<sizeof checks/sizeof checks[0];++i)
        CHECK(laxis_studio_dispatch(&env,fd,event,str(checks[i]),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("improper"),empty)==-57);
    puts("PASS: native array-list grows in place, shares aliases, snapshots and rejects managed items");
    return 0;
}

static int native_indexed_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-indexed");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
    if (result<0) fprintf(stderr,"Indexed collection dispatch returned %lld\n",(long long)result);
    for (int i=0;i<18;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("bounds"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("negative"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("kind"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("improper"),empty)==-57);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("managed"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("arity"),empty)==-51);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("overflow"),empty)==-53);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("empty-pop"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("edit-bounds"),empty)==-52);
    result=laxis_studio_dispatch(&env,fd,event,str("edits"),empty);
    if (result<0) fprintf(stderr,"Array edit dispatch returned %lld\n",(long long)result);
    for (int i=0;i<10;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    puts("PASS: native eager arrays and vectors preserve type, order, immutability and checked indexing");
    return 0;
}

static int native_codepoints_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-codepoints");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
    if (result<0) fprintf(stderr,"Codepoint dispatch returned %lld\n",(long long)result);
    const int64_t expected[]={5,0,128512,35};
    for (size_t i=0;i<sizeof expected/sizeof expected[0];++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==3);
        CHECK(laxis_arena_scalar_payload(memory,answer)==expected[i]);
        result=laxis_arena_cdr(memory,result);
    }
    expect_text(laxis_arena_car(memory,result),"é水😀");
    CHECK(laxis_arena_cdr(memory,result)==0);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("malformed"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("bounds"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("negative"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("type"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("arity"),empty)==-51);
    expect_text(laxis_studio_dispatch(&env,fd,event,str("empty"),empty),"");
    puts("PASS: native Unicode scalar count, ref and slice validate complete UTF-8");
    return 0;
}

static int native_gensym_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-gensym");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
    if (result<0) fprintf(stderr,"Gensym dispatch returned %lld\n",(long long)result);
    for (int i=0;i<10;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("arity"),empty)==-51);
    expect_text(laxis_studio_dispatch(&env,fd,event,str("next"),empty),"%generated-3");
    expect_text(laxis_studio_dispatch(&env,fd,event,str("next"),empty),"%generated-4");
    puts("PASS: native gensym names cannot alias interned spellings or each other");
    return 0;
}

static int native_nontail_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-nontail");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    for (int repeat=0;repeat<2;++repeat) {
        const int64_t value=laxis_studio_dispatch(&env,fd,event,empty,empty);
        CHECK(laxis_arena_kind(memory,value)==3 && laxis_arena_scalar_payload(memory,value)==24);
        CHECK(env.native_trace_frame==NULL);
        int64_t trace=laxis_studio_dispatch(&env,fd,event,str("error"),empty);
        for (int i=0;i<6;++i) {
            CHECK(trace>0);
            expect_text(laxis_arena_car(memory,laxis_arena_car(memory,trace)),"verify-native-nontail-error");
            trace=laxis_arena_cdr(memory,trace);
        }
        CHECK(env.native_trace_frame==NULL);
        CHECK(laxis_studio_dispatch(&env,fd,event,str("limit"),empty)==-53);
        CHECK(env.native_trace_frame==NULL);
    }
    puts("PASS: native non-tail recursion respects its call-depth bound and unwinds cleanly");
    return 0;
}

static int native_try_cleanup_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-try-cleanup");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    for (int repeat=0;repeat<2;++repeat) {
        int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
        if (result<0) fprintf(stderr,"Cleanup dispatch returned %lld\n",(long long)result);
        CHECK(result>0);
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,result))==7);
        result=laxis_arena_cdr(memory,result);
        int64_t after=laxis_arena_car(memory,result);
        expect_text(laxis_arena_car(memory,after),"clock failed");
        after=laxis_arena_cdr(memory,after);
        CHECK(laxis_arena_kind(memory,laxis_arena_car(memory,after))==4);
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,after))==0);
        after=laxis_arena_cdr(memory,after);
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,after))==3);
        result=laxis_arena_cdr(memory,result);
        expect_text(laxis_arena_car(memory,result),"matched");
        result=laxis_arena_cdr(memory,result);
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,result))==4);
        CHECK(laxis_arena_cdr(memory,result)==0);
    }
    expect_text(laxis_studio_dispatch(&env,fd,event,str("replacement"),empty),"cleanup failed");
    CHECK(laxis_studio_dispatch(&env,fd,event,str("abi"),empty)==-52);
    expect_text(laxis_studio_dispatch(&env,fd,event,str("status"),empty),"native cleanup ran");
    puts("PASS: native try and handler-case preserve result, run cleanup, and recover after errors");
    return 0;
}

static int native_forwarding_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-forwarding");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
    if (result<0) fprintf(stderr,"Forwarding dispatch returned %lld\n",(long long)result);
    const int64_t expected[]={15,12,7,17,77,1,1,1,1,1};
    for (int i=0;i<10;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==(i<5 ? 3 : 4));
        CHECK(laxis_arena_scalar_payload(memory,answer)==expected[i]);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("improper"),empty)==-57);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("overflow"),empty)==-51);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("wrong-arity"),empty)==-51);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("callee"),empty)==-50);
    puts("PASS: native apply and funcall forward checked prefixes and lists in source order");
    return 0;
}

static int native_syntax_map_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-syntax-map");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
    if (result<0) fprintf(stderr,"Syntax map dispatch returned %lld\n",(long long)result);
    CHECK(result>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,result))==1);
    int64_t rows=laxis_arena_car(memory,laxis_arena_cdr(memory,result));
    for (int i=0;i<5;++i) {
        CHECK(rows>0);
        const int64_t row=laxis_arena_car(memory,rows);
        const int64_t fields=laxis_arena_cdr(memory,row);
        const int64_t origin=laxis_arena_car(memory,fields);
        expect_text(laxis_arena_car(memory,origin),i<2 ? "root.lxs" : "child.lxs");
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,fields)))==
              (i==0 || i==2));
        int64_t path=laxis_arena_car(memory,row);
        if (i>0) {
            CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,path))==(i>1));
            path=laxis_arena_cdr(memory,path);
        }
        if (i>=3) {
            expect_symbol(laxis_arena_car(memory,path),i==3 ? "car" : "cdr");
            path=laxis_arena_cdr(memory,path);
        }
        CHECK(path==0);
        rows=laxis_arena_cdr(memory,rows);
    }
    CHECK(rows==0);
    result=laxis_studio_dispatch(&env,fd,event,str("plain"),empty);
    CHECK(result>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,result))==1);
    CHECK(laxis_arena_car(memory,laxis_arena_cdr(memory,result))==0);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("arity"),empty)==-51);
    result=laxis_studio_dispatch(&env,fd,event,str("depth"),empty);
    CHECK(result>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,result))==0);
    CHECK(laxis_arena_car(memory,laxis_arena_cdr(memory,result))==0);
    result=laxis_studio_dispatch(&env,fd,event,str("limit"),empty);
    if (result<0) fprintf(stderr,"Syntax map limit returned %lld\n",(long long)result);
    CHECK(result>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,result))==0);
    rows=laxis_arena_car(memory,laxis_arena_cdr(memory,result));
    for (int i=0;i<512;++i) { CHECK(rows>0); rows=laxis_arena_cdr(memory,rows); }
    CHECK(rows==0);
    puts("PASS: native syntax map distinguishes inherited spans, orders dotted paths and reports truncation");
    return 0;
}

static int native_syntax_origin_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-syntax-origin");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
    if (result<0) fprintf(stderr,"Syntax origin dispatch returned %lld\n",(long long)result);
    CHECK(result>0);
    int64_t location=laxis_arena_car(memory,result);
    expect_text(laxis_arena_car(memory,location),"macro.lxs");
    location=laxis_arena_cdr(memory,location);
    const int64_t expected[]={2,2,2,11};
    for (int i=0;i<4;++i) {
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,location))==expected[i]);
        location=laxis_arena_cdr(memory,location);
    }
    expect_text(laxis_arena_car(memory,location),"");
    location=laxis_arena_cdr(memory,location);
    CHECK(laxis_arena_car(memory,location)==0);
    location=laxis_arena_cdr(memory,location);
    CHECK(laxis_arena_car(memory,location)==0 && laxis_arena_cdr(memory,location)==0);
    result=laxis_arena_cdr(memory,result);
    for (int i=0;i<8;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("bad-start"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("bad-end"),empty)==-52);
    puts("PASS: native list origins preserve reader spans and leave input syntax immutable");
    return 0;
}

static int native_values_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-values");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
    if (result<0) fprintf(stderr,"Values dispatch returned %lld\n",(long long)result);
    const int64_t expected[]={2,3,99,123,1,1,1};
    for (int i=0;i<7;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==(i<4 ? 3 : 4));
        CHECK(laxis_arena_scalar_payload(memory,answer)==expected[i]);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("too-many"),empty)==-51);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("too-few"),empty)==-51);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("improper"),empty)==-57);
    puts("PASS: native values and let-values preserve ordering, lexical bindings and list checks");
    return 0;
}

static int native_condition_handlers_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-condition-handlers");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    for (int repeat=0;repeat<2;++repeat) {
        int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
        if (result<0) fprintf(stderr,"Handler dispatch returned %lld\n",(long long)result);
        CHECK(result>0);
        const int64_t count=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,count)==3 && laxis_arena_scalar_payload(memory,count)==1234);
        result=laxis_arena_cdr(memory,result);
        for (int i=0;i<3;++i) {
            CHECK(result>0);
            const int64_t answer=laxis_arena_car(memory,result);
            CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
            result=laxis_arena_cdr(memory,result);
        }
        CHECK(result==0);
        CHECK(env.native_handler_group==NULL);
        expect_text(laxis_studio_dispatch(&env,fd,event,str("replacement"),empty),"replacement");
        CHECK(env.native_handler_group==NULL);
        CHECK(laxis_studio_dispatch(&env,fd,event,str("invalid"),empty)==-52);
        CHECK(env.native_handler_group==NULL);
    }
    puts("PASS: native signal visits scoped handlers in order and restores them on nonlocal failure");
    return 0;
}

static int native_syntax_scope_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-syntax-scope");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
    if (result<0) fprintf(stderr,"Syntax scope dispatch returned %lld\n",(long long)result);
    for (int i=0;i<13;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("bad-scope"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("scoped-key"),empty)==-52);
    puts("PASS: native lexical scopes survive tagged symbols and stay separate from the interner");
    return 0;
}

static int native_condition_trace_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-condition-trace");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("fresh"),empty)==0);
    for (int repeat=0;repeat<2;++repeat) {
        int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
        if (result<0) fprintf(stderr,"Condition trace dispatch returned %lld\n",(long long)result);
        const char *expected[]={"verify-trace-leaf","verify-trace-middle","verify-trace-inner-catch"};
        for (int i=0;i<3;++i) {
            CHECK(result>0);
            const int64_t row=laxis_arena_car(memory,result);
            expect_text(laxis_arena_car(memory,row),expected[i]);
            const int64_t source=laxis_arena_cdr(memory,row);
            expect_text(laxis_arena_car(memory,source),"<unknown>");
            result=laxis_arena_cdr(memory,result);
        }
        CHECK(env.native_trace_frame==NULL);
        result=laxis_studio_dispatch(&env,fd,event,str("lambda"),empty);
        CHECK(result>0);
        expect_text(laxis_arena_car(memory,laxis_arena_car(memory,result)),"lambda");
        CHECK(env.native_trace_frame==NULL);
    }
    puts("PASS: native traces capture caller order and survive rethrow without leaking frames");
    return 0;
}

static int native_condition_values_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-condition-values");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
    if (result<0) fprintf(stderr,"Condition values dispatch returned %lld\n",(long long)result);
    for (int i=0;i<10;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("arity"),empty)==-51);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("bad-cause"),empty)==-52);
    result=laxis_studio_dispatch(&env,fd,str("ui-native-condition-cleanup"),empty,empty);
    for (int i=0;i<8;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    puts("PASS: native condition function values share construction, typed catches, accessors, and finally causes");
    return 0;
}

static int native_dictionary_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-native-dictionary");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
    if (result<0) fprintf(stderr,"Dictionary dispatch returned %lld\n",(long long)result);
    for (int i=0;i<9;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("odd"),empty)==-51);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("duplicate"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("arity"),empty)==-51);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("mutable"),empty)==-52);
    puts("PASS: native callable dictionaries preserve key kinds, defaults, and immutable updates");
    return 0;
}

static int first_class_error_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    const struct laxis_studio_text event=str("ui-first-class-error");
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    for (int repeat=0;repeat<2;++repeat) {
        int64_t result=laxis_studio_dispatch(&env,fd,event,empty,empty);
        for (int i=0;i<3;++i) {
            CHECK(result>0);
            const int64_t answer=laxis_arena_car(memory,result);
            CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
            result=laxis_arena_cdr(memory,result);
        }
        CHECK(result==0);
    }
    CHECK(laxis_studio_dispatch(&env,fd,event,str("arity"),empty)==-51);
    CHECK(laxis_studio_dispatch(&env,fd,event,str("type"),empty)==-52);
    puts("PASS: native first-class error preserves condition identity, payload, and input checks");
    return 0;
}

static int native_bigint_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,str("ui-native-bigint"),empty,empty);
    for (int i=0;i<11;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    CHECK(laxis_studio_dispatch(&env,fd,str("ui-native-bigint"),str("bad"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,str("ui-native-bigint"),str("sign"),empty)==-52);
    CHECK(laxis_studio_dispatch(&env,fd,str("ui-native-bigint"),str("float"),empty)==-52);
    puts("PASS: native bigint conversion and division preserve bigint type, value and input rejection");
    return 0;
}

static int native_sequences_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,str("ui-native-sequences"),empty,empty);
    for (int i=0;i<8;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    CHECK(laxis_studio_dispatch(&env,fd,str("ui-native-sequences"),str("improper"),empty)==-57);
    puts("PASS: native callable text and list functions preserve order and input checks");
    return 0;
}

static int native_predicates_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,str("ui-native-predicates"),empty,empty);
    for (int i=0;i<22;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    puts("PASS: native callable type predicates agree with direct calls");
    return 0;
}

static int variadic_list_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,str("ui-variadic-list"),empty,empty);
    for (int i=0;i<7;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    CHECK(laxis_studio_dispatch(&env,fd,str("ui-variadic-list"),str("fixed-oversize"),empty)==-51);
    puts("PASS: variadic native list handles zero and wide calls without relaxing fixed closure arity");
    return 0;
}

static int fixed_primitives_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    for (int repeat=0;repeat<2;++repeat) {
        int64_t result=laxis_studio_dispatch(&env,fd,str("ui-fixed-primitives"),empty,empty);
        for (int i=0;i<9;++i) {
            CHECK(result>0);
            const int64_t answer=laxis_arena_car(memory,result);
            if (laxis_arena_kind(memory,answer)!=4 || laxis_arena_scalar_payload(memory,answer)!=1)
                fprintf(stderr,"Fixed callable primitive check %d returned false\n", i+1);
            CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
            result=laxis_arena_cdr(memory,result);
        }
        CHECK(result==0);
    }
    puts("PASS: fixed native primitives share direct-call semantics and stable identity");
    return 0;
}

static int native_division_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,str("ui-native-division"),empty,empty);
    if (result<0) fprintf(stderr,"Native division dispatch returned %lld\n",(long long)result);
    for (int i=0;i<18;++i) {
        CHECK(result>0);
        const int64_t answer=laxis_arena_car(memory,result);
        if (laxis_arena_kind(memory,answer)!=4 || laxis_arena_scalar_payload(memory,answer)!=1)
            fprintf(stderr,"Native division check %d returned false\n", i+1);
        CHECK(laxis_arena_kind(memory,answer)==4 && laxis_arena_scalar_payload(memory,answer)==1);
        result=laxis_arena_cdr(memory,result);
    }
    CHECK(result==0);
    puts("PASS: native division and remainder preserve signs, numeric lanes and typed conditions");
    return 0;
}

static int compiler_inspector_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const struct laxis_studio_text sample=str("; é\n(+ 4 5)\n(- 8 2)");
    int64_t result=laxis_studio_dispatch(&env,fd,str("ui-compiler-inspector"),str("ir"),sample);
    if (result<0) fprintf(stderr,"Compiler inspector returned %lld\n",(long long)result);
    CHECK(result>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,result))==1);
    struct text_view message=laxis_arena_text_view(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,result)));
    CHECK(view_contains(message,"native-ir-v1") && view_contains(message,":i64"));
    result=laxis_studio_dispatch(&env,fd,str("ui-compiler-inspector"),str("origins"),sample);
    CHECK(result>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,result))==1);
    message=laxis_arena_text_view(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,result)));
    CHECK(view_contains(message,"(source-span \"src/native.lxs\" 5 12)"));
    CHECK(view_contains(message,"(source-span \"src/native.lxs\" 13 20)"));
    result=laxis_studio_dispatch(&env,fd,str("ui-compiler-inspector"),str("origins"),
        str("(defmacro dangerous () (throw (condition :error \"Body ran\")))\n(dangerous)"));
    CHECK(result>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,result))==0);
    message=laxis_arena_text_view(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,result)));
    CHECK(view_contains(message,"outside the native scalar inspector") && !view_contains(message,"Body ran"));
    puts("PASS: native scalar inspector returns real IR and UTF-8 byte spans, without executing macros");
    return 0;
}

static int save_all_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t result=laxis_studio_dispatch(&env,fd,str("ui-save-all"),empty,str("(+ 12 30)\n"));
    CHECK(result>0);
    const struct text_view message=laxis_arena_text_view(memory,result);
    CHECK(view_contains(message,"Saved all ") && view_contains(message,"open tabs"));
    puts("PASS: native Save All saves the pending editor buffer and reports the open tabs");
    return 0;
}

static int create_module_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t result=laxis_studio_dispatch(&env,fd,str("ui-new-module"),str("native-lib"),empty);
    if (result<0) fprintf(stderr,"New Module returned %lld\n",(long long)result);
    CHECK(result>0);
    expect_text(laxis_arena_car(memory,result),"Created module: projects/planner/modules/native-lib/native-lib.lxd");
    result=laxis_arena_cdr(memory,result);
    expect_text(laxis_arena_car(memory,result),"projects/planner/src/lib/native-lib.lxs");
    expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,result)),"(defn existing () 42)\n");
    result=laxis_studio_dispatch(&env,fd,str("ui-new-module"),str("native-lib"),empty);
    CHECK(result>0);
    expect_text(laxis_arena_car(memory,result),"Module already declared");
    puts("PASS: native New Module updates its project, opens existing source unchanged, and rejects duplicates");
    return 0;
}

static int create_project_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    env.studio_watch_frame=env.studio_watch_frame_class=env.studio_watch_macro_class=1;
    int64_t result=laxis_studio_dispatch(&env,fd,str("ui-new-project"),str("native-new"),empty);
    if (result<0) fprintf(stderr,"New Project returned %lld\n",(long long)result);
    CHECK(result>0);
    expect_text(laxis_arena_car(memory,result),"Opened project native-new");
    result=laxis_arena_cdr(memory,result);
    expect_text(laxis_arena_car(memory,result),"projects/native-new/src/project-entry.lxs");
    result=laxis_arena_cdr(memory,result);
    expect_text(laxis_arena_car(memory,result),"native-new");
    CHECK(view_contains(laxis_arena_text_view(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,result))),"Hello from LAXIS"));
    CHECK(!env.studio_watch_frame && !env.studio_watch_frame_class && !env.studio_watch_macro_class);
    result=laxis_studio_dispatch(&env,fd,str("ui-new-project"),str("native-new"),empty);
    CHECK(result>0);
    expect_text(laxis_arena_car(memory,result),"Project already exists");
    result=laxis_studio_dispatch(&env,fd,str("ui-switch-project"),str("planner"),empty);
    CHECK(result>0);
    expect_text(laxis_arena_car(memory,result),"Opened project planner");
    result=laxis_studio_dispatch(&env,fd,str("ui-switch-project"),str("../native-new"),empty);
    CHECK(result>0);
    expect_text(laxis_arena_car(memory,result),"Invalid project name");
    puts("PASS: native New Project creates a manifest and starter files, syncs its workspace, and safely switches project");
    return 0;
}

static int create_source_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const char *path="projects/dependency/src/fresh/zero.lxs";
    int64_t result=laxis_studio_dispatch(&env,fd,str("ui-new-source"),str("src/fresh/zero.lxs"),empty);
    CHECK(result>0);
    expect_text(laxis_arena_car(memory,result),"Opened projects/dependency/src/fresh/zero.lxs");
    result=laxis_arena_cdr(memory,result);
    expect_text(laxis_arena_car(memory,result),path);
    expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,result)),"");
    const int file=openat(fd,path,O_WRONLY|O_NOFOLLOW);
    CHECK(file>=0 && write(file,"kept",4)==4 && close(file)==0);
    result=laxis_studio_dispatch(&env,fd,str("ui-new-source"),str("src/fresh/zero.lxs"),empty);
    CHECK(result>0);
    expect_text(laxis_arena_car(memory,result),"File already exists");
    char content[8];
    const int reread=openat(fd,path,O_RDONLY|O_NOFOLLOW);
    CHECK(reread>=0 && read(reread,content,sizeof content)==4 && !memcmp(content,"kept",4));
    CHECK(close(reread)==0);
    CHECK(laxis_studio_dispatch(&env,fd,str("ui-new-source"),str("../escape.lxs"),empty)<0);
    CHECK(faccessat(fd,"projects/escape.lxs",F_OK,0)!=0);
    puts("PASS: native New File opens a nested project source, preserves an existing file, and rejects traversal");
    return 0;
}

static int request_build_dispatch(int fd,int match) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-native-build-handoff"),str(match?"match":"mismatch"),empty);
    if (rows<0) fprintf(stderr,"Build handoff returned %lld\n",(long long)rows);
    CHECK(rows>0);
    const int64_t action=laxis_arena_car(memory,rows);
    const int64_t report=laxis_arena_car(memory,laxis_arena_cdr(memory,rows));
    if (match) {
        expect_text(laxis_arena_car(memory,action),"save-native-build-inputs");
        const int64_t body=laxis_arena_car(memory,laxis_arena_cdr(memory,laxis_arena_cdr(memory,action)));
        const int64_t plan=laxis_arena_car(memory,laxis_arena_cdr(memory,laxis_arena_cdr(memory,body)));
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,plan)),"org.nativelisp.newapp");
        expect_text(report,"Native APK build inputs ready to save. No APK has been built.");
    } else {
        CHECK(action==0);
        const struct text_view message=laxis_arena_text_view(memory,report);
        CHECK(view_contains(message,"must match the project's declared entry"));
    }
    puts(match ? "PASS: native Build action exports verified SDK inputs and honors the selected suffix"
        : "PASS: native Build action refuses a mismatched project entry");
    return 0;
}

static int layout_edits_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-layout-edits"),empty,empty);
    if (rows<0) fprintf(stderr,"Layout edits returned %lld\n",(long long)rows);
    CHECK(rows>0);
    int64_t values[8];
    for(size_t i=0;i<8;i++) {
        values[i]=laxis_arena_car(memory,rows);
        rows=laxis_arena_cdr(memory,rows);
    }
    CHECK(values[0]==0);
    expect_text(values[1],"Move rejected: invalid drop target; move the conditional wrapper as a unit");
    expect_text(values[2],"Move rejected: root, missing element or descendant");
    expect_text(values[3],"Resize rejected: invalid path or size");
    expect_text(values[4],"C");
    expect_text(values[5],"A");
    CHECK(laxis_arena_scalar_payload(memory,values[6])==-44);
    CHECK(laxis_arena_scalar_payload(memory,values[7])==-20);
    puts("PASS: native Layout edits preserve order, conditional wrappers, and the original source tree");
    return 0;
}

static int layout_style_dispatch(int fd,int designer) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-layout-style-route"),str(designer?"designer":"style"),empty);
    if (rows<0) {
        uint64_t header[4];
        memcpy(header,memory,sizeof header);
        fprintf(stderr,"Layout appearance routing returned %lld (slots %llu/%llu, bytes %llu/%llu)\n",
            (long long)rows,(unsigned long long)header[0],(unsigned long long)header[1],
            (unsigned long long)header[2],(unsigned long long)header[3]);
    }
    CHECK(rows>0);
    if (designer) {
        expect_text(laxis_arena_car(memory,rows),"layout-designer");
        const int64_t model=laxis_arena_cdr(memory,laxis_arena_cdr(memory,rows));
        const int64_t first_flat=laxis_arena_car(memory,laxis_arena_car(memory,model));
        const int64_t first_tree=laxis_arena_car(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,model)));
        const struct text_view path=laxis_arena_text_view(memory,laxis_arena_car(memory,first_flat));
        CHECK(path.data && path.length>2 && path.data[0]=='(');
        const struct text_view tree_path=laxis_arena_text_view(memory,laxis_arena_car(memory,first_tree));
        CHECK(tree_path.data && tree_path.length==path.length && !memcmp(tree_path.data,path.data,path.length));
        puts("PASS: native Layout designer emits matching tree and row paths");
    } else {
        expect_text(laxis_arena_car(memory,rows),"Appearance rejected: value outside allowed range");
        rows=laxis_arena_cdr(memory,rows);
        const int64_t expected[]={1,4,1,1};
        for(size_t i=0;i<4;i++) {
            CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,rows))==expected[i]);
            rows=laxis_arena_cdr(memory,rows);
        }
        puts("PASS: native Layout appearance rejects out-of-range values and previews valid draft edits");
    }
    return 0;
}

static int layout_draft_route_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-layout-draft-route"),empty,empty);
    if (rows<0) fprintf(stderr,"Layout draft routing returned %lld\n",(long long)rows);
    CHECK(rows>0);
    int64_t values[6];
    for(size_t i=0;i<6;i++) {
        values[i]=laxis_arena_car(memory,rows);
        rows=laxis_arena_cdr(memory,rows);
    }
    for(size_t i=0;i<3;i++) CHECK(laxis_arena_scalar_payload(memory,values[i])==1);
    CHECK(view_contains(laxis_arena_text_view(memory,values[3]),"Layout rejected:"));
    CHECK(laxis_arena_scalar_payload(memory,values[4])==0);
    CHECK(laxis_arena_scalar_payload(memory,values[5])==1);
    puts("PASS: native Layout preview does not save and invalid apply preserves active source");
    return 0;
}

static int github_response_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-github-response"),empty,empty);
    if (rows<0) fprintf(stderr,"GitHub response returned %lld\n",(long long)rows);
    CHECK(rows>0);
    int64_t values[7];
    for(size_t i=0;i<7;i++) {
        values[i]=laxis_arena_car(memory,rows);
        rows=laxis_arena_cdr(memory,rows);
    }
    CHECK(values[0]==0 && laxis_arena_cdr(memory,values[1])==0);
    expect_text(laxis_arena_car(memory,laxis_arena_car(memory,values[1])),"#17 · Café");
    expect_text(laxis_arena_car(memory,values[2]),"choose");
    expect_text(laxis_arena_car(memory,values[3]),"choose");
    expect_text(laxis_arena_car(memory,values[4]),"POST");
    int64_t request=laxis_arena_cdr(memory,values[4]);
    expect_text(laxis_arena_car(memory,request),"/issues/17/comments");
    expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,request)),
        "{\"body\":\"Café \\\"quote\\\"\\u000a\"}");
    CHECK(values[5]==0);
    expect_text(values[6],"A🧪é…");
    puts("PASS: native GitHub response uses LaxON, ignores stale replies and guards writes");
    return 0;
}

static int git_origin_stash_dispatch(int fd,int unsafe) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-git-origin-stash"),str(unsafe?"unsafe":"valid"),empty);
    if (rows<0) fprintf(stderr,"Git origin and stash returned %lld\n",(long long)rows);
    CHECK(rows>0);
    int64_t values[5];
    for(size_t i=0;i<5;i++) {
        values[i]=laxis_arena_car(memory,rows);
        rows=laxis_arena_cdr(memory,rows);
    }
    expect_text(values[0],unsafe?"":"account/repo");
    if (unsafe) CHECK(values[1]==0);
    else expect_text(laxis_arena_car(memory,values[1]),"choose");
    CHECK(laxis_arena_cdr(memory,values[2])==0);
    expect_text(laxis_arena_car(memory,laxis_arena_car(memory,values[2])),"stash@{0}");
    expect_text(laxis_arena_car(memory,values[3]),"choose");
    const struct text_view stash=laxis_arena_text_view(memory,values[4]);
    CHECK(view_contains(stash,"0123456789abcdef") && view_contains(stash,"git stash pop"));
    CHECK(view_contains(stash,"Stash list changed") && view_contains(stash,"Working tree or index is not clean"));
    puts(unsafe ? "PASS: native GitHub origin rejects an unexpected URL suffix"
        : "PASS: native GitHub origin and stash keep repository and object guards");
    return 0;
}

static int git_dependencies_dispatch(int fd,int stale) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-git-dependencies"),str(stale?"stale":"current"),empty);
    if (rows<0) fprintf(stderr,"Git dependency routing returned %lld\n",(long long)rows);
    CHECK(rows>0);
    int64_t values[6];
    for(size_t i=0;i<6;i++) {
        values[i]=laxis_arena_car(memory,rows);
        rows=laxis_arena_cdr(memory,rows);
    }
    expect_text(laxis_arena_car(memory,values[0]),"/tmp/Other worktree");
    CHECK(laxis_arena_cdr(memory,values[0])==0);
    expect_text(laxis_arena_car(memory,values[1]),"choose");
    const struct text_view worktree=laxis_arena_text_view(memory,values[2]);
    CHECK(view_contains(worktree,"0123456789abcdef") && view_contains(worktree,"worktree remove --"));
    CHECK(!view_contains(worktree,"--force"));
    expect_text(laxis_arena_car(memory,laxis_arena_car(memory,values[3])),"deps/valid");
    CHECK(laxis_arena_cdr(memory,values[3])==0);
    if (stale) {
        CHECK(values[4]==0);
        expect_text(values[5],"");
    } else {
        expect_text(laxis_arena_car(memory,values[4]),"choose");
        const struct text_view module=laxis_arena_text_view(memory,values[5]);
        CHECK(view_contains(module,"abcdef0123456789") && view_contains(module,"GIT_ALLOW_PROTOCOL=https"));
        CHECK(view_contains(module,"laxis/recovery-$subhead"));
    }
    puts(stale ? "PASS: native submodule confirmation refuses a changed repository"
        : "PASS: native worktree and submodule retain guards and reject unsafe entries");
    return 0;
}

static int git_sequencer_dispatch(int fd,int stale) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-git-sequencer"),str(stale?"stale":"current"),empty);
    if (rows<0) fprintf(stderr,"Git sequencer returned %lld\n",(long long)rows);
    CHECK(rows>0);
    int64_t values[7];
    for(size_t i=0;i<7;i++) {
        values[i]=laxis_arena_car(memory,rows);
        rows=laxis_arena_cdr(memory,rows);
    }
    expect_text(laxis_arena_car(memory,values[0]),"choose");
    const struct text_view plan=laxis_arena_text_view(memory,values[1]);
    CHECK(view_contains(plan,"refs/heads/topic") && view_contains(plan,"laxis/recovery-abcdef0123456789"));
    CHECK(view_contains(plan,"--no-update-refs") && !view_contains(plan,"git push"));
    expect_text(values[2],"pick 1234567890abcdef\nfixup abcdef0123456789\n");
    if (stale) {
        CHECK(values[3]==0);
        expect_text(values[4],"Operation expired. Reopen the menu.");
    } else {
        expect_text(laxis_arena_car(memory,values[3]),"git-shell");
    }
    expect_text(laxis_arena_car(memory,values[5]),"choose");
    const struct text_view bisect=laxis_arena_text_view(memory,values[6]);
    CHECK(view_contains(bisect,"0123456789abcdef") && view_contains(bisect,"git bisect skip"));
    puts(stale ? "PASS: native rebase rejects a changed repository before dispatch"
        : "PASS: native rebase and bisect preserve confirmation and recovery guards");
    return 0;
}

static int git_history_report_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-git-history-report"),empty,empty);
    if (rows<0) fprintf(stderr,"Git history returned %lld\n",(long long)rows);
    CHECK(rows>0);
    expect_text(laxis_arena_car(memory,rows),"abcdef0123456789");
    rows=laxis_arena_cdr(memory,rows);
    const int64_t selection=laxis_arena_car(memory,rows);
    expect_text(laxis_arena_car(memory,selection),"1234567890abcdef");
    CHECK(laxis_arena_cdr(memory,selection)==0);
    rows=laxis_arena_cdr(memory,rows);
    const int64_t targets=laxis_arena_car(memory,rows);
    expect_text(laxis_arena_car(memory,targets),"");
    expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,targets)),"abcdef0123456789");
    rows=laxis_arena_cdr(memory,rows);
    expect_text(laxis_arena_car(memory,rows),"1234567890abcdef");
    rows=laxis_arena_cdr(memory,rows);
    expect_text(laxis_arena_car(memory,rows),"abcdef0123456789");
    rows=laxis_arena_cdr(memory,rows);
    expect_text(laxis_arena_car(memory,laxis_arena_car(memory,rows)),"git-shell");
    puts("PASS: native Git history rejects duplicate and unknown selections and compares with latest");
    return 0;
}

static int git_partial_dispatch(int fd,int stale) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-git-partial"),str(stale ? "stale" : "guarded"),empty);
    if(rows<0) fprintf(stderr,"Git partial returned %lld\n",(long long)rows);
    CHECK(rows>0);
    const int64_t confirm=laxis_arena_car(memory,rows);
    rows=laxis_arena_cdr(memory,rows);
    const int64_t patch=laxis_arena_car(memory,rows);
    rows=laxis_arena_cdr(memory,rows);
    const int64_t action=laxis_arena_car(memory,rows);
    if (stale) {
        CHECK(confirm==0 && action==0);
        expect_text(patch,"");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,rows)),"Selection changed. Reopen Partial.");
    } else {
        expect_text(laxis_arena_car(memory,confirm),"choose");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,laxis_arena_cdr(memory,confirm))),
            "git-partial-confirm");
        expect_text(patch,"diff --git a/src/fixture.lxs b/src/fixture.lxs\n--- a/src/fixture.lxs\n"
            "+++ b/src/fixture.lxs\n@@ -1,2 +1,2 @@\n old\n+new\n context\n");
        expect_text(laxis_arena_car(memory,action),"git-shell");
        const int64_t command=laxis_arena_car(memory,laxis_arena_cdr(memory,laxis_arena_cdr(memory,action)));
        const struct text_view prepared=laxis_arena_text_view(memory,command);
        CHECK(view_contains(prepared,"0123456789abcdef0123456789abcdef01234567"));
        CHECK(view_contains(prepared," --check -"));
        CHECK(view_contains(prepared,"git apply"));
    }
    puts(stale ? "PASS: native Git partial selection rejects a changed tab" :
        "PASS: native Git partial changes retain only the selected line and guard every discard");
    return 0;
}

static int git_conflict_dispatch(int fd,int stale) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t rows=laxis_studio_dispatch(&env,fd,str("ui-git-conflict"),str(stale ? "stale" : "confirm"),empty);
    if(rows<0) fprintf(stderr,"Git conflict returned %lld\n",(long long)rows);
    CHECK(rows>0);
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,rows))==1);
    const char *fields[]={"base text","our text","their text","working text"};
    for (size_t i=0;i<sizeof fields/sizeof *fields;i++) {
        rows=laxis_arena_cdr(memory,rows);
        expect_text(laxis_arena_car(memory,rows),fields[i]);
    }
    rows=laxis_arena_cdr(memory,rows);
    const int64_t action=laxis_arena_car(memory,rows);
    rows=laxis_arena_cdr(memory,rows);
    if (stale) {
        CHECK(action==0);
        expect_text(laxis_arena_car(memory,rows),"");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,rows)),
            "Conflict selection expired. Reopen the resolver.");
    } else {
        expect_text(laxis_arena_car(memory,action),"choose");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,laxis_arena_cdr(memory,action))),
            "git-admin-confirm");
        const struct text_view command=laxis_arena_text_view(memory,laxis_arena_car(memory,rows));
        CHECK(view_contains(command,"0123456789abcdef0123456789abcdef01234567"));
        CHECK(view_contains(command,"checkout --ours -- 'src/fixture.lxs'"));
    }
    puts(stale ? "PASS: native Git conflict resolver refuses a stale repository" :
        "PASS: native Git conflict resolver loads all sides and prepares only a guarded confirmation");
    return 0;
}

static int git_editor_dispatch(int fd,const char *kind) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-git-editor"),str(kind),empty);
    if(reply<0) fprintf(stderr,"Git editor %s returned %lld\n",kind,(long long)reply);
    CHECK(reply>0);
    expect_text(laxis_arena_car(memory,reply),strcmp(kind,"stale") ? "src/git-editor-fixture.lxs" : "");
    reply=laxis_arena_cdr(memory,reply);
    expect_text(laxis_arena_car(memory,reply),!strcmp(kind,"valid") ? "1:A\n2:A\n" : "");
    expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,reply)),
        strcmp(kind,"stale") ? "1\tabcdef123456 · Sam 🐋\n" : "");
    printf("PASS: native Git editor handles %s annotation input without invoking Git\n",kind);
    return 0;
}

static int git_comparison_dispatch(int fd,int valid) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-git-comparison"),str(valid ? "valid" : "unsafe"),empty);
    if(reply<0) fprintf(stderr,"Git comparison returned %lld\n",(long long)reply);
    CHECK(reply>0);
    if (valid) {
        const char *fields[]={"src/🧪 q\"uote.lxs","compare-diff","1234","abcd"};
        for (size_t i=0;i<sizeof fields/sizeof *fields;i++) {
            expect_text(laxis_arena_car(memory,reply),fields[i]);
            reply=laxis_arena_cdr(memory,reply);
        }
        const int64_t action=laxis_arena_car(memory,reply);
        expect_text(laxis_arena_car(memory,action),"git-shell");
        const int64_t args=laxis_arena_cdr(memory,action);
        expect_text(laxis_arena_car(memory,args),"planner");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,args)),
            "(cd '/tmp/Verified repository' && resolved=$(git rev-parse --show-toplevel) && "
            "{ [ \"$resolved\" = '/tmp/Verified repository' ] || { printf '%s\\n' "
            "'Repository root changed. Select the repository again.' >&2; exit 1; }; } && "
            "{ git --literal-pathspecs diff --no-ext-diff --no-textconv --no-color --no-renames --unified=1000000 "
            "'1234^{commit}' 'abcd^{commit}' -- 'src/🧪 q\"uote.lxs'; })");
    } else {
        expect_text(laxis_arena_car(memory,reply),"");
        reply=laxis_arena_cdr(memory,reply);
        expect_text(laxis_arena_car(memory,reply),"Invalid comparison operand.");
        CHECK(laxis_arena_car(memory,laxis_arena_cdr(memory,reply))==0);
    }
    puts(valid ? "PASS: native Git comparison preserves quoted Unicode paths and verified revisions" :
        "PASS: native Git comparison rejects paths outside the repository");
    return 0;
}

static int git_repository_dispatch(int fd,int ready) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-git-repository"),str(ready ? "ready" : "capped"),empty);
    if(reply<0) fprintf(stderr,"Git repository selection returned %lld\n",(long long)reply);
    CHECK(reply>0);
    const int64_t flag=laxis_arena_car(memory,reply);
    CHECK(laxis_arena_kind(memory,flag)==4 && laxis_arena_scalar_payload(memory,flag)==ready);
    const char *fields[]={ready ? "/tmp/New repository" : "/tmp/old-repo",ready ? "" : "bisect",
        ready ? "compare-diff" : "",ready ? "" : "selected.lxs",ready ? "" : "old patch"};
    for (size_t i=0;i<sizeof fields/sizeof *fields;i++) {
        reply=laxis_arena_cdr(memory,reply);
        expect_text(laxis_arena_car(memory,reply),fields[i]);
    }
    reply=laxis_arena_cdr(memory,reply);
    CHECK((laxis_arena_car(memory,reply)==0)==ready);
    const int64_t action=laxis_arena_car(memory,laxis_arena_cdr(memory,reply));
    expect_text(laxis_arena_car(memory,action),ready ? "git-shell" : "choose");
    if (ready) {
        const int64_t args=laxis_arena_cdr(memory,action);
        expect_text(laxis_arena_car(memory,args),"planner");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,args)),
            "(cd '/tmp/New repository' && resolved=$(git rev-parse --show-toplevel) && "
            "{ [ \"$resolved\" = '/tmp/New repository' ] || { printf '%s\\n' "
            "'Repository root changed. Select the repository again.' >&2; exit 1; }; } && { git diff; })");
    }
    puts(ready ? "PASS: native Git selection resets stale state and resumes the deferred read" :
        "PASS: native Git refuses to accept a repository from capped output");
    return 0;
}

static int git_tabs_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-git-tabs"),empty,empty);
    if(reply<0) fprintf(stderr,"Git tabs returned %lld\n",(long long)reply);
    CHECK(reply>0);
    int64_t first=laxis_arena_car(memory,reply);
    const char *one[]={"first.lxs","first patch","staged"};
    for (size_t i=0;i<sizeof one/sizeof *one;i++) {
        expect_text(laxis_arena_car(memory,first),one[i]);
        first=laxis_arena_cdr(memory,first);
    }
    CHECK(first==0);
    const char *two[]={"second.lxs","second patch","unstaged","2"};
    reply=laxis_arena_cdr(memory,reply);
    for (size_t i=0;i<sizeof two/sizeof *two;i++) {
        expect_text(laxis_arena_car(memory,reply),two[i]);
        reply=laxis_arena_cdr(memory,reply);
    }
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,reply))==1);
    puts("PASS: native Git diff tabs preserve distinct file/patch/filter state without eval");
    return 0;
}

static int git_routing_dispatch(int fd,const char *kind) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-git-routing"),str(kind),empty);
    if(reply<0) fprintf(stderr,"Git routing %s returned %lld\n",kind,(long long)reply);
    CHECK(reply>0);
    if(!strcmp(kind,"quote")) expect_text(reply,"'notes/🧪 O'\\''Reilly.lxs'");
    else if(!strcmp(kind,"unready")) {
        CHECK(laxis_arena_car(memory,reply)==0);
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,reply)),
            "Select and verify a repository before modifying it.");
    } else {
        const int64_t action=laxis_arena_car(memory,reply);
        expect_text(laxis_arena_car(memory,action),"git-shell");
        int64_t fields=laxis_arena_cdr(memory,action);
        expect_text(laxis_arena_car(memory,fields),"planner");
        fields=laxis_arena_cdr(memory,fields);
        expect_text(laxis_arena_car(memory,fields),
            "(cd '/tmp/O’Neil'\\''s repository' && resolved=$(git rev-parse --show-toplevel) && "
            "{ [ \"$resolved\" = '/tmp/O’Neil'\\''s repository' ] || { printf '%s\\n' "
            "'Repository root changed. Select the repository again.' >&2; exit 1; }; } && "
            "{ git -c color.ui=false status --short --branch --untracked-files=all; })");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,reply)),"display");
    }
    printf("PASS: native Git %s preserves repository safety without invoking Git\n",kind);
    return 0;
}

static int terminal_routing_dispatch(int fd,const char *kind) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-terminal-routing"),str(kind),empty);
    if(reply<0) fprintf(stderr,"Terminal routing %s returned %lld\n",kind,(long long)reply);
    CHECK(reply>0);
    if(!strcmp(kind,"output")) expect_text(reply,"Local output");
    else {
        const int run=!strcmp(kind,"run");
        const int64_t action=laxis_arena_car(memory,reply);
        expect_text(laxis_arena_car(memory,action),run ? "terminal-run" : "terminal-manage");
        const int64_t fields=laxis_arena_cdr(memory,action);
        expect_text(laxis_arena_car(memory,fields),"planner");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,fields)),run ? "echo fixture" : "display");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,reply)),"Terminal");
    }
    printf("PASS: native terminal %s routing preserves project scope without invoking a shell\n",kind);
    return 0;
}

static int chat_router_dispatch(int fd,const char *kind) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-chat-router"),str(kind),empty);
    if(reply<0) fprintf(stderr,"Chat router %s returned %lld\n",kind,(long long)reply);
    CHECK(reply>0);
    if(!strcmp(kind,"budget")) {
        CHECK(laxis_arena_kind(memory,reply)==3 && laxis_arena_scalar_payload(memory,reply)==25000);
    } else {
        const int64_t action=laxis_arena_car(memory,reply);
        if(!strcmp(kind,"send")) {
            expect_text(laxis_arena_car(memory,action),"chat-send");
            const int64_t args=laxis_arena_cdr(memory,action);
            expect_text(laxis_arena_car(memory,args),"beta");
            expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,args)),"Count this");
            const int64_t rows=laxis_arena_cdr(memory,reply);
            expect_text(laxis_arena_car(memory,rows),"Working with @assistant…");
            const int64_t working=laxis_arena_car(memory,laxis_arena_cdr(memory,rows));
            CHECK(laxis_arena_kind(memory,working)==4 && laxis_arena_scalar_payload(memory,working)==1);
        } else {
            expect_text(laxis_arena_car(memory,action),"chat-composer-clear");
            const int64_t history=laxis_arena_car(memory,laxis_arena_cdr(memory,reply));
            expect_text(laxis_arena_car(memory,laxis_arena_car(memory,history)),"user");
            expect_text(laxis_arena_car(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,history))),"activity");
        }
    }
    printf("PASS: native chat router %s creates the expected action without network access\n",kind);
    return 0;
}

static int chat_local_dispatch(int fd,const char *kind) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-chat-local"),str(kind),empty);
    if(reply<0) fprintf(stderr,"Local chat %s returned %lld\n",kind,(long long)reply);
    CHECK(reply>0);
    if(!strcmp(kind,"catalog")) {
        const int64_t models=laxis_arena_car(memory,reply);
        const int64_t first=laxis_arena_car(memory,models);
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,first)),"auto");
        const int64_t model=laxis_arena_car(memory,laxis_arena_cdr(memory,models));
        expect_text(laxis_arena_car(memory,model),"Beta");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,reply)),"Connected. Select a model.");
    } else if(!strcmp(kind,"history")) {
        const int64_t row=laxis_arena_car(memory,laxis_arena_car(memory,reply));
        expect_text(laxis_arena_car(memory,row),"assistant");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,row)),"partial answer");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,reply)),"");
    } else if(!strcmp(kind,"remember")) {
        CHECK(laxis_arena_kind(memory,reply)==4 && laxis_arena_scalar_payload(memory,reply)==1);
    } else {
        const int64_t before=laxis_arena_car(memory,reply);
        const int64_t after=laxis_arena_car(memory,laxis_arena_cdr(memory,reply));
        CHECK(laxis_arena_kind(memory,before)==4 && laxis_arena_scalar_payload(memory,before)==1);
        CHECK(laxis_arena_kind(memory,after)==4 && laxis_arena_scalar_payload(memory,after)==0);
    }
    printf("PASS: native local chat %s does not contact a provider\n",kind);
    return 0;
}

static int project_properties_dispatch(int fd,int kind) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t reply=laxis_studio_dispatch(&env,fd,
        str(kind==2 ? "ui-workspace-startup" : "ui-project-properties"),
        str(kind==2 ? "planner" : (kind==1 ? "1.0.2" : "invalid")),empty);
    if (reply<0) fprintf(stderr,"Project properties %d returned %lld\n",kind,(long long)reply);
    CHECK(reply>0);
    if (kind==2) expect_text(reply,"Startup saved");
    else {
        const int64_t action=laxis_arena_car(memory,reply);
        const int64_t fields=laxis_arena_cdr(memory,action);
        expect_text(laxis_arena_car(memory,fields),"Properties: base");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,reply)),
            kind ? "Updated version in projects/planner/modules/base/base.lxd" : "Invalid property value");
    }
    puts(kind==2 ? "PASS: native project settings persist the chosen startup project" :
        (kind ? "PASS: native module properties save a validated version" :
            "PASS: native project properties reject an invalid version without writing"));
    return 0;
}

static int export_handoff_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t reply=laxis_studio_dispatch(&env,fd,str("project-apk"),str("dependency"),empty);
    if (reply<0) fprintf(stderr,"Standalone APK handoff returned %lld\n",(long long)reply);
    CHECK(reply>0);
    const int64_t action=laxis_arena_car(memory,reply);
    expect_text(laxis_arena_car(memory,action),"save-native-build-inputs");
    int64_t fields=laxis_arena_cdr(memory,action);
    expect_text(laxis_arena_car(memory,fields),"dependency-native-apk-inputs.json");
    fields=laxis_arena_cdr(memory,fields);
    expect_text(laxis_arena_car(memory,laxis_arena_car(memory,fields)),"LAXIS-STANDALONE-INPUTS");
    expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,reply)),
        "Native APK build inputs ready to save. No APK has been built.");
    puts("PASS: native Project APK command hands off validated source inputs, not an interpreted app");
    return 0;
}

static int export_inputs_dispatch(int fd,int invalid) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t reply=laxis_studio_dispatch(&env,fd,str("standalone-native-inputs"),str("dependency"),empty);
    if (reply<0) fprintf(stderr,"Standalone export inputs returned %lld\n",(long long)reply);
    CHECK(reply>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,reply))==!invalid);
    int64_t rows=laxis_arena_cdr(memory,reply);
    if (invalid) {
        char expected[180];
        CHECK(snprintf(expected,sizeof expected,
            "projects/dependency/src/dep.lxs at byte %d: Provide exactly one dispatch with three distinct plain parameters.",
            invalid==2 ? 43 : 0)>0);
        expect_text(laxis_arena_car(memory,rows),expected);
        puts("PASS: standalone export capture rejects an invalid or repeated dispatch declaration");
    } else {
        const int64_t sources=laxis_arena_car(memory,laxis_arena_cdr(memory,rows));
        const int64_t entry=laxis_arena_car(memory,sources);
        CHECK(laxis_arena_cdr(memory,sources)==0);
        expect_text(laxis_arena_car(memory,entry),"projects/dependency/src/dep.lxs");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,entry)),
            "; comment retained\n(defn dispatch (event argument state) (throw (condition :error \"Never evaluated by capture\")))\n");
        puts("PASS: standalone export captures exact source bytes without calling dispatch");
    }
    return 0;
}

static int export_plan_dispatch(int fd,int symlink) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t reply=laxis_studio_dispatch(&env,fd,str("standalone-native-plan"),str("dependency"),empty);
    if (reply<0) fprintf(stderr,"Standalone export plan returned %lld\n",(long long)reply);
    CHECK(reply>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,reply))==!symlink);
    int64_t rows=laxis_arena_cdr(memory,reply);
    if (symlink) {
        expect_text(laxis_arena_car(memory,rows),
            "Assets must be distinct existing files under this project's assets/, using supported data or media extensions.");
        puts("PASS: standalone native preflight refuses a symlink asset");
    } else {
        expect_text(laxis_arena_car(memory,rows),"org.example.dependency");
        rows=laxis_arena_cdr(memory,rows);
        expect_text(laxis_arena_car(memory,rows),"Contatore 🌱");
        for (int i=0;i<5;i++) rows=laxis_arena_cdr(memory,rows);
        expect_text(laxis_arena_car(memory,rows),"projects/dependency/");
        rows=laxis_arena_cdr(memory,rows);
        expect_text(laxis_arena_car(memory,rows),"projects/dependency/src/dep.lxs");
        puts("PASS: standalone export preflight checks real app metadata without evaluating source");
    }
    return 0;
}

static int project_test_dispatch(int fd,int kind) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-project-test"),
        str(kind==2 ? "projects/planner/planner.lxp" : "projects/dependency/dependency.lxp"),empty);
    if (reply<0) fprintf(stderr,"project test %d returned %lld\n",kind,(long long)reply);
    CHECK(reply>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,reply))==(kind==0));
    int64_t rows=laxis_arena_cdr(memory,reply);
    const char *report[]={
        "PASS projects/dependency/tests/check.lxs\n1 native assertions passed\n",
        "FAIL projects/dependency/tests/check.lxs\nAssertion 1 at byte 0: Expected 6, got 5\n",
        "FAIL No linked native image for this project test."};
    expect_text(laxis_arena_car(memory,rows),report[kind]);
    rows=laxis_arena_cdr(memory,rows);
    expect_text(laxis_arena_car(memory,rows),kind==0 ?
        "1/1 configured tests passed" : (kind==1 ? "0/1 configured tests passed" : "0/0 configured tests passed"));
    expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,rows)),"Tests");
    puts(kind==0 ? "PASS: project Test executes a declared closed native assertion" :
        (kind==1 ? "PASS: project Test reports the exact failed native assertion" :
            "PASS: project Test rejects a dependency prelude that needs a linked image"));
    return 0;
}

static int project_run_dispatch(int fd,int needs_linker) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-project-run"),
        str(needs_linker ? "planner" : "dependency"),empty);
    if (reply<0) fprintf(stderr,"project run returned %lld\n",(long long)reply);
    CHECK(reply>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,reply))==!needs_linker);
    int64_t rows=laxis_arena_cdr(memory,reply);
    expect_text(laxis_arena_car(memory,rows),needs_linker ?
        "Project Run needs a linked native image for project dependencies.\n" : "5\n");
    rows=laxis_arena_cdr(memory,rows);
    expect_text(laxis_arena_car(memory,rows),needs_linker ? "Project run failed" : "Project run succeeded");
    expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,rows)),needs_linker ? "Problems" : "Console");
    puts(needs_linker ? "PASS: project Run refuses to ignore dependencies or interpret the project" :
        "PASS: project Run reaches and executes the validated native ARM64 entry");
    return 0;
}

static int dependency_edit_dispatch(int fd,int cycle) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-project-dependency"),
        str(cycle ? "cycle" : "valid"),empty);
    if (reply<0) fprintf(stderr,"dependency edit returned %lld\n",(long long)reply);
    CHECK(reply>0);
    if (cycle) {
        const struct text_view diagnostic=laxis_arena_text_view(memory,reply);
        const char prefix[]="Circular dependency: ";
        CHECK(diagnostic.data && diagnostic.length>sizeof prefix-1 &&
            !memcmp(diagnostic.data,prefix,sizeof prefix-1));
    } else expect_text(reply,"Dependency added");
    puts(cycle ? "PASS: dependency edit rejects a cycle before writing" :
        "PASS: dependency edit writes a validated, versioned module dependency");
    return 0;
}

static int agent_task_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const char *request[]={
        "(\"planner\" \"build-file\" \"src/base.lxs\" \"Release\")",
        "(\"planner\" \"build-file\" \"../dependency/src/dep.lxs\" \"Debug\")",
        "(\"planner\" \"log\" \"\" \"Debug\")",
        "(\"planner\" \"test\" \"\" \"Debug\")"};
    const char *expected[]={
        "PHASE build-file [Release]\n  PASS projects/planner/src/base.lxs -> build-asm/projects/planner/src/base.lxs/module.S\n\nPASS TASK\n",
        "FAIL Invalid project-relative path",
        "PHASE build-file [Release]\n  PASS projects/planner/src/base.lxs -> build-asm/projects/planner/src/base.lxs/module.S\n\nPASS TASK\n",
        "PHASE test [Debug]\nFAIL No linked native image for this project test.\nFAIL TASK\n"};
    for (size_t j=0;j<sizeof request/sizeof *request;j++) {
        const int64_t reply=laxis_studio_dispatch(&env,fd,str("agent-task"),str(request[j]),empty);
        if (reply<0) fprintf(stderr,"agent task %zu returned %lld\n",j,(long long)reply);
        CHECK(reply>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,reply))==(j==0 || j==2));
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,reply)),expected[j]);
    }
    const int64_t profile=laxis_studio_dispatch(&env,fd,str("ui-project-data"),str("current"),empty);
    expect_symbol(profile,"Debug");
    puts("PASS: native agent task validates its input, builds and persists its report without changing the Studio profile");
    return 0;
}

static int module_clean_dispatch(int fd,int protected_leaf) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-module-clean"),empty,empty);
    if (protected_leaf) {
        CHECK(reply==-63);
        puts("PASS: module Clean refuses a symlink output");
    } else {
        CHECK(reply>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,reply))==1);
        const int64_t rows=laxis_arena_cdr(memory,reply);
        expect_text(laxis_arena_car(memory,rows),"Build artifacts cleaned");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,rows)),"Output");
        puts("PASS: module Clean removes only planned outputs and accepts an already clean tree");
    }
    return 0;
}

static int module_build_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    for (int attempt=0;attempt<3;attempt++) {
        const int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-module-build"),
            str(attempt==2 ? "force" : "normal"),empty);
        if (reply<0) fprintf(stderr,"Module build attempt %d returned %lld\n",attempt,(long long)reply);
        CHECK(reply>0);
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,reply))==1);
        int64_t rows=laxis_arena_cdr(memory,reply);
        const struct text_view report=laxis_arena_text_view(memory,laxis_arena_car(memory,rows));
        char expected[300];
        const int size=snprintf(expected,sizeof expected,
            "Native ARM64 project/module assembly preview (not linked).\n"
            "  %s projects/planner/src/base.lxs -> build-asm/projects/planner/src/base.lxs/module.S\n",
            attempt==1 ? "CACHED" : "PASS");
        CHECK(size>0 && (size_t)size<sizeof expected);
        CHECK(report.data && report.length==(size_t)size && !memcmp(report.data,expected,(size_t)size));
        rows=laxis_arena_cdr(memory,rows);
        expect_text(laxis_arena_car(memory,rows),"ARM64 project/module assembly written (unlinked)");
        expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,rows)),"Output");
    }
    puts("PASS: module Build reuses matching output and Rebuild emits it again");
    return 0;
}

static int workspace_build_dispatch(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const char *path[]={"projects/dependency/src/dep.lxs","projects/planner/src/base.lxs","projects/planner/src/main.lxs"};
    for (int attempt=0;attempt<3;attempt++) {
        if (attempt==2) {
            const int artifact=openat(fd,"build-asm/projects/planner/src/base.lxs/module.S",
                O_WRONLY|O_TRUNC|O_NOFOLLOW|O_CLOEXEC);
            CHECK(artifact>=0);
            CHECK(write(artifact,"edited",6)==6);
            CHECK(close(artifact)==0);
        }
        int64_t reply=laxis_studio_dispatch(&env,fd,str("ui-workspace-build"),empty,empty);
        if (reply<0) fprintf(stderr,"Workspace build attempt %d returned %lld (slots=%llu, text=%llu)\n",
            attempt,(long long)reply,(unsigned long long)((const uint64_t *)memory)[0],
            (unsigned long long)((const uint64_t *)memory)[2]);
        CHECK(reply>0);
        char expected[1024]="Native ARM64 workspace assembly preview (not linked).\n";
        size_t used=strlen(expected);
        for (size_t j=0;j<sizeof path/sizeof *path;j++) {
            const char *result=(attempt==0 || (attempt==2 && j==1)) ? "PASS" : "CACHED";
            const int n=snprintf(expected+used,sizeof expected-used,"  %s %s -> build-asm/%s/module.S\n",
                result,path[j],path[j]);
            CHECK(n>0 && (size_t)n<sizeof expected-used);
            used+=(size_t)n;
        }
        expect_text(laxis_arena_car(memory,reply),expected);
        reply=laxis_arena_cdr(memory,reply);
        expect_text(laxis_arena_car(memory,reply),"ARM64 workspace assembly written (unlinked)");
        reply=laxis_arena_cdr(memory,reply);
        expect_text(laxis_arena_car(memory,reply),"Output");
    }
    puts("PASS: native workspace assembly follows dependency order, reuses output and regenerates an edited artifact");
    return 0;
}

static int layout_migration_test(int fd,int legacy) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    const int64_t reply=laxis_studio_dispatch(&env,fd,str("layout-migrate"),empty,empty);
    if (reply<0) fprintf(stderr,"Layout migration returned %lld (slots=%llu, text=%llu)\n",
        (long long)reply,(unsigned long long)((const uint64_t *)memory)[0],
        (unsigned long long)((const uint64_t *)memory)[2]);
    CHECK(reply>0);
    expect_text(laxis_arena_car(memory,reply),legacy ?
        "Adaptive default active; previous layouts backed up in ide/layout-backups/1" : "Layout ready");
    const int64_t tail=laxis_arena_cdr(memory,reply);
    expect_symbol(laxis_arena_car(memory,tail),legacy ? "auto" : "wide");
    expect_symbol(laxis_arena_car(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,tail))),"layout");
    puts("PASS: native dispatcher restores the original adaptive layout and migration marker");
    return 0;
}

static int layout_dispatch_test(int fd) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,empty,empty,&out)==0);
    CHECK(out.phase==LAXIS_STUDIO_LAUNCH_RUNNING);

    const int64_t doc=layout_payload(laxis_studio_dispatch(&env,fd,str("layout-document"),empty,empty),1);
    expect_symbol(laxis_arena_car(memory,doc),"lxd");
    const int64_t kind=laxis_arena_car(memory,laxis_arena_cdr(memory,doc));
    expect_symbol(laxis_arena_car(memory,laxis_arena_cdr(memory,kind)),"layout");

    int64_t line=layout_payload(laxis_studio_dispatch(&env,fd,str("layout-datum"),
        str("[root -9223372036854775808 #x7fffffffffffffff -4097 . true]"),empty),1);
    expect_symbol(laxis_arena_car(memory,line),"root");
    const int64_t values[]={INT64_MIN,INT64_MAX,-4097};
    for (size_t i=0;i<sizeof values/sizeof *values;++i) {
        line=laxis_arena_cdr(memory,line);
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,line))==values[i]);
    }
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_cdr(memory,line))==1);
    CHECK(layout_payload(laxis_studio_dispatch(&env,fd,str("layout-datum"),str("nil"),empty),1)==0);

    const char *invalid[]={"(a) (b)", "(a .)", "(partial 9223372036854775808)", "(#@eval)", "[missing)"};
    for (size_t i=0;i<sizeof invalid/sizeof *invalid;++i)
        expect_text(layout_payload(laxis_studio_dispatch(&env,fd,str("layout-datum"),str(invalid[i]),empty),0),
            "Expected one valid layout datum");
    expect_text(laxis_studio_dispatch(&env,fd,str("layout-repr"),
        str("[root -9223372036854775808 true \"a\\b\\f\" . tail]"),empty),
        "(root -9223372036854775808 true \"a\\b\\f\" . tail)");
    CHECK(!env.open);
    puts("PASS: native dispatcher round-trips layout data, reads the shipped layout, and rejects malformed input");
    return 0;
}

static int dispatch_test(int fd,int fail) {
    const struct laxis_studio_text empty={0,0};
    struct laxis_studio_launch_result out;
    CHECK(laxis_studio_dispatch(&env,fd,str("tick"),empty,empty)==-50);
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,
        str(fail ? "fail" : "argument"),str("editor ✓"),&out)==(fail ? -52 : 0));
    CHECK(!env.studio_entry_fd_plus_one && !env.open);
    CHECK(out.first_stage.phase==LAXIS_STUDIO_STAGE_COMPLETE);
    if (fail) {
        CHECK(out.phase==LAXIS_STUDIO_LAUNCH_INIT_REQUEST && out.status==-52 && !out.value);
        CHECK(laxis_studio_dispatch(&env,fd,str("tick"),empty,empty)==-50);
        return 0;
    }
    CHECK(out.phase==LAXIS_STUDIO_LAUNCH_RUNNING && out.value>0);
    expect_text(laxis_arena_car(memory,out.value),"argument");
    int64_t reply=laxis_arena_cdr(memory,out.value);
    expect_text(laxis_arena_car(memory,reply),"editor ✓");
    reply=laxis_arena_cdr(memory,reply);
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,reply))==1);
    CHECK(laxis_timer_clock_value(&session.timers)==0);
    const int wrong=open(".",O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    CHECK(wrong>=0);
    CHECK(laxis_studio_dispatch(&env,wrong,str("tick"),empty,empty)==-50);
    close(wrong);
    CHECK(laxis_studio_dispatch(&env,fd,str("init"),empty,empty)==-3);
    CHECK(laxis_studio_dispatch(&env,fd,str("tick"),(struct laxis_studio_text){0,1},empty)==-3);
    CHECK(laxis_studio_dispatch(&env,fd,str("tick"),(struct laxis_studio_text){(const unsigned char*)"x",1048577},empty)==-3);
    static const unsigned char oversized_for_arena[STUDIO_TEST_TEXT]={0};
    uint64_t before[4],after[4];
    memcpy(before,memory,sizeof before);
    CHECK(laxis_studio_dispatch(&env,fd,str("tick"),
        (struct laxis_studio_text){oversized_for_arena,sizeof oversized_for_arena},empty)==-53);
    memcpy(after,memory,sizeof after);
    CHECK(!memcmp(before,after,sizeof before) && !env.open && laxis_timer_clock_value(&session.timers)==0);
    CHECK(laxis_studio_dispatch(&env,fd,str("fail"),empty,empty)==-52);
    CHECK(!env.studio_entry_fd_plus_one && !env.open);
    reply=laxis_studio_dispatch(&env,fd,str("tick"),empty,str("updated"));
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,reply))==1);
    reply=laxis_arena_cdr(memory,reply);
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,reply))==2);
    expect_text(laxis_arena_car(memory,laxis_arena_cdr(memory,reply)),"updated");
    reply=laxis_studio_dispatch(&env,fd,str("read"),str("arg"),empty);
    expect_text(laxis_arena_car(memory,reply),"read");
    reply=laxis_arena_cdr(memory,reply);
    expect_text(laxis_arena_car(memory,reply),"arg");
    reply=laxis_arena_cdr(memory,reply);
    expect_text(laxis_arena_car(memory,reply),"");
    reply=laxis_arena_cdr(memory,reply);
    expect_text(laxis_arena_car(memory,reply),"(lxd (kind layout-preferences) (name \"layout-preferences\") (payload (wide false)))\n");
    CHECK(!env.studio_entry_fd_plus_one && !env.open);
    reply=laxis_studio_dispatch(&env,fd,str("wiki-data"),empty,empty);
    CHECK(reply>0);
    for (int64_t i=0;i<2;++i) {
        const struct laxis_studio_text mapped=laxis_aot_studio_wiki_source_view(i);
        const struct text_view value=laxis_arena_text_view(memory,laxis_arena_car(memory,reply));
        const char *prefix=i==0 ? "(lxd (kind wiki-entries)" : "(lxd (kind wiki-terms)";
        CHECK(mapped.length>1000 && mapped.length<=262144);
        CHECK(value.data==mapped.data && value.length==(uint64_t)mapped.length);
        CHECK(!memcmp(value.data,prefix,strlen(prefix)));
        reply=laxis_arena_cdr(memory,reply);
    }
    CHECK(reply==0 && !env.studio_entry_fd_plus_one && !env.open);
    puts("PASS: native Studio reads its exact linked Wiki data without copying it into the arena");
    reply=laxis_studio_dispatch(&env,fd,str("wiki-lookup"),str("CONS"),empty);
    if (reply<0) fprintf(stderr,"Wiki lookup returned %lld (slots=%llu, text=%llu)\n",
        (long long)reply,(unsigned long long)((const uint64_t *)memory)[0],
        (unsigned long long)((const uint64_t *)memory)[2]);
    const struct text_view wiki=laxis_arena_text_view(memory,reply);
    static const char expected[]="cons\nConstructs a pair";
    CHECK(wiki.data && wiki.length>=sizeof expected-1 && !memcmp(wiki.data,expected,sizeof expected-1));
    expect_text(laxis_studio_dispatch(&env,fd,str("wiki-lookup"),str("no-such-wiki-topic-4721"),empty),
        "No Wiki entries found.");
    puts("PASS: the shipped Wiki loads lazily and returns original text through the native dispatcher");
    puts("PASS: native init and later requests share one timer session and the same workspace");
    return 0;
}

int main(int argc,char **argv) {
    CHECK(argc==3);
    const int fd=open(argv[1],O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    struct laxis_studio_launch_result out;
    CHECK(fd>=0);
    CHECK(laxis_app_arena_init(memory,sizeof memory,STUDIO_TEST_SLOTS,STUDIO_TEST_TEXT)==0);
    CHECK(laxis_environment_init(&env,memory,frames,16,rows,256)==0);
    if (!strncmp(argv[2],"dispatch",8)) {
        const int ret=!strcmp(argv[2],"dispatch-layout") ? layout_dispatch_test(fd) :
            !strcmp(argv[2],"dispatch-ui-actions") ? ui_actions_test(fd) :
            !strcmp(argv[2],"dispatch-pin-chat") ? pin_chat_dispatch(fd) :
            !strcmp(argv[2],"dispatch-workspace-build") ? workspace_build_dispatch(fd) :
            !strcmp(argv[2],"dispatch-module-build") ? module_build_dispatch(fd) :
            !strcmp(argv[2],"dispatch-agent-task") ? agent_task_dispatch(fd) :
            !strcmp(argv[2],"dispatch-project-run") ? project_run_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-project-test-pass") ? project_test_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-project-test-fail") ? project_test_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-project-test-linked") ? project_test_dispatch(fd,2) :
            !strcmp(argv[2],"dispatch-export-plan") ? export_plan_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-export-inputs") ? export_inputs_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-export-handoff") ? export_handoff_dispatch(fd) :
            !strcmp(argv[2],"dispatch-properties-invalid") ? project_properties_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-properties-version") ? project_properties_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-properties-startup") ? project_properties_dispatch(fd,2) :
            !strncmp(argv[2],"dispatch-chat-local-",20) ? chat_local_dispatch(fd,argv[2]+20) :
            !strncmp(argv[2],"dispatch-chat-router-",21) ? chat_router_dispatch(fd,argv[2]+21) :
            !strncmp(argv[2],"dispatch-terminal-routing-",26) ? terminal_routing_dispatch(fd,argv[2]+26) :
            !strncmp(argv[2],"dispatch-git-routing-",21) ? git_routing_dispatch(fd,argv[2]+21) :
            !strcmp(argv[2],"dispatch-git-tabs") ? git_tabs_dispatch(fd) :
            !strcmp(argv[2],"dispatch-git-repository-ready") ? git_repository_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-git-repository-capped") ? git_repository_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-git-comparison-valid") ? git_comparison_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-git-comparison-unsafe") ? git_comparison_dispatch(fd,0) :
            !strncmp(argv[2],"dispatch-git-editor-",20) ? git_editor_dispatch(fd,argv[2]+20) :
            !strcmp(argv[2],"dispatch-git-conflict-confirm") ? git_conflict_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-git-conflict-stale") ? git_conflict_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-laxon-roundtrip") ? laxon_roundtrip_dispatch(fd) :
            !strcmp(argv[2],"dispatch-laxon-dom") ? laxon_dom_dispatch(fd) :
            !strcmp(argv[2],"dispatch-laxon-number") ? laxon_number_dispatch(fd) :
            !strcmp(argv[2],"dispatch-laxon-string") ? laxon_string_dispatch(fd) :
            !strcmp(argv[2],"dispatch-text-valid-utf8") ? valid_utf8_dispatch(fd) :
            !strcmp(argv[2],"dispatch-git-admin-guarded") ? git_admin_dispatch(fd) :
            !strcmp(argv[2],"dispatch-device-capabilities") ? device_capabilities_dispatch(fd) :
            !strcmp(argv[2],"dispatch-callable-slots") ? callable_slots_dispatch(fd) :
            !strcmp(argv[2],"dispatch-numeric-functions") ? numeric_functions_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-division") ? native_division_dispatch(fd) :
            !strcmp(argv[2],"dispatch-fixed-primitives") ? fixed_primitives_dispatch(fd) :
            !strcmp(argv[2],"dispatch-variadic-list") ? variadic_list_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-predicates") ? native_predicates_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-sequences") ? native_sequences_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-bigint") ? native_bigint_dispatch(fd) :
            !strcmp(argv[2],"dispatch-first-class-error") ? first_class_error_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-dictionary") ? native_dictionary_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-condition-values") ? native_condition_values_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-condition-trace") ? native_condition_trace_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-syntax-scope") ? native_syntax_scope_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-condition-handlers") ? native_condition_handlers_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-values") ? native_values_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-syntax-origin") ? native_syntax_origin_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-syntax-map") ? native_syntax_map_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-forwarding") ? native_forwarding_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-try-cleanup") ? native_try_cleanup_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-nontail") ? native_nontail_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-gensym") ? native_gensym_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-codepoints") ? native_codepoints_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-indexed") ? native_indexed_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-array-list") ? native_array_list_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-bounded-queue") ? native_bounded_queue_dispatch(fd) :
            !strcmp(argv[2],"dispatch-compiler-inspector") ? compiler_inspector_dispatch(fd) :
            !strcmp(argv[2],"dispatch-save-all") ? save_all_dispatch(fd) :
            !strcmp(argv[2],"dispatch-create-module") ? create_module_dispatch(fd) :
            !strcmp(argv[2],"dispatch-create-project") ? create_project_dispatch(fd) :
            !strcmp(argv[2],"dispatch-create-source") ? create_source_dispatch(fd) :
            !strcmp(argv[2],"dispatch-native-build-match") ? request_build_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-native-build-mismatch") ? request_build_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-layout-native-edits") ? layout_edits_dispatch(fd) :
            !strcmp(argv[2],"dispatch-layout-style-route") ? layout_style_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-layout-designer-route") ? layout_style_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-layout-draft-route") ? layout_draft_route_dispatch(fd) :
            !strcmp(argv[2],"dispatch-github-response") ? github_response_dispatch(fd) :
            !strcmp(argv[2],"dispatch-git-origin-valid") ? git_origin_stash_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-git-origin-unsafe") ? git_origin_stash_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-git-dependencies-current") ? git_dependencies_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-git-dependencies-stale") ? git_dependencies_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-git-sequencer-current") ? git_sequencer_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-git-sequencer-stale") ? git_sequencer_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-git-history-report") ? git_history_report_dispatch(fd) :
            !strcmp(argv[2],"dispatch-git-partial-guarded") ? git_partial_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-git-partial-stale") ? git_partial_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-export-bad-dispatch") ? export_inputs_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-export-duplicate-dispatch") ? export_inputs_dispatch(fd,2) :
            !strcmp(argv[2],"dispatch-export-symlink") ? export_plan_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-project-run-linked") ? project_run_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-dependency-cycle") ? dependency_edit_dispatch(fd,1) :
            !strcmp(argv[2],"dispatch-dependency-add") ? dependency_edit_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-module-clean") ? module_clean_dispatch(fd,0) :
            !strcmp(argv[2],"dispatch-module-clean-protected") ? module_clean_dispatch(fd,1) :
            !strncmp(argv[2],"dispatch-project-profile-",25) ? project_profile_dispatch(fd,!strcmp(argv[2],"dispatch-project-profile-read")) :
            !strncmp(argv[2],"dispatch-project-plan-",22) ? project_plan_dispatch(fd,argv[2]+22) :
            !strcmp(argv[2],"dispatch-scalar-run") ? scalar_run_dispatch(fd) :
            !strncmp(argv[2],"dispatch-scalar-",16) ? scalar_ir_dispatch(fd,argv[2]+16) :
            !strncmp(argv[2],"dispatch-file-build",19) ? file_build_dispatch(fd,!strcmp(argv[2],"dispatch-file-build-reject")) :
            !strncmp(argv[2],"dispatch-stock",14) ? stock_test_dispatch(fd,!strcmp(argv[2],"dispatch-stock-stale")) :
            !strncmp(argv[2],"dispatch-migrate",16) ? layout_migration_test(fd,!strcmp(argv[2],"dispatch-migrate-legacy")) :
            dispatch_test(fd,!strcmp(argv[2],"dispatch-fail"));
        close(fd);
        return ret;
    }
    CHECK(laxis_studio_launch_with_init(&env,fd,&session,timers,4,events,4,
        str(""),str(""),&out)==-50);
    CHECK(!env.timer_session);
    CHECK(laxis_studio_launch(&env,fd,&session,timers,0,events,4,&out)==-3);
    CHECK(out.phase==LAXIS_STUDIO_LAUNCH_SERVICES && !env.timer_session);
    CHECK(laxis_studio_launch(&env,-1,&session,timers,4,events,4,&out)==-60);
    CHECK(out.phase==LAXIS_STUDIO_LAUNCH_FIRST_STAGE && !env.timer_session);
    /* A failed native launch consumes its owner. Recreate that owner as
     * the Android startup path does, rather than retrying a bound image. */
    CHECK(laxis_app_arena_init(memory,sizeof memory,STUDIO_TEST_SLOTS,STUDIO_TEST_TEXT)==0);
    CHECK(laxis_environment_init(&env,memory,frames,16,rows,256)==0);
    const int64_t status=laxis_studio_launch(&env,fd,&session,timers,4,events,4,&out);
    CHECK(out.first_stage.phase==LAXIS_STUDIO_STAGE_COMPLETE && out.first_stage.files_created==0);
    if (!env.timer_session || (!strcmp(argv[2],"good") && status<0))
        fprintf(stderr,"launch %s failed: phase=%lld status=%lld rows=%lld slots=%llu\n",
            argv[2],(long long)out.phase,(long long)status,(long long)env.committed_rows,
            (unsigned long long)((const uint64_t *)memory)[0]);
    CHECK(env.timer_session==&session);
    CHECK(laxis_environment_lookup(&env,0,(const unsigned char *)"tabs",4,0)>0);
    const int good=!strcmp(argv[2],"good");
    const int default_accessory=!strcmp(argv[2],"missing") || !strcmp(argv[2],"malformed");
    const char *expected_mode=(good || !strcmp(argv[2],"fail")) ? "wide" : "auto";
    const int64_t mode=laxis_environment_lookup(&env,0,(const unsigned char*)"layout-mode-override",20,0);
    const int64_t accessory=laxis_environment_lookup(&env,0,(const unsigned char*)"layout-accessory-enabled",24,0);
    const struct text_view mode_name=laxis_arena_symbol_view(memory,mode);
    CHECK(mode_name.data && mode_name.length==strlen(expected_mode) &&
        !memcmp(mode_name.data,expected_mode,mode_name.length));
    CHECK(accessory>0 && laxis_arena_scalar_payload(memory,accessory)==default_accessory);
    if (!good) {
        CHECK(status==-52 && out.phase==LAXIS_STUDIO_LAUNCH_ENTRY && out.value==0);
    } else {
        CHECK(status==0 && out.phase==LAXIS_STUDIO_LAUNCH_RUNNING && out.value>0);
        const char *names[]={"tabs","active","dark"};
        int64_t list=out.value;
        for (size_t i=0;i<sizeof names/sizeof *names;++i) {
            const int64_t expected=laxis_environment_lookup(&env,0,
                (const unsigned char*)names[i],(int64_t)strlen(names[i]),0);
            CHECK(expected>0 && laxis_arena_car(memory,list)==expected);
            list=laxis_arena_cdr(memory,list);
        }
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,list))==42);
        list=laxis_arena_cdr(memory,list);
        static const char expected[]="(lxd (kind layout-preferences) (name \"layout-preferences\") (payload (wide false)))\n";
        const struct text_view view=laxis_arena_text_view(memory,laxis_arena_car(memory,list));
        CHECK(view.length==sizeof(expected)-1 && !memcmp(view.data,expected,view.length));
        list=laxis_arena_cdr(memory,list);
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,list))==0);
        list=laxis_arena_cdr(memory,list);
        CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,list))==8);
        CHECK(laxis_arena_cdr(memory,list)==0);
    }
    const char *pref_cases[]={
        "(lxd (kind layout-preferences) (name \"layout-preferences\") (payload (compact false)))",
        "[lxd [kind layout-preferences] [name \"layout-preferences\"] [payload [legacy true]]]",
        "(lxd (kind layout-preferences) (name \"layout-preferences\") (payload (unknown false)))",
        "(lxd (kind layout-preferences) (name \"layout-preferences\") (payload (wide nil)))",
        "(lxd (kind layout-preferences) (name \"layout-preferences\") (payload (wide)))",
        "(lxd (kind layout-preferences) (name layout-preferences) (payload (wide true)))",
        "(lxd (kind layout-preferences) (name \"layout-preferences\") (payload (wide true))) ()"
    };
    const int64_t pref_expected[]={6,13,2,9,0,0,0};
    for (size_t i=0;i<sizeof pref_cases/sizeof *pref_cases;++i) {
        const int64_t text=laxis_arena_text(memory,(const unsigned char*)pref_cases[i],(int64_t)strlen(pref_cases[i]));
        CHECK(text>0);
        const int64_t code=laxis_native_layout_preferences(&env,text);
        if (!pref_expected[i]) CHECK(code==0);
        else CHECK(code>0 && laxis_arena_scalar_payload(memory,code)==pref_expected[i]);
    }
    static const char panes[]="(lxd (kind panel-sizes) (name \"panel-sizes\") (payload ((wide \"tool\" -240 320) (legacy \"chat\" -300 256) (expanded \"chat\" -300 400))))";
    const int64_t pane_text=laxis_arena_text(memory,(const unsigned char *)panes,sizeof panes-1);
    const int64_t panel_result=laxis_native_layout_panel_values(&env,pane_text);
    CHECK(panel_result>0 && laxis_arena_scalar_payload(memory,laxis_arena_car(memory,panel_result))==1);
    const int64_t panels=laxis_arena_cdr(memory,panel_result);
    const int64_t row=laxis_arena_car(memory,panels);
    const struct text_view variant=laxis_arena_symbol_view(memory,laxis_arena_car(memory,row));
    CHECK(variant.data && variant.length==4 && !memcmp(variant.data,"wide",4));
    const int64_t fields=laxis_arena_cdr(memory,row);
    expect_text(laxis_arena_car(memory,fields),"tool");
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,fields)))==-240);
    const int64_t next=laxis_arena_cdr(memory,panels);
    CHECK(next>0 && laxis_arena_cdr(memory,next)==0);
    static const char empty_panes[]="(lxd (kind panel-sizes) (name \"panel-sizes\") (payload nil))";
    const int64_t empty_text=laxis_arena_text(memory,(const unsigned char *)empty_panes,sizeof empty_panes-1);
    const int64_t empty_result=laxis_native_layout_panel_values(&env,empty_text);
    CHECK(empty_result>0 && laxis_arena_cdr(memory,empty_result)==0);
    const char *invalid_pref=pref_cases[2];
    const int64_t pref_text=laxis_arena_text(memory,(const unsigned char *)invalid_pref,(int64_t)strlen(invalid_pref));
    const int64_t pref_values=laxis_native_layout_preference_values(&env,pref_text);
    CHECK(pref_values>0 && laxis_arena_car(memory,pref_values)==0);
    CHECK(laxis_arena_scalar_payload(memory,laxis_arena_car(memory,laxis_arena_cdr(memory,pref_values)))==0);
    CHECK(out.status==status && env.studio_entry_fd_plus_one==0);
    const char *names[]={"../x.lxd","/etc/layout.lxd","ide//x.lxd","ide/panel-sizes.lxd",
        "ide/link.lxd","ide/pipe.lxd","ide/huge.lxd"};
    const int64_t errors[]={-61,-61,-61,-62,-63,-63,-64};
    for (size_t i=0;i<sizeof names/sizeof *names;++i) {
        const int64_t path=laxis_arena_text(memory,(const unsigned char*)names[i],(int64_t)strlen(names[i]));
        CHECK(path>0 && laxis_native_studio_workspace_read(&env,path)==-3);
        env.studio_entry_fd_plus_one=fd+1;
        CHECK(laxis_native_studio_workspace_read(&env,path)==errors[i]);
        env.studio_entry_fd_plus_one=0;
    }
    CHECK(laxis_studio_launch(&env,fd,&session,timers,4,events,4,&out)==-50);
    CHECK(out.phase==LAXIS_STUDIO_LAUNCH_SOURCE);
    close(fd);
    return 0;
}
