/* Reference counts are extracted from the preexisting LAXIS reader, not this scanner. */
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
long laxis_startup_layout_read(int, unsigned char *, size_t);
long laxis_layout_lex(const unsigned char *, size_t, uint16_t *, size_t);
#define CHECK(condition) do { if (!(condition)) { fprintf(stderr,"case at line %d failed\n",__LINE__);return 1; } } while (0)
static unsigned char layout[32768];
static uint16_t events[32769];
#include "expected.h"
int main(void) {
    int workspace=open("workspace",O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    CHECK(workspace>=0);
    long loaded=laxis_startup_layout_read(workspace,layout,sizeof layout);
    CHECK(loaded>0 && loaded<(long)sizeof layout && close(workspace)==0);
    size_t n=(size_t)loaded;
    CHECK(laxis_layout_lex(layout,n,events,n)==(long)n);
    unsigned lists=0,atoms=0,strings=0,depth=0,maximum=0;
    for(size_t i=0;i<n;++i) {
        uint16_t event=events[i];
        if(event&8) { ++lists;++depth;if(depth>maximum)maximum=depth; }
        if(event&16) {CHECK(depth>0);--depth;}
        if(event&32) ++atoms;
        if(event&64) ++strings;
    }
    CHECK(depth==0 && lists==expected[0] && atoms==expected[1] && strings==expected[2] && maximum==expected[3]);
    const unsigned char mixed[]="(a; (ignored)\r\n \"a\\\";()\" b)";
    CHECK(laxis_layout_lex(mixed,sizeof(mixed)-1,events,32768)==sizeof(mixed)-1);
    CHECK(events[2]==132 && events[sizeof(mixed)-2]==144);
    CHECK(laxis_layout_lex((const unsigned char *)"\"unfinished\\",12,events,32768)==-1);
    CHECK(laxis_layout_lex((const unsigned char *)"\0",1,events,32768)==-1);
    CHECK(laxis_layout_lex(layout,n,events,n-1)==-1);
    CHECK(laxis_layout_lex(layout,32769,events,32769)==-1);
    CHECK(laxis_layout_lex((const unsigned char*)events,3,events,3)==-1);
    return 0;
}
