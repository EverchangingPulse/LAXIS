#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define INTERNAL __attribute__((visibility("hidden")))
extern int64_t laxis_reader_seed_project_name(const char*,int64_t);

static int directory_fd(int parent,const char *name) {
    int fd;
    do { fd=openat(parent,name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC); }
    while (fd<0 && errno==EINTR);
    return fd;
}

static int64_t find_project(int fd,unsigned depth,unsigned *budget) {
    if (depth>=32) return -4;
    int scan_fd=directory_fd(fd,".");
    if (scan_fd<0) return -2;
    DIR *scan=fdopendir(scan_fd);
    if (!scan) { close(scan_fd); return -2; }
    int64_t answer=0;
    for (;;) {
        errno=0;
        struct dirent *item=readdir(scan);
        if (!item) { if (errno) answer=-2; break; }
        const char *name=item->d_name;
        if (!strcmp(name,".") || !strcmp(name,"..") || !strcmp(name,".git")) continue;
        if (*budget==0) { answer=-4; break; }
        --*budget;
        struct stat info;
        if (fstatat(fd,name,&info,AT_SYMLINK_NOFOLLOW)!=0) {
            if (errno==ENOENT) continue;
            answer=-2; break;
        }
        if (S_ISDIR(info.st_mode)) {
            int child=directory_fd(fd,name);
            if (child<0) { answer=-2; break; }
            answer=find_project(child,depth+1,budget);
            close(child);
        } else if (S_ISREG(info.st_mode)) {
            answer=laxis_reader_seed_project_name(name,(int64_t)strlen(name));
        }
        if (answer!=0) break;
    }
    closedir(scan);
    return answer;
}

INTERNAL int64_t laxis_workspace_seed_has_project(int fd) {
    unsigned budget=10000;
    return fd<0 ? -3 : find_project(fd,0,&budget);
}

static int write_all(int fd,const unsigned char *data,size_t size) {
    while (size!=0) {
        ssize_t done=write(fd,data,size);
        if (done<0 && errno==EINTR) continue;
        if (done<=0) return -1;
        size-=(size_t)done;
        data+=done;
    }
    int result;
    do { result=fsync(fd); } while (result!=0 && errno==EINTR);
    return result;
}

static int prepare(int parent,const unsigned char *data,size_t size,char temporary[64]) {
    int fd=-1;
    for (unsigned attempt=0;attempt<64;++attempt) {
        snprintf(temporary,64,".laxis-seed-%ld-%u",(long)getpid(),attempt);
        fd=openat(parent,temporary,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
        if (fd>=0 || errno!=EEXIST) break;
    }
    if (fd<0) return -1;
    int result=write_all(fd,data,size);
    if (close(fd)!=0) result=-1;
    if (result!=0) (void)unlinkat(parent,temporary,0);
    return result;
}

/* Publish through an already opened directory; never replace any entry. */
static int64_t publish(int parent,const char *name,const unsigned char *data,size_t size) {
    char temporary[64];
    if (prepare(parent,data,size,temporary)!=0) return -2;
    int64_t result=0;
    if (linkat(parent,temporary,parent,name,0)!=0) result=errno==EEXIST ? -5 : -2;
    (void)unlinkat(parent,temporary,0);
    if (result==0 && fsync(parent)!=0) result=-2;
    return result;
}

/* Source-generated seed calls pass only the private fixed src/tests paths. */
INTERNAL int64_t laxis_workspace_seed_write(int root,const char *dir,const char *name,
        const unsigned char *data,int64_t size) {
    if (root<0 || !dir || !name || !data || size<1 || size>65536) return -3;
    if (strcmp(dir,"src") && strcmp(dir,"tests")) return -3;
    if ((strcmp(dir,"src") || (strcmp(name,"main.lxs") && strcmp(name,"native.lxs")
            && strcmp(name,"collections.lxs"))) &&
        (strcmp(dir,"tests") || strcmp(name,"core.lxs"))) return -3;
    if (mkdirat(root,dir,0700)!=0 && errno!=EEXIST) return -2;
    int parent=directory_fd(root,dir);
    if (parent<0) return -2;
    int64_t result=publish(parent,name,data,(size_t)size);
    close(parent);
    return result;
}

struct companion_bytes { int64_t offset,length; };

static int compare_body(int fd,const unsigned char *expected,size_t size) {
    unsigned char buffer[4096];
    size_t off=0;
    while (off<size) {
        size_t want=size-off;
        if (want>sizeof(buffer)) want=sizeof(buffer);
        ssize_t got=pread(fd,buffer,want,(off_t)off);
        if (got<0 && errno==EINTR) continue;
        if (got<0) return -1;
        if (got==0 || memcmp(buffer,expected+off,(size_t)got)!=0) return 0;
        off+=(size_t)got;
    }
    ssize_t extra;
    do { extra=pread(fd,buffer,1,(off_t)off); } while (extra<0 && errno==EINTR);
    return extra<0 ? -1 : extra==0;
}

static int unchanged(const struct stat *a,const struct stat *b) {
    return a->st_dev==b->st_dev && a->st_ino==b->st_ino && a->st_size==b->st_size &&
        a->st_mtim.tv_sec==b->st_mtim.tv_sec && a->st_mtim.tv_nsec==b->st_mtim.tv_nsec &&
        a->st_ctim.tv_sec==b->st_ctim.tv_sec && a->st_ctim.tv_nsec==b->st_ctim.tv_nsec;
}

/* The trusted caller runs startup before admitting workspace writers. The
 * extra byte and identity checks also catch changes observed during staging;
 * rename itself is atomic but not a compare-and-swap against outside writers. */
static int64_t replace_legacy(int lib,const char *name,const unsigned char *data,size_t size,
        const struct companion_bytes *old) {
    int fd;
    do { fd=openat(lib,name,O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK); }
    while (fd<0 && errno==EINTR);
    if (fd<0) return -2;
    struct stat before,after;
    if (fstat(fd,&before)!=0 || !S_ISREG(before.st_mode)) { close(fd); return -2; }
    int64_t result=0;
    for (unsigned i=0;i<3 && old[i].length;i++) {
        if (before.st_size!=old[i].length) continue;
        const unsigned char *expected=(const unsigned char *)old+old[i].offset;
        int match=compare_body(fd,expected,(size_t)old[i].length);
        if (match<0) { result=-2; break; }
        if (!match) continue;
        char temporary[64];
        if (prepare(lib,data,size,temporary)!=0) { result=-2; break; }
        if (compare_body(fd,expected,(size_t)old[i].length)!=1 ||
                fstatat(lib,name,&after,AT_SYMLINK_NOFOLLOW)!=0 || !unchanged(&before,&after)) {
            result=-6;
        } else if (renameat(lib,temporary,lib,name)!=0 || fsync(lib)!=0) result=-2;
        (void)unlinkat(lib,temporary,0);
        break;
    }
    close(fd);
    return result;
}

/* Names and version sets are emitted by the LAXIS source compiler. */
INTERNAL int64_t laxis_workspace_companion_apply(int root,const char *name,
        const unsigned char *data,int64_t size,const struct companion_bytes *old) {
    if (root<0 || !name || !data || !old || size<1 || size>131072) return -3;
    const size_t n=strlen(name);
    if (n<5 || n>64 || name[0]=='.' || strchr(name,'/') || strcmp(name+n-4,".lxs")) return -3;
    if (mkdirat(root,"src",0700)!=0 && errno!=EEXIST) return -2;
    int src=directory_fd(root,"src");
    if (src<0) return -2;
    if (mkdirat(src,"lib",0700)!=0 && errno!=EEXIST) { close(src); return -2; }
    int lib=directory_fd(src,"lib");
    close(src);
    if (lib<0) return -2;
    struct stat info;
    int64_t result=0;
    if (fstatat(lib,name,&info,AT_SYMLINK_NOFOLLOW)!=0) {
        result=errno==ENOENT ? publish(lib,name,data,(size_t)size) : -2;
        if (result==-5)
            result=fstatat(lib,name,&info,AT_SYMLINK_NOFOLLOW)==0 && S_ISREG(info.st_mode) ? 0 : -2;
    } else if (!S_ISREG(info.st_mode)) result=-2;
    else if (old->length) result=replace_legacy(lib,name,data,(size_t)size,old);
    close(lib);
    return result;
}

/* Bind the shipped compiled subset only if the selected workspace source
 * is exactly the source the build used. Never follow workspace symlinks. */
INTERNAL int64_t laxis_workspace_bytecode_matches(int root,const unsigned char *data,int64_t size) {
    if (root<0 || !data || size<1 || size>65535) return -3;
    int src=directory_fd(root,"src");
    if (src<0) return -2;
    int lib=directory_fd(src,"lib");
    close(src);
    if (lib<0) return -2;
    int fd;
    do { fd=openat(lib,"bytecode.lxs",O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK); }
    while (fd<0 && errno==EINTR);
    if (fd<0) { close(lib); return -2; }
    struct stat before,after;
    int64_t result=-2;
    if (fstat(fd,&before)==0 && S_ISREG(before.st_mode)) {
        const int matched=compare_body(fd,data,(size_t)size);
        if (matched==0) result=-61;
        else if (matched==1 && fstatat(lib,"bytecode.lxs",&after,AT_SYMLINK_NOFOLLOW)==0)
            result=unchanged(&before,&after) ? 0 : -6;
    }
    close(fd);
    close(lib);
    return result;
}
