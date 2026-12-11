#define _GNU_SOURCE
#include "runtime-bindings.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>

/* Memory and ABI transport only. The linked LAXIS compiler generates these
 * words from a checked IR. Independently admit only the scalar operations
 * and balanced fixed-size stack saves it uses. No branch targets, calls,
 * system instructions, indirect loads, or executable writable pages. */
extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_arena_scalar_payload(void*,int64_t);
extern int64_t laxis_arena_car(void*,int64_t);
extern int64_t laxis_arena_cdr(void*,int64_t);
extern int64_t laxis_native_box_i64(struct laxis_environment*,int64_t);

enum { SCALAR_WORD_LIMIT=2048, SCALAR_MAX_SPILLS=16 };
enum {
    PUSH_X0=UINT32_C(0xf81f0fe0), POP_X9=UINT32_C(0xf84107e9),
    ADD_X9=UINT32_C(0x8b000120), SUB_X9=UINT32_C(0xcb000120),
    MUL_X9=UINT32_C(0x9b007d20), RETURN=UINT32_C(0xd65f03c0),
    LANDING=UINT32_C(0xd503245f)
};

static size_t scalar_code(void *arena,int64_t items,uint32_t code[SCALAR_WORD_LIMIT]) {
    size_t count=0;
    unsigned spills=0;
    int initialized=0,needs_operator=0;
    while (items) {
        if (count==SCALAR_WORD_LIMIT || laxis_arena_kind(arena,items)!=2) return 0;
        const int64_t value=laxis_arena_car(arena,items);
        if (laxis_arena_kind(arena,value)!=3) return 0;
        const int64_t raw=laxis_arena_scalar_payload(arena,value);
        if (raw<0 || (uint64_t)raw>UINT32_MAX) return 0;
        const uint32_t word=(uint32_t)raw;
        items=laxis_arena_cdr(arena,items);
        code[count++]=word;
        if (count==1) {
            if (word!=LANDING) return 0;
        } else if (needs_operator) {
            if (word!=ADD_X9 && word!=SUB_X9 && word!=MUL_X9) return 0;
            needs_operator=0;
        } else if ((word&UINT32_C(0xffe0001f))==UINT32_C(0xd2800000)) {
            initialized=1; /* MOVZ x0 at lane 0 */
        } else if ((word&UINT32_C(0xff80001f))==UINT32_C(0xf2800000)) {
            if (!initialized || !(word&UINT32_C(0x00600000))) return 0;
        } else if (word==PUSH_X0) {
            if (!initialized || spills==SCALAR_MAX_SPILLS) return 0;
            ++spills;
            initialized=0;
        } else if (word==POP_X9) {
            if (!initialized || !spills) return 0;
            --spills;
            needs_operator=1;
        } else if (word==RETURN) {
            return initialized && !spills && !items ? count : 0;
        } else return 0;
    }
    return 0;
}

__attribute__((visibility("hidden")))
int64_t laxis_native_studio_run_scalar(struct laxis_environment *env,int64_t words) {
    if (!env || !env->arena || env->open || !env->studio_entry_fd_plus_one) return -50;
    uint32_t code[SCALAR_WORD_LIMIT];
    const size_t count=scalar_code(env->arena,words,code);
    if (!count) return -52;
#if defined(__aarch64__) && defined(__linux__)
    const size_t size=count*sizeof code[0];
    void *memory=mmap(NULL,size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if (memory==MAP_FAILED) return 0;
    memcpy(memory,code,size);
    if (mprotect(memory,size,PROT_READ|PROT_EXEC)!=0) {
        (void)munmap(memory,size);
        return 0;
    }
    __builtin___clear_cache((char*)memory,(char*)memory+size);
    int64_t (*entry)(void);
    _Static_assert(sizeof entry==sizeof memory,"Unexpected entry pointer size");
    memcpy(&entry,&memory,sizeof entry);
    const int64_t value=entry();
    if (munmap(memory,size)!=0) return 0;
    return laxis_native_box_i64(env,value);
#else
    return 0;
#endif
}
