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

/* Publish through an already opened directory; never replace any entry. */
static int64_t publish(int parent,const char *name,const unsigned char *data,size_t size) {
    char temporary[64];
    int fd=-1;
    for (unsigned attempt=0;attempt<64;++attempt) {
        snprintf(temporary,sizeof(temporary),".laxis-seed-%ld-%u",(long)getpid(),attempt);
        fd=openat(parent,temporary,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
        if (fd>=0 || errno!=EEXIST) break;
    }
    if (fd<0) return -2;
    int64_t result=write_all(fd,data,(size_t)size)==0 ? 0 : -2;
    if (close(fd)!=0) result=-2;
    if (result==0 && linkat(parent,temporary,parent,name,0)!=0)
        result=errno==EEXIST ? -5 : -2;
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

/* Source-generated calls admit only the two create-if-missing companions. */
INTERNAL int64_t laxis_workspace_companion_write(int root,const char *dir,const char *name,
        const unsigned char *data,int64_t size) {
    if (root<0 || !dir || !name || !data || size<1 || size>65536) return -3;
    if (strcmp(dir,"src/lib") || (strcmp(name,"lazy.lxs") && strcmp(name,"device.lxs"))) return -3;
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
    close(lib);
    return result;
}
