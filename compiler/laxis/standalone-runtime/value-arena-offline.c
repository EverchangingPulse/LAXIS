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
