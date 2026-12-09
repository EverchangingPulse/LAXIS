/* Offline verifier uses Bionic libc in an ARM64 Linux user-mode emulator. */
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

_Static_assert(sizeof(struct stat)==128 && offsetof(struct stat,st_mode)==16, "Bionic stat ABI");
_Static_assert(S_IFMT==0xf000 && S_IFREG==0x8000, "Bionic file type ABI");
_Static_assert(O_RDONLY==0 && O_NONBLOCK==0x800 && O_DIRECTORY==0x4000 &&
               O_NOFOLLOW==0x8000 && O_CLOEXEC==0x80000 && EINTR==4, "Bionic constants");

long laxis_workspace_read(int directory,const char *path,size_t length,unsigned char *out,size_t cap);
#define READ(path, cap) laxis_workspace_read(root, path, sizeof(path)-1, out, cap)
#define CHECK(condition) do { if (!(condition)) { fprintf(stderr,"case at line %d failed\n",__LINE__);return 1; } } while (0)

int main(int argc,char **argv) {
    CHECK(argc==2);
    int root=open(argv[1],O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    CHECK(root>=0);
    unsigned char out[9]={0};
    out[8]=81;
    CHECK(READ("project/source.lxs",8)==8 && memcmp(out,"(ok)\n\0XY",8)==0);
    CHECK(READ("project/source.lxs",7)==-4 && out[8]==81);
    CHECK(READ("empty.lxs",0)==0);
    CHECK(READ("project/source.lxs",0)==-4);
    CHECK(READ("missing.lxs",8)==-5);
    CHECK(READ("link.lxs",8)==-2 && READ("linkdir/source.lxs",8)==-2);
    CHECK(READ("/empty.lxs",8)==-1 && READ("project//source.lxs",8)==-1);
    CHECK(READ("project/../empty.lxs",8)==-1 && READ("project/./source.lxs",8)==-1);
    CHECK(READ("empty.lxs/",8)==-1 && READ("empty.lxs\0ignored",8)==-1);
    CHECK(READ("project",8)==-3 && READ("pipe.lxs",8)==-3);
    CHECK(laxis_workspace_read(root,"empty.lxs",241,out,8)==-1);
    CHECK(laxis_workspace_read(root,"empty.lxs",9,out,1048577)==-1);
    CHECK(laxis_workspace_read(-1,"empty.lxs",9,out,8)==-1);
    for(int i=0;i<32;++i) {
        CHECK(READ("project/deep/source.lxs",8)==8);
        CHECK(READ("project/deep/missing.lxs",8)==-5);
    }
    int next=openat(root,"empty.lxs",O_RDONLY|O_CLOEXEC);
    CHECK(next==root+1);
    CHECK(close(next)==0 && close(root)==0);
    return 0;
}
