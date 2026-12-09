/* QEMU + Bionic test for the actual compiled entry, not an Android Activity. */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

long laxis_startup_layout_read(int directory,unsigned char *out,size_t cap);
#define CHECK(condition) do { if (!(condition)) { fprintf(stderr,"case at line %d failed\n",__LINE__);return 1; } } while (0)
int main(int argc,char **argv) {
    CHECK(argc==4);
    int cold=open(argv[1],O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    int saved=open(argv[2],O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    int symbolic=open(argv[3],O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    CHECK(cold>=0 && saved>=0 && symbolic>=0);
    unsigned char actual[32769]={0};
    unsigned char expected[32768]={0};
    actual[32768]=0x5a;
    /* The normal app supplies a bundled default if the workspace is cold.
       The capability must report missing, never fabricate a successful file. */
    CHECK(laxis_startup_layout_read(cold,actual,32768)==-5);
    CHECK(laxis_startup_layout_read(symbolic,actual,32768)==-2);
    FILE *source=fopen("shipped-layout","rb");
    CHECK(source!=NULL);
    size_t size=fread(expected,1,sizeof expected,source);
    CHECK(size>0 && size<sizeof expected && ferror(source)==0 && fclose(source)==0);
    CHECK(laxis_startup_layout_read(saved,actual,size)==(long)size);
    CHECK(memcmp(actual,expected,size)==0 && actual[32768]==0x5a);
    CHECK(laxis_startup_layout_read(saved,actual,size-1)==-4);
    CHECK(laxis_startup_layout_read(-1,actual,size)==-1);
    CHECK(close(cold)==0 && close(saved)==0 && close(symbolic)==0);
    return 0;
}
