/* Offline AAPCS64 checks. No C object from this test is shipped. */
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct View { const unsigned char *data; size_t size; };
long laxis_arena_init(void *,size_t,size_t,size_t);
long laxis_arena_text(void *,const void *,size_t);
struct View laxis_arena_text_view(void *,size_t);
long laxis_arena_cons(void *,size_t,size_t);
long laxis_arena_car(void *,size_t);
long laxis_arena_cdr(void *,size_t);
#define CHECK(condition) do { if (!(condition)) { fprintf(stderr,"case at line %d failed\n",__LINE__);return 1; } } while (0)
#if !defined(LAXIS_TEST_HEAP_ROOTS) && !defined(LAXIS_TEST_HEAP_SPARSE)
int main(void) {
    _Alignas(8) unsigned char memory[32+7*32+16], snapshot[sizeof memory];
    memset(memory,0x71,sizeof memory);
    memcpy(snapshot,memory,sizeof memory);
    CHECK(laxis_arena_init(memory,sizeof memory-1,7,16)==-1);
    CHECK(laxis_arena_init(memory+1,sizeof memory-1,7,0)==-1);
    CHECK(laxis_arena_init(memory,sizeof memory,4097,0)==-1);
    CHECK(laxis_arena_init(memory,sizeof memory,1,1048577)==-1);
    CHECK(memcmp(memory,snapshot,sizeof memory)==0);
    CHECK(laxis_arena_init(memory,sizeof memory,7,16)==0);
    CHECK(laxis_arena_car(memory,0)==0 && laxis_arena_cdr(memory,0)==0);
    CHECK(laxis_arena_text_view(memory,1).data==NULL);
    char original[]={'a',0,'b','\n'};
    CHECK(laxis_arena_text(memory,original,4)==1);
    original[0]='x';
    struct View first=laxis_arena_text_view(memory,1);
    CHECK(first.size==4 && memcmp(first.data,"a\0b\n",4)==0);
    CHECK(laxis_arena_text(memory,first.data,4)==2);
    CHECK(laxis_arena_text(memory,NULL,0)==3);
    CHECK(laxis_arena_text_view(memory,3).data!=NULL && laxis_arena_text_view(memory,3).size==0);
    CHECK(laxis_arena_cons(memory,2,0)==4);
    CHECK(laxis_arena_cons(memory,1,4)==5);
    CHECK(laxis_arena_car(memory,5)==1 && laxis_arena_cdr(memory,5)==4);
    CHECK(laxis_arena_car(memory,4)==2 && laxis_arena_cdr(memory,4)==0);
    CHECK(laxis_arena_car(memory,1)==-1 && laxis_arena_cdr(memory,SIZE_MAX)==-1);
    CHECK(laxis_arena_text_view(memory,5).data==NULL);
    memcpy(snapshot,memory,sizeof memory);
    CHECK(laxis_arena_cons(memory,6,0)==-1);
    CHECK(laxis_arena_text(memory,NULL,1)==-1);
    CHECK(laxis_arena_text(memory,"oversized",9)==-1);
    CHECK(laxis_arena_text(memory,(void *)(UINTPTR_MAX-2),4)==-1);
    CHECK(memcmp(memory,snapshot,sizeof memory)==0);
    CHECK(laxis_arena_text(memory,"12345678",8)==6);
    CHECK(laxis_arena_text(memory,"X",1)==-1);
    CHECK(laxis_arena_cons(memory,5,6)==7);  /* dotted pair */
    CHECK(laxis_arena_cdr(memory,7)==6);
    CHECK(laxis_arena_cons(memory,0,0)==-1);
    CHECK(laxis_arena_text_view(memory,6).size==8);
    CHECK(laxis_arena_init(memory,sizeof memory,7,16)==0);
    CHECK(laxis_arena_car(memory,7)==-1 && laxis_arena_text_view(memory,6).data==NULL);
    return 0;
}
#elif defined(LAXIS_TEST_HEAP_ROOTS)
/* Test-only ABI oracle; assertions run against the real native LAXIS code. */
#include "runtime-bindings.h"
#include "timer-session.h"
#define CHECK_OFFSET(s,f,w) _Static_assert(offsetof(struct s,f)==8*(w), #f)
CHECK_OFFSET(laxis_environment,studio_source_bytes,18);
CHECK_OFFSET(laxis_environment,studio_source_length,19);
CHECK_OFFSET(laxis_environment,studio_source_handle,20);
CHECK_OFFSET(laxis_environment,studio_linked_functions,21);
CHECK_OFFSET(laxis_environment,studio_car_function,1045);
CHECK_OFFSET(laxis_environment,studio_literals,1046);
CHECK_OFFSET(laxis_environment,studio_watch_frame,2070);
CHECK_OFFSET(laxis_environment,studio_watch_frame_class,2071);
CHECK_OFFSET(laxis_environment,studio_watch_macro_class,2072);
CHECK_OFFSET(laxis_environment,boxed_boolean,2073);
CHECK_OFFSET(laxis_environment,boxed_unit,2075);
CHECK_OFFSET(laxis_environment,boxed_small_word,2076);
CHECK_OFFSET(laxis_environment,studio_primitive_functions,2213);
_Static_assert(LAXIS_STUDIO_LITERAL_SLOTS==512 && sizeof(struct laxis_studio_literal)==16 &&
    offsetof(struct laxis_studio_literal,value)==8 && LAXIS_STUDIO_LINKED_FUNCTIONS==1024 &&
    LAXIS_TIMER_FUNCTION_COUNT==9 &&
    sizeof(((struct laxis_environment*)0)->boxed_boolean)==2*8 &&
    sizeof(((struct laxis_environment*)0)->boxed_small_word)==137*8 &&
    sizeof(((struct laxis_environment*)0)->studio_primitive_functions)==94*8,"cache bounds");
CHECK_OFFSET(laxis_environment,native_trace_frame,2307);
CHECK_OFFSET(laxis_environment,native_handler_group,2308);
CHECK_OFFSET(laxis_timer_session,timers,1);
CHECK_OFFSET(laxis_timer_session,events,9);
CHECK_OFFSET(laxis_timer_session,functions,16);
_Static_assert(sizeof(struct laxis_timer_session)==25*8,"timer session");
CHECK_OFFSET(laxis_environment,frames,1); CHECK_OFFSET(laxis_environment,rows,2);
CHECK_OFFSET(laxis_environment,frame_capacity,3); CHECK_OFFSET(laxis_environment,row_capacity,4);
CHECK_OFFSET(laxis_environment,frames_used,5); CHECK_OFFSET(laxis_environment,rows_used,6);
CHECK_OFFSET(laxis_environment,committed_frames,7); CHECK_OFFSET(laxis_environment,committed_rows,8);
CHECK_OFFSET(laxis_environment,open,9); CHECK_OFFSET(laxis_environment,timer_session,14);
CHECK_OFFSET(laxis_timer_queue,ticking,5); CHECK_OFFSET(laxis_timer_queue,used,6);
CHECK_OFFSET(laxis_timer_queue,environment,7);
CHECK_OFFSET(laxis_event_registry,used,2); CHECK_OFFSET(laxis_event_registry,depth,4);
CHECK_OFFSET(laxis_event_registry,environment,5);
CHECK_OFFSET(laxis_timer_entry,function,5); CHECK_OFFSET(laxis_event_entry,function,4);
_Static_assert(sizeof(struct laxis_environment)==2310*8,"env");
_Static_assert(sizeof(struct laxis_timer_entry)==48 && sizeof(struct laxis_event_entry)==40,"rows");
extern int64_t laxis_reader_native_heap_capture_partial_roots(void*,int64_t,int64_t*,int64_t);
extern int64_t laxis_arena_symbol_allocate(void*,const unsigned char*,int64_t);
extern int64_t laxis_native_closure_slot_new(void*,int64_t,int64_t);
extern int64_t laxis_reader_heap_roots_fixture(int64_t*,int64_t,int64_t);
extern int64_t laxis_reader_heap_cached_fixture(int64_t*,int64_t,int64_t);
extern int64_t laxis_reader_heap_watch_fixture(int64_t*,int64_t,int64_t,int64_t,int64_t,int64_t,int64_t);
extern int64_t laxis_native_class_allocate(void*,int64_t,int64_t,int64_t);
extern int64_t laxis_native_record_allocate(void*,int64_t,int64_t,const int64_t*);
extern int64_t laxis_native_syntax_scope_allocate(void*,int64_t);
extern int64_t laxis_reader_native_heap_mark(void*,int64_t,int64_t*,int64_t,int64_t*,int64_t);
extern int64_t laxis_arena_linked_text(void*,const unsigned char*,int64_t);
extern int64_t laxis_arena_scalar(void*,int64_t,int64_t);
#define words(a) (sizeof(a)/sizeof((a)[0]))
static int64_t arena[4+128*4+32], out[129];
static struct laxis_environment env;
static struct laxis_scope_frame frames[4];
static struct laxis_scope_row rows[8];
static struct laxis_timer_entry timers[4];
static struct laxis_event_entry events[4];
static struct laxis_timer_session session;
#define snapshot() laxis_reader_native_heap_capture_partial_roots(&env,words(arena),out,words(out))
extern int64_t laxis_reader_heap_queue_fixture(int64_t*,int64_t,int64_t,int64_t,int64_t,int64_t);
extern int64_t laxis_app_arena_init(void*,size_t,int64_t,int64_t);

/* Build the exact published in-memory arena representation with actual slab
 * allocations. This fixture has no dependency on either ring implementation. */
static int64_t fixture_queue(int64_t *a,const int64_t *values,size_t capacity,
        int64_t head,int64_t count) {
    const int64_t slot=laxis_arena_text(a,values,capacity*8);
    if (slot>0) {
        a[slot*4]=25;
        a[slot*4+2]=(int64_t)capacity;
        a[slot*4+3]=head*INT64_C(4294967296)+count;
    }
    return slot;
}

static int check_queue_graph(void) {
    int64_t a[4+64*4+64], before[words(a)], marks[129];
    CHECK(laxis_arena_init(a,sizeof a,64,512)==0);
    const int64_t prefix=laxis_arena_text(a,"x",1);
    const int64_t neither=laxis_arena_cons(a,0,0);
    const int64_t first=laxis_arena_scalar(a,3,121);
    const int64_t second=laxis_arena_cons(a,first,0); // same handle also in first occupied row
    int64_t ring[]={second,neither,INT64_MAX,first};
    const int64_t queue=fixture_queue(a,ring,4,3,2);
    int64_t empty[]={0};
    const int64_t other=fixture_queue(a,empty,1,0,0);
    const int64_t tail=laxis_arena_text(a,"abcdefgh",8);
    int64_t root[]={queue};
#define mark_queue() laxis_reader_native_heap_mark(a,words(a),root,1,marks,words(marks))
    CHECK(queue>0 && a[queue*4+1]==1 && a[other*4+1]==33 && a[tail*4+1]==41);
    memcpy(before,a,sizeof a);
    CHECK(mark_queue()==3);
    CHECK(laxis_reader_heap_queue_fixture(marks,a[0]+1,queue,first,second,neither)==1);
    CHECK(memcmp(a,before,sizeof a)==0);
    // Stale poison is deliberately left in empty rows; no backing reads occur.
    a[queue*4+3]=INT64_C(3)*4294967296;
    CHECK(mark_queue()==1 && marks[queue] && !marks[neither] && !marks[second]);
    a[queue*4+3]=INT64_C(3)*4294967296+5; CHECK(mark_queue()==-52);
    a[queue*4+3]=INT64_C(4)*4294967296+1; CHECK(mark_queue()==-52);
    a[queue*4+3]=-1; CHECK(mark_queue()==-52);
    a[queue*4+3]=before[queue*4+3];
    a[queue*4+2]=0; CHECK(mark_queue()==-52);
    a[queue*4+2]=INT64_MAX; CHECK(mark_queue()==-52);
    a[queue*4+2]=4;
    a[queue*4+1]=INT64_MAX; CHECK(mark_queue()==-52);
    a[queue*4+1]=a[prefix*4+1]; CHECK(mark_queue()==-52);
    // A forged descriptor cannot claim a different, live ring's storage.
    a[queue*4+1]=a[other*4+1]; a[queue*4+2]=1; a[queue*4+3]=0; CHECK(mark_queue()==-52);
    a[queue*4+1]=a[tail*4+1]; CHECK(mark_queue()==-52);
    // Disjoint backing swaps still violate stable allocation order.
    a[queue*4+1]=33; a[other*4+1]=1; CHECK(mark_queue()==-52); a[other*4+1]=33;
    a[queue*4+1]=1; a[queue*4+2]=4; a[queue*4+3]=before[queue*4+3];
    unsigned char *slab=(unsigned char*)(a+4+64*4);
    int64_t bad=999; memcpy(slab+1,&bad,8); CHECK(mark_queue()==-52);
    bad=other; memcpy(slab+1,&bad,8); CHECK(mark_queue()==-52);
    bad=0; memcpy(slab+1,&bad,8); CHECK(mark_queue()==2); // occupied nil is valid
    memcpy(slab+1,&second,8);
    CHECK(memcmp(a,before,sizeof a)==0 && mark_queue()==3);
    puts("PASS bounded FIFO edges: unaligned wrapped rows, alias identity, occupied nil, corrupt span/metadata and unchanged arena");
    return 0;
}

static int check_queue_budget(void) {
    static int64_t a[4+16384*4+65], marks[1+2*16384], roots[65];
    const int64_t nil=0;
    CHECK(laxis_app_arena_init(a,sizeof a,16384,65*8)==0);
    for (size_t i=0;i<words(roots);++i) roots[i]=fixture_queue(a,&nil,1,0,0);
    while (a[0]<16384) CHECK(laxis_arena_cons(a,0,0)>0);
    CHECK(laxis_reader_native_heap_mark(a,words(a),roots,64,marks,words(marks))==64 && marks[0]==0);
    CHECK(laxis_reader_native_heap_mark(a,words(a),roots,65,marks,words(marks))==-53);
    puts("PASS bounded FIFO edge budget: 1,048,576 ownership comparisons accepted, next queue declined");
    return 0;
}

int main(void) {
    CHECK(!laxis_arena_init(arena,sizeof arena,128,256));
    int64_t name=laxis_arena_symbol_allocate(arena,(const unsigned char*)"name",4);
    int64_t topic=laxis_arena_symbol_allocate(arena,(const unsigned char*)"topic",5);
    int64_t value=laxis_arena_cons(arena,0,0);
    int64_t garbage=laxis_arena_cons(arena,0,0);
    int64_t tc=laxis_native_closure_slot_new(arena,65536,0);
    int64_t ec=laxis_native_closure_slot_new(arena,65536,0);
    int64_t removed=laxis_native_closure_slot_new(arena,65536,0);
    rows[0]=(struct laxis_scope_row){0,name,0,-1};
    rows[1]=(struct laxis_scope_row){1,name,value,-1};
    rows[2]=(struct laxis_scope_row){0,name,value,0};
    frames[0]=(struct laxis_scope_frame){-1,2};
    frames[1]=(struct laxis_scope_frame){0,1};
    env=(struct laxis_environment){.arena=arena,.frames=frames,.rows=rows,.frame_capacity=4,.row_capacity=8,
        .frames_used=2,.committed_frames=2,.rows_used=3,.committed_rows=3,.timer_session=&session};
    session.timers=(struct laxis_timer_queue){.entries=timers,.capacity=4,.used=2,.environment=&env};
    session.events=(struct laxis_event_registry){.entries=events,.capacity=4,.used=1,.environment=&env};
    timers[1]=(struct laxis_timer_entry){.id=2,.function=tc};
    timers[2]=(struct laxis_timer_entry){.id=3,.function=removed}; /* excluded tail */
    events[0]=(struct laxis_event_entry){.id=2,.name=topic,.function=ec};
    events[1]=(struct laxis_event_entry){.id=3,.name=topic,.function=removed};
    CHECK(garbage==4);
    struct laxis_environment oldenv=env;
    struct laxis_timer_session oldsession=session;
    int64_t oldarena[words(arena)]; memcpy(oldarena,arena,sizeof arena);
    CHECK(snapshot()==8);
    CHECK(laxis_reader_heap_roots_fixture(out,8,1)==1);
    CHECK(!memcmp(&env,&oldenv,sizeof env) && !memcmp(&session,&oldsession,sizeof session));
    CHECK(!memcmp(arena,oldarena,sizeof arena));
    env.open=1; CHECK(snapshot()==-50); env.open=0;
    env.rows_used++; CHECK(snapshot()==-50); env.rows_used--;
    env.studio_watch_frame_class=tc; CHECK(snapshot()==-52); env.studio_watch_frame_class=0;
    session.events.depth=1; CHECK(snapshot()==-50); session.events.depth=0;
    session.timers.ticking=1; CHECK(snapshot()==-50); session.timers.ticking=0;
    session.events.environment=NULL; CHECK(snapshot()==-50); session.events.environment=&env;
    events[0].context=&env; CHECK(snapshot()==-52); events[0].context=NULL;
    events[0].name=value; CHECK(snapshot()==-52); events[0].name=topic;
    timers[1].function=999; CHECK(snapshot()==-52); timers[1].function=tc;
    rows[2].previous=INT64_MAX; CHECK(snapshot()==-52); rows[2].previous=0;
    frames[0].head=INT64_MAX; CHECK(snapshot()==-52); frames[0].head=2;
    CHECK(laxis_reader_native_heap_capture_partial_roots(&env,words(arena),(int64_t*)timers,12)==-53);
    CHECK(timers[1].id==2 && timers[1].function==tc);
    CHECK(laxis_reader_native_heap_capture_partial_roots(&env,words(arena),(int64_t*)rows,12)==-53);
    CHECK(rows[2].name==name);
    timers[1]=(struct laxis_timer_entry){0};
    session.events.used=0;
    CHECK(snapshot()==8 && laxis_reader_heap_roots_fixture(out,8,0)==1);
    puts("PASS heap partial roots: actual LP64 owner layouts and slots, bindings, timer/event removal, active/foreign state rejection, aliases and owner unchanged");

    static const unsigned char source[]="(defn x () 0)";
    env.studio_source_bytes=source;
    env.studio_source_length=sizeof source-1;
    const int64_t source_handle=laxis_arena_linked_text(arena,source,env.studio_source_length);
    env.studio_source_handle=source_handle;
    const int64_t linked=laxis_native_closure_slot_new(arena,65536,0);
    env.studio_linked_functions[1023]=linked;
    env.studio_car_function=laxis_native_closure_slot_new(arena,65536,0);
    const int64_t literal=laxis_arena_cons(arena,0,0);
    env.studio_literals[511]=(struct laxis_studio_literal){source,literal};
    env.boxed_boolean[0]=laxis_arena_scalar(arena,4,0);
    env.boxed_boolean[1]=laxis_arena_scalar(arena,4,1);
    env.boxed_unit=laxis_arena_scalar(arena,14,0);
    const int64_t low=laxis_arena_scalar(arena,3,-8);
    const int64_t high=laxis_arena_scalar(arena,3,128);
    env.boxed_small_word[0]=low;
    env.boxed_small_word[136]=high;
    env.studio_primitive_functions[93]=laxis_native_closure_slot_new(arena,65536,0);
    const int64_t service=laxis_native_closure_slot_new(arena,65536,0);
    session.functions[8]=service;
    oldenv=env;
    oldsession=session;
    memcpy(oldarena,arena,sizeof arena);
    CHECK(snapshot()==19 && source_handle==8 && laxis_reader_heap_cached_fixture(out,19,8)==1);
    CHECK(!out[garbage] && !out[removed] && !out[tc] && !out[ec]);
    int64_t mark_scratch[257];
    CHECK(laxis_reader_native_heap_mark(arena,words(arena),&env.boxed_unit,1,
        mark_scratch,words(mark_scratch))==1 && mark_scratch[env.boxed_unit]==1);
    CHECK(!memcmp(&env,&oldenv,sizeof env) && !memcmp(&session,&oldsession,sizeof session));
    CHECK(!memcmp(arena,oldarena,sizeof arena));
    env.studio_source_length--; CHECK(snapshot()==-52); env.studio_source_length++;
    env.studio_source_bytes=source+1; CHECK(snapshot()==-52); env.studio_source_bytes=source;
    env.studio_source_handle=999; CHECK(snapshot()==-52); env.studio_source_handle=source_handle;
    env.studio_linked_functions[1023]=value; CHECK(snapshot()==-52); env.studio_linked_functions[1023]=linked;
    env.studio_literals[511].site=NULL; CHECK(snapshot()==-52); env.studio_literals[511].site=source;
    env.studio_literals[511].value=0; CHECK(snapshot()==-52); env.studio_literals[511].value=literal;
    env.boxed_small_word[0]=high; CHECK(snapshot()==-52); env.boxed_small_word[0]=low;
    env.boxed_unit=value; CHECK(snapshot()==-52); env.boxed_unit=oldenv.boxed_unit;
    env.boxed_boolean[0]=oldenv.boxed_boolean[1]; CHECK(snapshot()==-52);
    env.boxed_boolean[0]=oldenv.boxed_boolean[0];
    arena[linked*4+2]=value; CHECK(snapshot()==-52); arena[linked*4+2]=0;
    session.functions[8]=-1; CHECK(snapshot()==-52); session.functions[8]=service;
    CHECK(!memcmp(arena,oldarena,sizeof arena));
    CHECK(!memcmp(&env,&oldenv,sizeof env) && !memcmp(&session,&oldsession,sizeof session));
    CHECK(snapshot()==19 && laxis_reader_heap_cached_fixture(out,19,8)==1);
    puts("PASS heap cache roots: first/last cache entries, stale and invalid metadata, owner and arena unchanged");

    const int64_t frame_name=laxis_arena_symbol_allocate(arena,(const unsigned char*)"%li-frame",9);
    const int64_t macro_name=laxis_arena_symbol_allocate(arena,(const unsigned char*)"%li-symbol-macro",16);
    const int64_t key_name=laxis_arena_symbol_allocate(arena,(const unsigned char*)"expansion",9);
    const int64_t keys=laxis_arena_cons(arena,key_name,0);
    static const char *frame_keys[]={"parent","bindings","classes","slot-policies","syntax-override",
        "expansion-contexts","events","timers","readers","phases","compiler-macros",
        "compiler-expansion","hot-bytecode","expansion-budget"};
    int64_t frame_key_list=0;
    for (size_t n=sizeof frame_keys/sizeof frame_keys[0]; n>0; --n) {
        const char *key=frame_keys[n-1];
        const int64_t id=laxis_arena_symbol_allocate(arena,(const unsigned char*)key,strlen(key));
        frame_key_list=laxis_arena_cons(arena,id,frame_key_list);
        CHECK(frame_key_list>0);
    }
    const int64_t frame_parent=laxis_native_class_allocate(arena,name,0,0);
    const int64_t frame_type=laxis_native_class_allocate(arena,frame_name,frame_parent,frame_key_list);
    const int64_t macro_type=laxis_native_class_allocate(arena,macro_name,0,keys);
    const int64_t payload=laxis_arena_cons(arena,0,0);
    const int64_t opaque=laxis_native_syntax_scope_allocate(arena,0);
    const int64_t nested=laxis_native_record_allocate(arena,macro_type,1,NULL);
    const int64_t fields[14]={nested,payload,payload}; /* %li-frame-class has 14 slots. */
    const int64_t frame=laxis_native_record_allocate(arena,frame_type,14,fields);
    arena[(nested+1)*4+1]=frame; // a nested instance refers back to its containing frame
    env.studio_watch_frame=frame;
    env.studio_watch_frame_class=frame_type;
    env.studio_watch_macro_class=macro_type;
    oldenv=env;
    memcpy(oldarena,arena,sizeof arena);
    const int64_t length=arena[0]+1;
    CHECK(snapshot()==length);
    CHECK(laxis_reader_heap_watch_fixture(out,length,frame,frame_type,macro_type,frame+1,payload)==1);
    int64_t graph_roots[]={frame,frame_type,macro_type,frame};
#define mark_watch() laxis_reader_native_heap_mark(arena,words(arena),graph_roots,        words(graph_roots),mark_scratch,words(mark_scratch))
    CHECK(mark_watch()>0);
    CHECK(mark_scratch[frame]==1 && mark_scratch[frame_type]==1 && mark_scratch[macro_type]==1 &&
        mark_scratch[frame_key_list]==1 && mark_scratch[frame_name]==1 && mark_scratch[frame_parent]==1);
    CHECK(mark_scratch[frame+14]==1 && mark_scratch[nested]==1 && mark_scratch[nested+1]==1 &&
        mark_scratch[payload]==1 && mark_scratch[garbage]==0);
    int64_t count=0;
    for (int64_t i=1;i<length;++i) count+=mark_scratch[i];
    CHECK(mark_watch()==count);
    int64_t raw_field[]={frame+1};
    CHECK(laxis_reader_native_heap_mark(arena,words(arena),raw_field,1,
        mark_scratch,words(mark_scratch))==-52);
    arena[(nested+1)*4+1]=frame+1; CHECK(mark_watch()==-52); arena[(nested+1)*4+1]=frame;
    arena[(frame+14)*4+3]=1; CHECK(mark_watch()==-52); arena[(frame+14)*4+3]=0;
    arena[frame_type*4+2]=frame_type; CHECK(mark_watch()==-52); arena[frame_type*4+2]=frame_parent;
    arena[(nested+1)*4+1]=opaque; CHECK(mark_watch()==-52); arena[(nested+1)*4+1]=frame;
    const int64_t rest=arena[frame_key_list*4+2];
    arena[frame_key_list*4+2]=frame_key_list; CHECK(mark_watch()==-52);
    arena[frame_key_list*4+2]=rest;
    env.studio_watch_macro_class=0; CHECK(snapshot()==-52); env.studio_watch_macro_class=macro_type;
    env.studio_watch_macro_class=payload; CHECK(snapshot()==-52); env.studio_watch_macro_class=macro_type;
    env.studio_watch_frame=999; CHECK(snapshot()==-52); env.studio_watch_frame=frame;
    env.studio_watch_frame_class=macro_type; CHECK(snapshot()==-52); env.studio_watch_frame_class=frame_type;
    arena[frame*4+2]=128; CHECK(snapshot()==-52 && mark_watch()==-52); arena[frame*4+2]=14;
    arena[(frame+1)*4]=2; CHECK(snapshot()==-52); arena[(frame+1)*4]=18;
    arena[(frame+1)*4+1]=999; CHECK(snapshot()==-52 && mark_watch()==-52); arena[(frame+1)*4+1]=nested;
    env.native_trace_frame=(void*)&env; CHECK(snapshot()==-50); env.native_trace_frame=NULL;
    env.native_handler_group=(void*)&env; CHECK(snapshot()==-50); env.native_handler_group=NULL;
    CHECK(!memcmp(&env,&oldenv,sizeof env) && !memcmp(arena,oldarena,sizeof arena));
    env.studio_watch_frame=env.studio_watch_frame_class=env.studio_watch_macro_class=0;
    CHECK(snapshot()==length && !out[frame] && !out[frame_type] && !out[macro_type]);
    puts("PASS stopped Watch roots: owner triplet identity, native record bounds, cycle/alias traversal, raw-field rejection, detach and no owner writes");
    CHECK(check_queue_graph()==0);
    CHECK(check_queue_budget()==0);
}
#else
/* Only the opt-in test runner links these native LAXIS entry points. */
#include <stdlib.h>
extern void *laxis_reader_studio_sparse_owner_allocate(int64_t,int64_t);
extern void laxis_reader_studio_sparse_owner_release(void*);
extern int64_t *laxis_reader_studio_box_owner_base(void*);
extern int64_t laxis_reader_studio_owner_mapping_bytes(int64_t*);
extern int64_t *laxis_reader_studio_owner_sparse_backing(void*);
extern int64_t *laxis_reader_studio_owner_sparse_descriptor(void*);
extern int64_t laxis_reader_studio_box_attach(void*,int64_t*);
extern int64_t laxis_reader_studio_box_open(void*,int64_t*,int64_t);
extern int64_t laxis_reader_studio_box_enqueue(void*,int64_t*,int64_t,int64_t);
extern int64_t laxis_reader_studio_box_dequeue(void*,int64_t*,int64_t);
extern int64_t laxis_reader_studio_box_release(void*,int64_t*,int64_t);
extern int64_t laxis_reader_native_heap_mark(void*,int64_t,int64_t*,int64_t,int64_t*,int64_t);
extern int64_t laxis_reader_native_heap_mark_sparse_owner(void*,int64_t*,int64_t,
    int64_t*,int64_t,int64_t*,int64_t);
extern int64_t laxis_arena_scalar(void*,int64_t,int64_t);
#define WORDS(a) (sizeof(a)/sizeof((a)[0]))
static int cleared(const int64_t *scratch,int64_t used) {
    for (int64_t i=0;i<1+2*used;++i) if (scratch[i]) return 0;
    return 1;
}
int main(void) {
    enum { SLOTS=64, ARENA_WORDS=4+SLOTS*4+32 };
    int64_t *owner=laxis_reader_studio_sparse_owner_allocate(1,ARENA_WORDS*8);
    int64_t *foreign=laxis_reader_studio_sparse_owner_allocate(1,ARENA_WORDS*8);
    int64_t *arena=owner;
    CHECK(owner && foreign);
    CHECK(laxis_arena_init(arena,ARENA_WORDS*8,SLOTS,256)==0);
    CHECK(laxis_arena_init(foreign,ARENA_WORDS*8,SLOTS,256)==0);
    CHECK(laxis_reader_studio_box_attach(owner,arena)==0);
    CHECK(laxis_reader_studio_box_attach(foreign,foreign)==0);
    int64_t *base=laxis_reader_studio_box_owner_base(owner);
    int64_t *meta=laxis_reader_studio_owner_sparse_descriptor(owner);
    int64_t *backing=laxis_reader_studio_owner_sparse_backing(owner);
    const int64_t bytes=laxis_reader_studio_owner_mapping_bytes(base);
    CHECK(bytes>0 && backing>base && meta>base);
    void *saved=malloc((size_t)bytes);
    CHECK(saved);
    const int64_t displaced=laxis_arena_scalar(arena,3,111);
    const int64_t sample=laxis_arena_scalar(arena,3,222);
    const int64_t yes=laxis_arena_scalar(arena,4,1);
    const int64_t queue=laxis_reader_studio_box_open(owner,arena,4);
    CHECK(queue>0);
    CHECK(laxis_reader_studio_box_enqueue(owner,arena,queue,displaced)==1);
    CHECK(laxis_reader_studio_box_enqueue(owner,arena,queue,sample)==1);
    CHECK(laxis_reader_studio_box_enqueue(owner,arena,queue,yes)==1);
    CHECK(laxis_reader_studio_box_enqueue(owner,arena,queue,0)==1);
    CHECK(laxis_reader_studio_box_dequeue(owner,arena,queue)==displaced);
    CHECK(laxis_reader_studio_box_enqueue(owner,arena,queue,sample)==1); // wraps
    CHECK(laxis_reader_studio_box_dequeue(owner,arena,queue)==sample);
    // Head=2; [bool, nil, sample] occupied. Poison retired row 1.
    backing[1]=INT64_MAX;
    CHECK(meta[7]==2 && meta[8]==3);
    int64_t roots[]={queue,queue}, scratch[1+2*SLOTS];
#define mark_sparse(o,out,words) laxis_reader_native_heap_mark_sparse_owner( \
        o,arena,ARENA_WORDS,roots,2,out,words)
    memcpy(saved,base,(size_t)bytes);
    CHECK(laxis_reader_native_heap_mark(arena,ARENA_WORDS,roots,2,scratch,WORDS(scratch))==-52);
    CHECK(mark_sparse(owner,scratch,WORDS(scratch))==3 && !scratch[0]);
    CHECK(scratch[queue] && scratch[sample] && scratch[yes] && !scratch[displaced]);
    CHECK(memcmp(saved,base,(size_t)bytes)==0);
    scratch[0]=77;
    CHECK(mark_sparse(foreign,scratch,WORDS(scratch))==-52 && scratch[0]==77);
    CHECK(mark_sparse(owner,backing,24)==-52 && backing[1]==INT64_MAX);
    CHECK(mark_sparse(owner,meta,24)==-52 && meta[7]==2);
    CHECK(memcmp(saved,base,(size_t)bytes)==0);
    const int64_t cookie=meta[3];
    meta[3]=0;
    CHECK(mark_sparse(owner,scratch,WORDS(scratch))==-52 && scratch[0]==77);
    meta[3]=cookie;
    CHECK(memcmp(saved,base,(size_t)bytes)==0);

    const int64_t token=arena[queue*4+1];
    const int64_t stale=token+10000;
    arena[queue*4+1]=stale;
    CHECK(mark_sparse(owner,scratch,WORDS(scratch))==-52 && cleared(scratch,arena[0]));
    arena[queue*4+1]=token;
    arena[queue*4+2]=5;
    CHECK(mark_sparse(owner,scratch,WORDS(scratch))==-52 && cleared(scratch,arena[0]));
    arena[queue*4+2]=4;
    arena[queue*4+3]=1;
    CHECK(mark_sparse(owner,scratch,WORDS(scratch))==-52 && cleared(scratch,arena[0]));
    arena[queue*4+3]=0;
    backing[0]=9999;
    CHECK(mark_sparse(owner,scratch,WORDS(scratch))==-52 && cleared(scratch,arena[0]));
    backing[0]=sample;
    const int64_t duplicate=laxis_arena_cons(arena,0,0);
    CHECK(duplicate>0);
    memcpy(arena+duplicate*4,arena+queue*4,32);
    CHECK(mark_sparse(owner,scratch,WORDS(scratch))==-52 && cleared(scratch,arena[0]));
    // Hiding the original makes the claimed token unique in the arena.
    // The provider must still reject the forged row by its private backlink.
    arena[queue*4]=0;
    roots[0]=roots[1]=duplicate;
    for (size_t i=0;i<WORDS(scratch);++i) scratch[i]=77;
    CHECK(mark_sparse(owner,scratch,WORDS(scratch))==-52 && cleared(scratch,arena[0]));
    CHECK(scratch[1+2*arena[0]]==77);
    CHECK(arena[queue*4]==0 && arena[duplicate*4]==55 &&
        arena[duplicate*4+1]==token && arena[duplicate*4+2]==4);
    arena[queue*4]=55;
    roots[0]=roots[1]=queue;
    // Restore the exact previous owner/arena before checking read-only proof.
    arena[0]--;
    memcpy(arena+duplicate*4,(int64_t*)saved+(arena-base)+duplicate*4,32);
    CHECK(mark_sparse(owner,scratch,WORDS(scratch))==3);
    CHECK(memcmp(saved,base,(size_t)bytes)==0);

    CHECK(laxis_reader_studio_box_release(owner,arena,queue)==0);
    arena[queue*4]=55; arena[queue*4+1]=token; arena[queue*4+2]=4;
    CHECK(mark_sparse(owner,scratch,WORDS(scratch))==-52 && cleared(scratch,arena[0]));
    free(saved);
    memset(arena+queue*4,0,32);
    const int64_t large=laxis_reader_studio_box_open(owner,arena,20000);
    CHECK(large>0);
    roots[0]=roots[1]=large;
    meta[8]=17000; // occupied nil cells exceed this bounded proof's work cap
    CHECK(mark_sparse(owner,scratch,WORDS(scratch))==-53 && cleared(scratch,arena[0]));
    laxis_reader_studio_sparse_owner_release(foreign);
    laxis_reader_studio_sparse_owner_release(owner);
    puts("PASS opt-in sparse mark: pinned owner, wrapped nil/positive cells, retired poison, aliases, duplicate/stale tokens, original-slot backlink, owner bytes unchanged");
    return 0;
}
#endif
