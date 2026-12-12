#ifdef LAXIS_SPARSE_QUEUE_FIXTURE
#include "studio-session-owner.h"
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

/* Offline-only OS probes and one-shot faults. Queue assertions and policy
 * are compiled from the LAXIS fixture, never linked into the app. */
extern int64_t laxis_reader_sparse_owner_selftest(void*,void*);
static int fail_map,fail_unmap,fail_discard;
static size_t open_maps;
static void *last_map;
static size_t last_map_size;
static int64_t boot_status;
extern int64_t laxis_reader_studio_owner_reserve_selftest(void);
extern int64_t laxis_reader_studio_range_selftest(void);
extern int64_t laxis_reader_studio_box_selftest(void);
int64_t laxis_test_fail_discard(void) { fail_discard=1; return 0; }
int laxis_test_studio_discard(void *address,size_t size,int advice) {
    if (fail_discard) { fail_discard=0; errno=EAGAIN; return -1; }
    return madvise(address,size,advice);
}
/* Only the already-shipping owner transport is under test here. The real
 * boot and renderer do not consume queues yet; simulate their return values. */
int64_t laxis_environment_init(struct laxis_environment *env,void *arena,
        struct laxis_scope_frame *frames,int64_t frames_count,
        struct laxis_scope_row *rows,int64_t rows_count) {
    (void)env; (void)arena; (void)frames; (void)frames_count; (void)rows; (void)rows_count;
    return 0;
}
int64_t laxis_studio_launch_with_init(struct laxis_environment *env,int fd,
        struct laxis_timer_session *session,struct laxis_timer_entry *timers,int64_t tc,
        struct laxis_event_entry *events,int64_t ec,struct laxis_studio_text arg,
        struct laxis_studio_text edited,struct laxis_studio_launch_result *result) {
    (void)env; (void)fd; (void)session; (void)timers; (void)tc; (void)events;
    (void)ec; (void)arg; (void)edited;
    result->phase=LAXIS_STUDIO_LAUNCH_ENTRY;
    result->value=31;
    return boot_status;
}
static int64_t owner_consume(const void *arena,int64_t value,void *context) {
    (void)arena;
    return value==31 ? *(int64_t*)context : -100;
}

void *laxis_test_sparse_mmap(void *address,size_t size,int prot,int flags,int fd,off_t offset) {
    if (fail_map) {
        fail_map=0;
        errno=ENOMEM;
        return MAP_FAILED;
    }
    void *result=mmap(address,size,prot,flags,fd,offset);
    if (result!=MAP_FAILED) { ++open_maps; last_map=result; last_map_size=size; }
    return result;
}

int laxis_test_sparse_munmap(void *address,size_t size) {
    if (fail_unmap) {
        --fail_unmap;
        errno=EAGAIN;
        return -1;
    }
    const int result=munmap(address,size);
    if (result==0) --open_maps;
    return result;
}

int64_t laxis_test_sparse_map_fail(void) { fail_map=1; return 0; }
int64_t laxis_test_sparse_fail_releases(int64_t count) { fail_unmap=(int)count; return 0; }
int64_t laxis_test_sparse_unmap_fail(void) { fail_unmap=1; return 0; }
int64_t laxis_test_sparse_unmapped(void *address) {
    unsigned char state=0;
    errno=0;
    return mincore(address,(size_t)sysconf(_SC_PAGESIZE),&state)<0 && errno==ENOMEM;
}

int64_t laxis_test_sparse_resident(void *address,size_t bytes) {
    unsigned char state[2048];
    const long raw_page=sysconf(_SC_PAGESIZE);
    if (raw_page<=0) return -1;
    const size_t page=(size_t)raw_page,pages=(bytes+page-1)/page;
    if (pages>sizeof state || mincore(address,bytes,state)!=0) return -1;
    int64_t resident=0;
    for (size_t i=0;i<pages;++i) resident+=(state[i]&1)!=0;
    printf("Sparse backing %zu logical bytes, %zu-byte pages: %lld resident\n",
           bytes,page,(long long)resident);
    return resident;
}

static int owner_transport_selftest(void) {
    const struct laxis_studio_text empty={0};
    struct laxis_studio_owner *owner=NULL;
    struct laxis_studio_launch_result diagnostic;
    int64_t encode_status=0;
    int fd=open("/",O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    if (fd<0) return 121;
    if (laxis_studio_owner_start(fd,empty,empty,owner_consume,&encode_status,&owner,&diagnostic)!=0 ||
        !owner || open_maps!=1) return 122;
    fail_unmap=1;
    laxis_studio_owner_destroy(owner);
    if (open_maps || fail_unmap || !laxis_test_sparse_unmapped(last_map)) return 123;
    boot_status=-61;
    fail_unmap=1;
    if (laxis_studio_owner_start(fd,empty,empty,owner_consume,&encode_status,&owner,&diagnostic)!=-61 ||
        owner || diagnostic.status!=-61 || diagnostic.phase!=LAXIS_STUDIO_LAUNCH_ENTRY ||
        open_maps || fail_unmap || !laxis_test_sparse_unmapped(last_map)) return 124;
    boot_status=0;
    encode_status=-62;
    if (laxis_studio_owner_start(fd,empty,empty,owner_consume,&encode_status,&owner,&diagnostic)!=-62 ||
        owner || diagnostic.status!=-62 || open_maps || !laxis_test_sparse_unmapped(last_map)) return 125;
    fail_map=1;
    if (laxis_studio_owner_start(fd,empty,empty,owner_consume,&encode_status,&owner,&diagnostic)!=-53 ||
        owner || diagnostic.status!=-53 || open_maps || fail_map) return 126;
    encode_status=0;
    if (laxis_studio_owner_start(fd,empty,empty,owner_consume,&encode_status,&owner,&diagnostic)!=0 ||
        !owner || open_maps!=1) return 127;
    fail_unmap=2;
    laxis_studio_owner_destroy(owner);
    /* A persistent release failure still leaves the entire range mapped:
     * the existing void destroy ABI cannot report/retry it. Only this test
     * transport retains the exact address/length for manual cleanup. */
    if (open_maps!=1 || fail_unmap || laxis_test_sparse_unmapped(last_map) ||
        laxis_test_sparse_munmap(last_map,last_map_size)!=0) return 128;
    return close(fd);
}

int main(void) {
    _Alignas(8) uint64_t owner[44]={0}, peer[44]={0};
    const int64_t outcome=laxis_reader_sparse_owner_selftest(owner,peer);
    if (outcome!=0 || open_maps || fail_map || fail_unmap) {
        fprintf(stderr,"Sparse fixture failed at LAXIS checkpoint %lld; mappings remaining %zu\n",
                (long long)outcome,open_maps);
        return 1;
    }
    puts("PASS: native sparse FIFO reaches 1,000,000 cells, wraps, enforces exact limits and retires all owner mappings");
    const int64_t storage=laxis_reader_studio_owner_reserve_selftest();
    const int transport=storage==0 ? owner_transport_selftest() : -1;
    if (storage || transport || open_maps || fail_unmap || fail_map) {
        fprintf(stderr,"Studio owner fixture failed: LAXIS checkpoint %lld, transport checkpoint %d; mappings remaining %zu\n",
            (long long)storage,transport,open_maps);
        return 2;
    }
    puts("PASS: Studio reserve is lazy and isolated; native owner close and startup failures retire one mapping");
    const int64_t range=laxis_reader_studio_range_selftest();
    if (range || open_maps || fail_map || fail_unmap || fail_discard) {
        fprintf(stderr,"Studio reserve suballocator failed at LAXIS checkpoint %lld; mappings remaining %zu\n",
            (long long)range,open_maps);
        return 3;
    }
    puts("PASS: native Studio reserve has checked bounded reuse, lazy zero pages, rollback and owner isolation");
    const int64_t boxes=laxis_reader_studio_box_selftest();
    if (boxes || open_maps || fail_map || fail_unmap || fail_discard) {
        fprintf(stderr,"Studio reserve boxed bridge failed at LAXIS checkpoint %lld; mappings remaining %zu\n",
            (long long)boxes,open_maps);
        return 4;
    }
    puts("PASS: real boxed arena handles own native sparse queues without sharing backing or publishing failed objects");
    return 0;
}
#else
#include "timer-session.h"
#include "native-callables.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int64_t laxis_aot_install_native_entries(struct laxis_environment*);
extern int64_t laxis_native_studio_primitive_function(struct laxis_environment*,int64_t);
extern int64_t laxis_arena_init(void *,size_t,size_t,size_t);
extern int64_t laxis_arena_scalar(void *,int64_t,int64_t);
extern int64_t laxis_arena_scalar_payload(void *,int64_t);
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d\n",__LINE__); exit(1); } } while (0)
enum { FIXTURE_SLOTS=512, FIXTURE_TEXT=4096 };
static _Alignas(8) uint64_t memory[(32+FIXTURE_SLOTS*32+FIXTURE_TEXT)/8];
static struct laxis_environment env;
static struct laxis_scope_frame frames[8];
static struct laxis_scope_row rows[16];
struct event_fixture {
    struct laxis_event_registry *events;
    int64_t name, identity, remove, seen[4], used;
};
static int64_t event_sink(void *ctx,int64_t value) {
    struct event_fixture *f=ctx;
    CHECK(f->used<4);
    f->seen[f->used++]=value;
    if (f->remove) {
        CHECK(laxis_event_off(f->events,f->remove)==1);
        CHECK(laxis_event_on_value(f->events,f->name,f->identity)>f->remove);
        f->remove=0;
    }
    return 0;
}
static void check_events(int64_t identity,int64_t failing,int64_t binary) {
    struct laxis_event_registry events;
    struct laxis_event_entry entries[4];
    CHECK(laxis_environment_begin(&env)==0);
    const int64_t topic=laxis_environment_intern(&env,(const unsigned char*)"tick",4);
    const int64_t other=laxis_environment_intern(&env,(const unsigned char*)"other",5);
    CHECK(topic>0 && other>0 && topic!=other);
    CHECK(laxis_environment_commit(&env)==0);
    CHECK(laxis_event_init_for_environment(&events,entries,4,&env)==0);
    CHECK(laxis_event_on_value(&events,identity,identity)==-3);
    CHECK(laxis_event_on_value(&events,topic,0)==-50);
    const int64_t wrong_topic_id=laxis_event_on_value(&events,other,binary);
    CHECK(wrong_topic_id==1);
    struct event_fixture wrong={.events=&events,.name=other,.identity=identity};
    CHECK(laxis_event_emit(&events,other,topic,event_sink,&wrong)==-51);
    CHECK(wrong.used==0 && events.depth==0);
    CHECK(laxis_event_off(&events,wrong_topic_id)==1);
    CHECK(laxis_event_on_value(&events,topic,identity)==2);
    CHECK(laxis_event_on_value(&events,topic,failing)==3);
    CHECK(laxis_event_on_value(&events,other,failing)==4);
    struct event_fixture f={.events=&events,.name=topic,.identity=identity,.remove=3};
    CHECK(laxis_event_emit(&events,topic,9999,event_sink,&f)==-3 && f.used==0);
    CHECK(laxis_environment_begin(&env)==0);
    CHECK(laxis_event_off(&events,3)==-3);
    CHECK(laxis_event_on_value(&events,topic,identity)==-3);
    CHECK(laxis_event_emit(&events,topic,other,event_sink,&f)==-3);
    CHECK(laxis_environment_rollback(&env)==0);
    // Removal skips the pending failing callback. New subscriptions wait for the next emit.
    CHECK(laxis_event_emit(&events,topic,other,event_sink,&f)==1 && f.used==1 && f.seen[0]==other);
    CHECK(laxis_event_emit(&events,topic,0,event_sink,&f)==2 && f.used==3 && f.seen[1]==0 && f.seen[2]==0);
    CHECK(laxis_event_emit(&events,other,topic,event_sink,&f)==-52 && f.used==3 && events.depth==0);
    CHECK(laxis_event_off(&events,4)==1);
    CHECK(laxis_event_emit(&events,other,topic,event_sink,&f)==0);
    puts("PASS: native events use compiled LAXIS, preserve results, and honor subscription mutations");
}
extern int64_t laxis_arena_car(void*,int64_t);
extern int64_t laxis_arena_cdr(void*,int64_t);
extern int64_t laxis_arena_kind(void*,int64_t);
struct text_view { const unsigned char *data; uint64_t length; };
extern struct text_view laxis_arena_text_view(void*,int64_t);
extern int64_t laxis_reader_native_condition_from_status(struct laxis_environment*,int64_t);
extern int64_t laxis_native_condition_message(struct laxis_environment*,int64_t);
extern int64_t laxis_reader_timer_project_status(struct laxis_environment*,int64_t,int64_t);
extern int64_t laxis_native_timer_now(struct laxis_environment*);
extern int64_t laxis_native_interpreter_wall_now(struct laxis_environment*);
extern int64_t laxis_native_timer_session_function(struct laxis_environment*,int64_t);
extern int64_t laxis_native_timer_every(struct laxis_environment*,int64_t,int64_t);
extern int64_t laxis_native_timer_after(struct laxis_environment*,int64_t,int64_t);
extern int64_t laxis_native_timer_advance(struct laxis_environment*,int64_t);
extern int64_t laxis_native_event_subscribe(struct laxis_environment*,int64_t,int64_t);
extern int64_t laxis_native_event_list(struct laxis_environment*,int64_t,int64_t);

static void check_condition(int64_t status,const char *expected) {
    const int64_t condition=laxis_reader_native_condition_from_status(&env,status);
    if (condition<1) fprintf(stderr,"Expected condition %s, got status %lld\n",
        expected,(long long)status);
    CHECK(condition>0);
    const int64_t message=laxis_native_condition_message(&env,condition);
    const struct text_view text=laxis_arena_text_view(memory,message);
    CHECK(text.data && text.length==strlen(expected) && !memcmp(text.data,expected,text.length));
}

static int64_t take(int64_t *list) {
    CHECK(laxis_arena_kind(memory,*list)==2);
    const int64_t head=laxis_arena_car(memory,*list);
    *list=laxis_arena_cdr(memory,*list);
    return head;
}
static void check_compiled_session(int64_t identity) {
    const int64_t timer_program=laxis_native_function_new(&env,3);
    const int64_t event_program=laxis_native_function_new(&env,4);
    const int64_t increment=laxis_native_function_new(&env,5);
    CHECK(timer_program>0 && event_program>0 && increment>0);
    CHECK(laxis_native_call(&env,timer_program,-1,&identity,1)==-3);
    struct laxis_timer_session session;
    struct laxis_timer_entry timers[4];
    struct laxis_event_entry events[4];
    CHECK(laxis_timer_session_attach(&env,&session,timers,4,events,4)==0);
    CHECK(laxis_timer_session_attach(&env,&session,timers,4,events,4)==-3);
    int64_t results=laxis_native_call(&env,timer_program,-1,&identity,1);
    const int64_t expected[]={1,2,3,4,1,0};
    for (size_t i=0;i<sizeof expected/sizeof *expected;++i) {
        const int64_t value=take(&results);
        CHECK(laxis_arena_kind(memory,value)==(i==4 ? 4 : 3));
        CHECK(laxis_arena_scalar_payload(memory,value)==expected[i]);
    }
    CHECK(results==0);
    CHECK(laxis_environment_begin(&env)==0);
    const int64_t topic=laxis_environment_intern(&env,(const unsigned char*)"tick",4);
    CHECK(topic>0 && laxis_environment_commit(&env)==0);
    const int64_t args[]={topic,identity,increment,laxis_arena_scalar(memory,3,41)};
    CHECK(args[3]>0);
    results=laxis_native_call(&env,event_program,-1,args,4);
    int64_t first=take(&results);
    CHECK(take(&first)==args[3]);
    CHECK(laxis_arena_scalar_payload(memory,take(&first))==42 && first==0);
    CHECK(laxis_arena_scalar_payload(memory,take(&results))==1);
    int64_t second=take(&results);
    CHECK(laxis_arena_scalar_payload(memory,take(&second))==42 && second==0);
    CHECK(laxis_arena_scalar_payload(memory,take(&results))==1);
    CHECK(take(&results)==0 && results==0);
    const int64_t timer_sequence=laxis_native_function_new(&env,6);
    const int64_t yes=laxis_arena_scalar(memory,4,1);
    const int64_t no=laxis_arena_scalar(memory,4,0);
    CHECK(timer_sequence>0 && yes>0 && no>0);
    const int64_t fail_args[]={identity,yes}, success_args[]={identity,no};
    CHECK(laxis_native_call(&env,timer_sequence,-1,fail_args,2)==-52);
    CHECK(laxis_timer_clock_value(&session.timers)==4);
    CHECK(laxis_timer_cancel(&session.timers,3)==1);
    CHECK(laxis_arena_scalar_payload(memory,laxis_native_call(&env,timer_sequence,-1,success_args,2))==6);
    CHECK(laxis_timer_advance(&session.timers,0,0)==0);
    const int64_t indirect=laxis_native_function_new(&env,7);
    const int64_t indirect_fail=laxis_native_function_new(&env,8);
    const int64_t call_zero=laxis_native_function_new(&env,9);
    const int64_t constant=laxis_native_function_new(&env,10);
    CHECK(indirect>0 && indirect_fail>0 && call_zero>0 && constant>0);
    const int64_t indirect_args[]={identity,increment,args[3]};
    results=laxis_native_call(&env,indirect,-1,indirect_args,3);
    CHECK(take(&results)==args[3]);
    CHECK(laxis_arena_scalar_payload(memory,take(&results))==42);
    CHECK(laxis_arena_scalar_payload(memory,take(&results))==42 && results==0);
    const int64_t noncallable[]={args[3],identity};
    CHECK(laxis_native_call(&env,indirect_fail,-1,noncallable,2)==-50);
    CHECK(laxis_timer_advance(&session.timers,2,0)==1);
    CHECK(laxis_arena_scalar_payload(memory,laxis_native_call(&env,call_zero,-1,&constant,1))==93);
    CHECK(laxis_native_call(&env,call_zero,-1,&identity,1)==-51);
    const int64_t make_handler=laxis_native_function_new(&env,11);
    const int64_t install_later=laxis_native_function_new(&env,12);
    const int64_t offset=laxis_arena_scalar(memory,3,7);
    const int64_t install_args[]={topic,offset};
    CHECK(make_handler>0 && install_later>0 && offset>0);
    results=laxis_native_call(&env,install_later,-1,install_args,2);
    const int64_t first_id=take(&results);
    const int64_t listener_id=take(&results);
    CHECK(first_id>0 && listener_id>0 && results==0);
    const int64_t alt=laxis_native_call(&env,make_handler,-1,&args[3],1);
    CHECK(alt>0 && laxis_native_callable_arity(&env,alt)==1);
    CHECK(laxis_native_call(&env,alt,11,&offset,1)==-50);
    CHECK(laxis_native_call(&env,alt,-1,0,0)==-51);
    CHECK(laxis_arena_scalar_payload(memory,laxis_native_call(&env,alt,-1,&offset,1))==50);
    results=laxis_event_emit_list(&session.events,topic,offset);
    CHECK(laxis_arena_scalar_payload(memory,take(&results))==16 && results==0);
    CHECK(laxis_timer_advance(&session.timers,2,0)==1);
    CHECK(laxis_arena_scalar_payload(memory,(int64_t)memory[0])==19);
    CHECK(laxis_event_off(&session.events,laxis_arena_scalar_payload(memory,listener_id))==1);
    const int64_t shared=laxis_native_function_new(&env,13);
    const int64_t nested=laxis_native_function_new(&env,14);
    const int64_t start=laxis_arena_scalar(memory,3,10);
    CHECK(shared>0 && nested>0 && start>0);
    const int64_t shared_args[]={topic,start};
    results=laxis_native_call(&env,shared,-1,shared_args,2);
    CHECK(take(&results)>0 && take(&results)>0 && results==0);
    results=laxis_event_emit_list(&session.events,topic,offset);
    CHECK(laxis_arena_scalar_payload(memory,take(&results))==18 && results==0);
    CHECK(laxis_timer_advance(&session.timers,2,0)==1);
    results=laxis_event_emit_list(&session.events,topic,offset);
    CHECK(laxis_arena_scalar_payload(memory,take(&results))==37 && results==0);
    const int64_t outer=laxis_native_call(&env,nested,-1,&start,1);
    CHECK(outer>0);
    const int64_t left=laxis_native_call(&env,outer,-1,0,0);
    const int64_t right=laxis_native_call(&env,outer,-1,0,0);
    CHECK(left>0 && right>0 && left!=right);
    CHECK(laxis_arena_scalar_payload(memory,laxis_native_call(&env,left,-1,&offset,1))==17);
    CHECK(laxis_environment_begin(&env)==0);
    CHECK(laxis_native_call(&env,right,-1,&offset,1)==-50);
    CHECK(laxis_environment_rollback(&env)==0);
    CHECK(laxis_arena_scalar_payload(memory,laxis_native_call(&env,right,-1,&offset,1))==24);
    const int64_t loop=laxis_native_function_new(&env,15);
    const int64_t loop_args[]={laxis_arena_scalar(memory,3,3),0};
    CHECK(loop>0 && loop_args[0]>0);
    results=laxis_native_call(&env,loop,-1,loop_args,2);
    for (int64_t n=1;n<4;++n) {
        const int64_t closure=take(&results);
        CHECK(laxis_arena_scalar_payload(memory,laxis_native_call(&env,closure,-1,0,0))==n);
    }
    CHECK(results==0);
    puts("PASS: independent callbacks and nested closures share mutable lexical bindings");
    puts("PASS: LAXIS-compiled fn captures survive registration and run in later native timer/event calls");
    puts("PASS: directly compiled LAXIS invokes session timers and returns ordered event lists");
}
static void check_first_class_session(int64_t private_only) {
    struct laxis_timer_session session;
    struct laxis_timer_entry timers[4];
    struct laxis_event_entry events[4];
    CHECK(laxis_arena_init(memory,sizeof memory,FIXTURE_SLOTS,FIXTURE_TEXT)==0);
    CHECK(laxis_environment_init(&env,memory,frames,8,rows,16)==0);
    CHECK(laxis_aot_install_native_entries(&env)==0);
    if (private_only) {
        CHECK(laxis_timer_session_attach_private(&env,&session,timers,4,events,4)==0);
    } else {
        CHECK(laxis_timer_session_attach(&env,&session,timers,4,events,4)==0);
    }
    const int64_t callables=laxis_native_function_new(&env,16);
    const int64_t call_aliases=laxis_native_function_new(&env,17);
    const int64_t clock_shadow=laxis_native_function_new(&env,18);
    const int64_t identity=laxis_native_function_new(&env,0);
    const int64_t constant=laxis_native_function_new(&env,10);
    CHECK(callables>0 && call_aliases>0 && identity>0 && clock_shadow>0 && constant>0);
    CHECK(laxis_arena_scalar_payload(memory,laxis_native_call(&env,clock_shadow,-1,&constant,1))==93);
    CHECK(laxis_environment_begin(&env)==0);
    const int64_t topic=laxis_environment_intern(&env,(const unsigned char*)"tick",4);
    CHECK(topic>0 && laxis_environment_commit(&env)==0);
    const int64_t args[]={topic,identity,laxis_arena_scalar(memory,3,41)};
    CHECK(args[2]>0);

    if (private_only) {
        const int64_t direct_timer=laxis_native_function_new(&env,3);
        const int64_t direct_event=laxis_native_function_new(&env,4);
        const int64_t event_args[]={topic,identity,identity,args[2]};
        CHECK(direct_timer>0 && direct_event>0);
        check_condition(laxis_native_call(&env,direct_timer,-1,&identity,1),
            "timers are not allowed in parallel branches");
        check_condition(laxis_native_call(&env,direct_event,-1,event_args,4),
            "events are not allowed in parallel branches");
        const int64_t argc[]={2,2,1,0,1,1,2,1,2};
        const int64_t timer_args[]={laxis_arena_scalar(memory,3,1),identity,0};
        const int64_t emit_args[]={topic,args[2],0};
        int64_t available=laxis_native_call(&env,callables,-1,0,0);
        for (size_t i=0;i<sizeof argc/sizeof *argc;++i) {
            const int64_t handle=take(&available);
            const int64_t *operands=i==6 ? event_args : i==8 ? emit_args : timer_args;
            CHECK(laxis_native_callable_arity(&env,handle)==argc[i]);
            check_condition(laxis_native_call(&env,handle,-1,operands,argc[i]),
                i==3 ? "clock unavailable inside parallel branch" :
                i<6 ? "timers are not allowed in parallel branches" :
                    "events are not allowed in parallel branches");
            CHECK(laxis_native_call(&env,handle,-1,operands,argc[i]+1)==-51);
        }
        CHECK(available==0);
        check_condition(laxis_native_call(&env,call_aliases,-1,args,3),
            "timers are not allowed in parallel branches");
        CHECK(session.timers.next==1 && session.timers.now==0);
        CHECK(session.events.next==1 && session.events.used==0);
        puts("PASS: private native worker attachments reject direct and first-class timer/event use");
        return;
    }

    CHECK(laxis_reader_timer_project_status(&env,4,-1)==-1);   // platform clock failure
    CHECK(laxis_reader_timer_project_status(&env,0,-53)==-53);  // arena failure
    CHECK(laxis_reader_timer_project_status(&env,8,-4)==-4);    // result allocation
    CHECK(laxis_reader_timer_project_status(&env,8,-3)==-3);    // owner / wire failure
    CHECK(laxis_reader_timer_project_status(&env,5,-2)==-2);    // internal wall deadline

    int64_t first=laxis_native_call(&env,callables,-1,0,0);
    int64_t second=laxis_native_call(&env,callables,-1,0,0);
    const int64_t arities[]={2,2,1,0,1,1,2,1,2};
    for (size_t i=0;i<sizeof arities/sizeof *arities;++i) {
        const int64_t handle=take(&first);
        CHECK(handle==take(&second) && laxis_native_callable_arity(&env,handle)==arities[i]);
    }
    CHECK(first==0 && second==0);
    int64_t results=laxis_native_call(&env,call_aliases,-1,args,3);
    const int64_t numbers[]={0,3,2,0,1,0};
    for (size_t i=0;i<sizeof numbers/sizeof *numbers;++i) {
        const int64_t value=take(&results);
        CHECK(laxis_arena_kind(memory,value)==(i==3 || i==4 ? 4 : 3));
        CHECK(laxis_arena_scalar_payload(memory,value)==numbers[i]);
    }
    int64_t emitted=take(&results);
    CHECK(take(&emitted)==args[2] && emitted==0);
    CHECK(laxis_arena_scalar_payload(memory,take(&results))==1);
    CHECK(take(&results)==0 && results==0);
    puts("PASS: all nine compiled timer/event values preserve identity, arity, apply, and lexical shadowing");

    /* The canonical list constructor implements the variadic ABI, not a
     * malformed descriptor with a negative arity. */
    const int64_t variadic=laxis_native_studio_primitive_function(&env,14);
    CHECK(variadic>0 && laxis_native_callable_arity(&env,variadic)==-2);
    const int64_t variadic_args[]={topic,variadic,args[2]};
    results=laxis_native_call(&env,call_aliases,-1,variadic_args,3);
    const int64_t variadic_numbers[]={2,3,4,0,1,0};
    for (size_t i=0;i<sizeof variadic_numbers/sizeof *variadic_numbers;++i) {
        const int64_t value=take(&results);
        CHECK(laxis_arena_kind(memory,value)==(i==3 || i==4 ? 4 : 3));
        CHECK(laxis_arena_scalar_payload(memory,value)==variadic_numbers[i]);
    }
    emitted=take(&results);
    int64_t payload_list=take(&emitted);
    CHECK(take(&payload_list)==args[2] && payload_list==0 && emitted==0);
    CHECK(laxis_arena_scalar_payload(memory,take(&results))==1);
    CHECK(take(&results)==0 && results==0);
    puts("PASS: native timer and event policy accepts genuine variadic LAXIS callbacks");
}

static int64_t without_allocation(void *context,int64_t due) {
    (void)context; (void)due;
    return 0;
}

static void check_domain_limits(void) {
    struct laxis_timer_session session;
    struct laxis_timer_entry timers[4];
    struct laxis_event_entry events[4];
    CHECK(laxis_arena_init(memory,sizeof memory,FIXTURE_SLOTS,FIXTURE_TEXT)==0);
    CHECK(laxis_environment_init(&env,memory,frames,8,rows,16)==0);
    CHECK(laxis_aot_install_native_entries(&env)==0);
    CHECK(laxis_timer_session_attach(&env,&session,timers,4,events,4)==0);
    const int64_t identity=laxis_native_function_new(&env,0);
    const int64_t one=laxis_arena_scalar(memory,3,1);
    CHECK(identity>0 && one>0);
    CHECK(laxis_environment_begin(&env)==0);
    const int64_t topic=laxis_environment_intern(&env,(const unsigned char*)"tick",4);
    CHECK(topic>0 && laxis_environment_commit(&env)==0);

    session.timers.now=INT64_MAX;
    check_condition(laxis_native_timer_after(&env,one,identity),"clock overflow");
    session.timers.now=0;
    session.timers.next=INT64_MAX;
    check_condition(laxis_native_timer_after(&env,one,identity),"timer identifier exhausted");
    session.timers.next=1;
    for (int64_t i=1;i<=4;++i)
        CHECK(laxis_timer_schedule_value(&session.timers,1,0,identity)==i);
    check_condition(laxis_native_timer_after(&env,one,identity),"timer limit exceeded");
    for (int64_t i=1;i<=4;++i) CHECK(laxis_timer_cancel(&session.timers,i)==1);

    CHECK(laxis_timer_schedule(&session.timers,1,1,without_allocation,NULL)==5);
    const int64_t interval=laxis_arena_scalar(memory,3,100001);
    CHECK(interval>0);
    check_condition(laxis_native_timer_advance(&env,interval),"timer callback budget exceeded");
    CHECK(session.timers.now==100000 && session.timers.ticking==0);
    CHECK(laxis_timer_cancel(&session.timers,5)==1);

    for (int64_t i=1;i<=4;++i)
        CHECK(laxis_event_on_value(&session.events,topic,identity)==i);
    check_condition(laxis_native_event_subscribe(&env,topic,identity),"event subscription limit exceeded");
    session.events.depth=64;
    check_condition(laxis_native_event_list(&env,topic,one),"event callback budget exceeded");
    CHECK(session.events.depth==64);
    puts("PASS: public clock overflow, identifier and operation budgets are catchable conditions");
}

static void check_render_shadow(void) {
    union {
        struct { struct laxis_timer_session session; unsigned char guard[256]; } storage;
        unsigned char bytes[320];
    } shadow={0};
    for (size_t i=256;i<320;++i) shadow.bytes[i]=0xAA;
    CHECK(laxis_arena_init(memory,sizeof memory,FIXTURE_SLOTS,FIXTURE_TEXT)==0);
    CHECK(laxis_environment_init(&env,memory,frames,8,rows,16)==0);
    env.timer_session=&shadow.storage.session;
    CHECK(laxis_native_timer_now(&env)==-3);
    CHECK(laxis_native_interpreter_wall_now(&env)==-3);
    const int64_t clock=laxis_native_timer_session_function(&env,3);
    CHECK(clock>0 && laxis_native_call(&env,clock,-1,NULL,0)==-3);
    for (size_t i=sizeof shadow.storage.session;i<256;++i) CHECK(shadow.bytes[i]==0);
    for (size_t i=256;i<320;++i) CHECK(shadow.bytes[i]==0xAA);
    puts("PASS: zeroed 256-byte render timer shadows preserve unavailable status and canary");
}

/* Exercise row capacity without allocating 20,000 boxed return IDs;
 * the same LAXIS queue/registry policy runs through the public wrappers. */
enum { LEGACY_ROWS=10000 };
static void check_capacity(int64_t identity) {
    struct laxis_timer_queue q, peer;
    struct laxis_event_registry events;
    struct laxis_timer_entry one;
    struct laxis_timer_entry *timers=malloc(LEGACY_ROWS*sizeof(*timers));
    struct laxis_event_entry *subscriptions=malloc(LEGACY_ROWS*sizeof(*subscriptions));
    CHECK(timers && subscriptions);
    memset(timers,0x5a,LEGACY_ROWS*sizeof(*timers));
    CHECK(laxis_timer_queue_init_for_environment(&q,timers,LEGACY_ROWS,NULL,&env)==0);
    CHECK(laxis_timer_queue_init_for_environment(&peer,&one,1,NULL,&env)==0);
    CHECK(laxis_event_init_for_environment(&events,subscriptions,LEGACY_ROWS,&env)==0);
    CHECK(laxis_environment_begin(&env)==0);
    const int64_t topic=laxis_environment_intern(&env,(const unsigned char*)"capacity",8);
    CHECK(topic>0 && laxis_environment_commit(&env)==0);
    CHECK(((unsigned char*)timers)[0]==0x5a && q.used==0);
    CHECK(laxis_timer_advance(&q,1,0)==0);
    CHECK(laxis_timer_schedule_value(&peer,1,0,identity)==1);
    for (int64_t n=1;n<=LEGACY_ROWS;++n) {
        CHECK(laxis_timer_schedule_value(&q,10,0,identity)==n);
        CHECK(laxis_event_on_value(&events,topic,identity)==n);
    }
    CHECK(q.used==LEGACY_ROWS && peer.used==1);
    CHECK(laxis_timer_schedule_value(&q,10,0,identity)==-4);
    CHECK(laxis_event_on_value(&events,topic,identity)==-4);
    CHECK(laxis_timer_cancel(&q,2)==1 && q.used==LEGACY_ROWS);
    CHECK(laxis_timer_cancel(&q,LEGACY_ROWS)==1 && q.used==LEGACY_ROWS-1);
    CHECK(laxis_event_off(&events,LEGACY_ROWS)==1);
    CHECK(laxis_timer_schedule_value(&q,10,0,identity)==LEGACY_ROWS+1);
    CHECK(q.used==LEGACY_ROWS-1 && timers[1].id==LEGACY_ROWS+1);
    CHECK(laxis_timer_schedule_value(&q,10,0,identity)==LEGACY_ROWS+2);
    CHECK(q.used==LEGACY_ROWS && timers[LEGACY_ROWS-1].id==LEGACY_ROWS+2);
    CHECK(laxis_event_on_value(&events,topic,identity)==LEGACY_ROWS+1);
    CHECK(laxis_timer_cancel(&peer,1)==1 && peer.used==0);
    CHECK(laxis_timer_cancel(&peer,LEGACY_ROWS+2)==0);
    CHECK(laxis_timer_queue_init_for_environment(&q,timers,LEGACY_ROWS,NULL,&env)==0);
    CHECK(laxis_event_init_for_environment(&events,subscriptions,LEGACY_ROWS,&env)==0);
    CHECK(q.used==0 && laxis_timer_clock_value(&q)==0 && laxis_timer_cancel(&q,1)==0);
    CHECK(laxis_timer_advance(&q,0,0)==0);
    CHECK(laxis_timer_schedule_value(&q,1,0,identity)==1);
    CHECK(laxis_timer_advance(&q,1,0)==1 && q.used==0);
    CHECK(laxis_event_on_value(&events,topic,identity)==1);
    free(subscriptions);
    free(timers);
    puts("PASS: native timer and event policy handle 10,000 rows, overflow, reuse, and owner reset");
}

static int64_t count_timer(void *context,int64_t due) {
    CHECK(due==1);
    ++*(int*)context;
    return 0;
}

static int64_t count_event(void *context,int64_t input,int64_t *result) {
    ++*(int*)context;
    *result=input;
    return 0;
}

static void check_registration_exhaustion(void) {
    struct laxis_timer_session session;
    struct laxis_timer_entry timers[4];
    struct laxis_event_entry events[4];
    CHECK(laxis_arena_init(memory,sizeof memory,FIXTURE_SLOTS,FIXTURE_TEXT)==0);
    CHECK(laxis_environment_init(&env,memory,frames,8,rows,16)==0);
    CHECK(laxis_aot_install_native_entries(&env)==0);
    CHECK(laxis_timer_session_attach(&env,&session,timers,4,events,4)==0);
    const int64_t identity=laxis_native_function_new(&env,0);
    const int64_t one=laxis_arena_scalar(memory,3,1);
    CHECK(identity>0 && one>0);
    CHECK(laxis_environment_begin(&env)==0);
    const int64_t topic=laxis_environment_intern(&env,(const unsigned char*)"full-arena",10);
    CHECK(topic>0 && laxis_environment_commit(&env)==0);
    int timers_fired=0, events_fired=0;
    CHECK(laxis_timer_schedule(&session.timers,1,0,count_timer,&timers_fired)==1);
    CHECK(laxis_event_on(&session.events,topic,count_event,&events_fired)==1);
    check_condition(laxis_native_timer_after(&env,topic,0),"expected integer");
    check_condition(laxis_native_event_subscribe(&env,one,0),"expected symbol");
    const int64_t after=laxis_native_timer_session_function(&env,0);
    const int64_t subscribe=laxis_native_timer_session_function(&env,6);
    CHECK(after>0 && subscribe>0);
    while (laxis_arena_scalar(memory,3,99)>0) {}
    const int64_t invalid_args[]={one,0};
    CHECK(laxis_native_call(&env,after,-1,invalid_args,1)==-51);
    CHECK(laxis_native_call(&env,subscribe,-1,invalid_args,1)==-51);
    CHECK(laxis_timer_schedule_boxed_value(&session.timers,0,0,0)==-2);
    CHECK(laxis_timer_schedule_boxed_value(&session.timers,1,0,0)==-50);
    session.timers.now=INT64_MAX;
    CHECK(laxis_timer_schedule_boxed_value(&session.timers,1,0,identity)==-6);
    session.timers.next=INT64_MAX;
    CHECK(laxis_timer_schedule_boxed_value(&session.timers,1,0,identity)==-8);
    session.timers.next=2;
    session.timers.capacity=1;
    CHECK(laxis_timer_schedule_boxed_value(&session.timers,1,0,identity)==-4);
    session.timers.capacity=4;
    session.timers.now=0;
    session.events.capacity=1;
    CHECK(laxis_event_on_boxed_value(&session.events,one,0)==-3);
    CHECK(laxis_event_on_boxed_value(&session.events,topic,0)==-50);
    CHECK(laxis_event_on_boxed_value(&session.events,topic,identity)==-4);
    session.events.capacity=4;
    CHECK(laxis_native_timer_after(&env,one,identity)==-53);
    CHECK(laxis_native_timer_every(&env,one,identity)==-53);
    CHECK(laxis_native_event_subscribe(&env,topic,identity)==-53);
    CHECK(session.timers.next==2 && session.timers.used==1);
    CHECK(session.events.next==2 && session.events.used==1);
    CHECK(laxis_timer_advance(&session.timers,1,0)==1 && timers_fired==1);
    struct event_fixture sink={0};
    CHECK(laxis_event_emit(&session.events,topic,one,event_sink,&sink)==1);
    CHECK(sink.used==1 && sink.seen[0]==one && events_fired==1);
    CHECK(laxis_timer_cancel(&session.timers,2)==0);
    CHECK(laxis_event_off(&session.events,2)==0);
    CHECK(laxis_timer_schedule(&session.timers,1,0,count_timer,&timers_fired)==2);
    CHECK(laxis_event_on(&session.events,topic,count_event,&events_fired)==2);
    puts("PASS: raw -53 for timer/event boxed ID leaves no registration, callbacks, or lost IDs");
}

int main(void) {
    CHECK(laxis_arena_init(memory,sizeof memory,FIXTURE_SLOTS,FIXTURE_TEXT)==0);
    CHECK(laxis_environment_init(&env,memory,frames,8,rows,16)==0);
    CHECK(laxis_aot_install_native_entries(&env)==0);
    const int64_t identity=laxis_native_function_new(&env,0);
    const int64_t failing=laxis_native_function_new(&env,1);
    const int64_t binary=laxis_native_function_new(&env,2);
    CHECK(identity>0 && failing>0 && binary>0);

    struct laxis_timer_queue q;
    struct laxis_timer_entry storage[4];
    CHECK(laxis_timer_queue_init(&q,storage,4,NULL)==0);
    CHECK(laxis_timer_schedule_value(&q,1,0,identity)==-3);
    CHECK(laxis_timer_queue_init_for_environment(&q,storage,4,NULL,&env)==0);
    CHECK(laxis_timer_schedule_value(&q,1,0,0)==-50);

    CHECK(laxis_timer_schedule_value(&q,0,0,identity)==-2);
    CHECK(laxis_environment_begin(&env)==0);
    CHECK(laxis_timer_schedule_value(&q,1,0,identity)==-3);
    CHECK(laxis_timer_advance(&q,1,0)==-3);
    CHECK(laxis_environment_rollback(&env)==0);
    CHECK(laxis_timer_clock_value(&q)==0);

    CHECK(laxis_timer_schedule_value(&q,10,0,identity)==1);
    CHECK(laxis_timer_schedule_value(&q,10,0,failing)==2);
    CHECK(laxis_timer_advance(&q,20,0)==-52);
    CHECK(laxis_timer_clock_value(&q)==10);
    CHECK(laxis_arena_scalar_payload(memory,(int64_t)memory[0]-1)==10);
    CHECK(laxis_arena_scalar_payload(memory,(int64_t)memory[0])==10);
    CHECK(laxis_timer_cancel(&q,1)==0 && laxis_timer_cancel(&q,2)==0);
    const int64_t periodic=laxis_timer_schedule_value(&q,5,1,identity);
    CHECK(periodic==3);
    CHECK(laxis_timer_advance(&q,11,0)==2 && laxis_timer_clock_value(&q)==21);
    CHECK(laxis_arena_scalar_payload(memory,(int64_t)memory[0])==20);
    CHECK(laxis_timer_cancel(&q,periodic)==1);
    CHECK(laxis_timer_advance(&q,77,0)==0 && laxis_timer_clock_value(&q)==98);
    const int64_t wrong_once=laxis_timer_schedule_value(&q,2,0,binary);
    const int64_t wrong_periodic=laxis_timer_schedule_value(&q,3,1,binary);
    CHECK(wrong_once==4 && wrong_periodic==5);
    CHECK(laxis_timer_advance(&q,10,0)==-51 && laxis_timer_clock_value(&q)==100);
    CHECK(laxis_timer_cancel(&q,wrong_once)==0);
    CHECK(laxis_timer_advance(&q,1,0)==-51 && laxis_timer_clock_value(&q)==101);
    CHECK(laxis_timer_advance(&q,3,0)==-51 && laxis_timer_clock_value(&q)==104);
    CHECK(laxis_timer_cancel(&q,wrong_periodic)==1);
    CHECK(laxis_timer_advance(&q,0,0)==0);
    puts("PASS: native timer delivers due times, propagates errors, and cancels periodic callbacks");
    check_capacity(identity);
    check_events(identity,failing,binary);
    check_compiled_session(identity);
    check_first_class_session(0);
    check_first_class_session(1);
    check_domain_limits();
    check_render_shadow();
    check_registration_exhaustion();
}

#endif
