#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char active[]="ide/studio-active-v239.lxs";
static const char backup[]="ide/studio-active-before-native-upgrade-0.lxs";
static const char marker[]="ide/.laxis-native-bundle-id.lxd";
static const char old[]="(def saved-override 1)\n";
static const char newer[]="(def new-source 2)\n";
static const char expected[]="(native-bundle-id 19 \"14929784346320683971\")\n";
static char root[64];
enum Failure { NONE, WRITE_FAIL, BACKUP_FAIL, ACTIVE_FAIL, MARKER_FAIL, ALREADY_EXISTS };
static enum Failure failure;
int64_t laxis_boot_apply_at_root(const char *,const char *,size_t);
ssize_t __real_write(int,const void *,size_t);
int __real_renameat(int,const char *,int,const char *);
int __real_linkat(int,const char *,int,const char *,int);
ssize_t __wrap_write(int fd,const void *bytes,size_t size) {
    if(failure==WRITE_FAIL){errno=EIO;return -1;}
    return __real_write(fd,bytes,size);
}
int __wrap_linkat(int source,const char *name,int dest,const char *target,int flags) {
    if(failure==BACKUP_FAIL){errno=EIO;return -1;}
    if(failure==ALREADY_EXISTS){
        int fd=openat(dest,target,O_WRONLY|O_CREAT|O_EXCL,0600);
        if(fd<0)abort();
        if(__real_write(fd,"new owner",9)!=9||close(fd))abort();
    }
    return __real_linkat(source,name,dest,target,flags);
}
int __wrap_renameat(int source,const char *name,int dest,const char *target) {
    if((failure==ACTIVE_FAIL&&!strcmp(target,active+4))||
       (failure==MARKER_FAIL&&!strcmp(target,marker+4))){errno=EIO;return -1;}
    return __real_renameat(source,name,dest,target);
}
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"boot file test line %d failed (%s)\n",__LINE__,root);return 1; } } while(0)
static void path(char *buffer,const char *leaf) {
    int length=snprintf(buffer,256,"%s/%s",root,leaf);
    if(length<0||length>=256)abort();
}
static int start(int ide) {
    strcpy(root,"boot-case.XXXXXX");
    if(!mkdtemp(root))return 0;
    char slash[256];path(slash,"ide");
    return !ide||!mkdir(slash,0700);
}
static int absent(const char *file) {
    char target[256];path(target,file);
    struct stat status;
    return lstat(target,&status)<0&&errno==ENOENT;
}
static int put(const char *file,const char *text) {
    char target[256];path(target,file);
    FILE *f=fopen(target,"wb");
    if(!f)return 0;
    int good=fputs(text,f)>=0;
    return !fclose(f)&&good;
}
static int same(const char *file,const char *text) {
    char target[256],bytes[256];path(target,file);
    FILE *f=fopen(target,"rb");
    if(!f)return 0;
    size_t n=fread(bytes,1,sizeof bytes,f);
    int exact=n==strlen(text)&&feof(f)&&!ferror(f)&&!memcmp(bytes,text,n);
    return !fclose(f)&&exact;
}
static int no_temp(void) {
    char target[256];path(target,"ide");
    DIR *dir=opendir(target);
    if(!dir)return 0;
    struct dirent *entry;
    int clean=1;
    while((entry=readdir(dir)))if(!strncmp(entry->d_name,".laxis-boot-",12))clean=0;
    return !closedir(dir)&&clean;
}
static int64_t upgrade(enum Failure fault) {
    failure=fault;
    int64_t result=laxis_boot_apply_at_root(root,newer,sizeof newer-1);
    failure=NONE;
    return result;
}
int main(void) {
    CHECK(start(0) && upgrade(NONE)==0 && absent("ide"));
    CHECK(start(1) && upgrade(NONE)==0 && absent(active) && absent(marker));
    CHECK(put(active,old) && upgrade(NONE)==0 && same(active,newer) && same(backup,old));
    CHECK(same(marker,expected) && no_temp() && upgrade(NONE)==0 && same(backup,old));
    CHECK(put(active,"(def current-override 3)\n") && upgrade(NONE)==0 &&
          same(active,"(def current-override 3)\n"));

    CHECK(start(1) && put(active,old) && put(backup,"keep"));
    CHECK(upgrade(NONE)==0 && same(backup,"keep") && same(active,newer));
    CHECK(same("ide/studio-active-before-native-upgrade-1.lxs",old) && no_temp());

    for(enum Failure fault=WRITE_FAIL;fault<=ALREADY_EXISTS;++fault) {
        CHECK(start(1) && put(active,old) && upgrade(fault)==-1 && absent(marker) && no_temp());
        CHECK(same(active,fault==MARKER_FAIL?newer:old));
        if(fault==ACTIVE_FAIL||fault==MARKER_FAIL)CHECK(same(backup,old));
        if(fault==ALREADY_EXISTS)CHECK(same(backup,"new owner"));
        CHECK(upgrade(NONE)==0 && same(active,newer) && same(marker,expected));
        if(fault==ALREADY_EXISTS)CHECK(same(backup,"new owner"));
    }
    char target[256];
    CHECK(start(1) && put("external","leave alone"));
    path(target,active);
    CHECK(!symlink("../external",target) && upgrade(NONE)==-1 && same("external","leave alone"));
    CHECK(start(1) && put(active,old) && put("outside","leave marker alone"));
    path(target,marker);
    CHECK(!symlink("../outside",target) && upgrade(NONE)==-1 && same(active,old) && absent(backup));
    CHECK(same("outside","leave marker alone"));
    CHECK(start(1));path(target,active);
    CHECK(!mkfifo(target,0600) && upgrade(NONE)==-1 && absent(marker));
    CHECK(start(1) && put(active,old));path(target,backup);
    CHECK(!mkdir(target,0700) && upgrade(NONE)==-1 && same(active,old) && absent(marker));
    CHECK(start(0));path(target,"ide");
    CHECK(!symlink(".",target) && upgrade(NONE)==-1 && absent("studio-active-v239.lxs"));
    CHECK(start(1));path(target,active);
    int fd=open(target,O_WRONLY|O_CREAT,0600);
    CHECK(fd>=0 && !ftruncate(fd,1048577) && !close(fd));
    CHECK(upgrade(NONE)==-1 && absent(marker) && absent(backup));
    return 0;
}
