#define _POSIX_C_SOURCE 200809L
#include "runtime-bindings.h"
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define INTERNAL __attribute__((visibility("hidden")))
enum { PATH_LIMIT=240, READ_LIMIT=1048576 };
enum { WORKSPACE_PATH=-61, WORKSPACE_MISSING=-62, WORKSPACE_IO=-63, WORKSPACE_LIMIT=-64 };
struct text_view { const unsigned char *data; uint64_t length; };
extern struct text_view laxis_arena_text_view(void*,int64_t);
extern int64_t laxis_native_startup_literal_text(struct laxis_environment*,const unsigned char*,int64_t);
extern int64_t laxis_native_startup_bool(struct laxis_environment*,int64_t);

static int path_char(unsigned char ch) {
    return (ch>='a' && ch<='z') || (ch>='A' && ch<='Z') ||
        (ch>='0' && ch<='9') || ch=='.' || ch=='-' || ch=='_';
}
static int workspace_open(struct laxis_environment *env,int64_t name) {
    if (!env || !env->arena || env->open || !env->studio_entry_fd_plus_one) return -3;
    const struct text_view path=laxis_arena_text_view(env->arena,name);
    if (!path.data || path.length<1 || path.length>PATH_LIMIT) return WORKSPACE_PATH;
    char local[PATH_LIMIT+1];
    size_t start=0;
    for (size_t i=0;i<path.length;++i) {
        const unsigned char ch=path.data[i];
        if (ch=='/') {
            const size_t count=i-start;
            if (!count || (count==1 && path.data[start]=='.') ||
                (count==2 && path.data[start]=='.' && path.data[start+1]=='.')) return WORKSPACE_PATH;
            start=i+1;
        } else if (!path_char(ch)) return WORKSPACE_PATH;
        local[i]=(char)ch;
    }
    local[path.length]='\0';
    const char *suffix=strrchr(local+start,'.');
    if (!suffix || suffix==local+start ||
        (strcmp(suffix,".lisp") && strcmp(suffix,".lxs") && strcmp(suffix,".lxp") &&
         strcmp(suffix,".lxw") && strcmp(suffix,".lxd"))) return WORKSPACE_PATH;

    const int root=env->studio_entry_fd_plus_one-1;
    int parent=root;
    char *part=local;
    for (;;) {
        char *slash=strchr(part,'/');
        if (slash) *slash='\0';
        int fd;
        do {
            fd=openat(parent,part,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK|(slash ? O_DIRECTORY : 0));
        } while (fd<0 && errno==EINTR);
        const int error=errno;
        if (parent!=root) close(parent);
        if (fd<0) return error==ENOENT ? WORKSPACE_MISSING : WORKSPACE_IO;
        if (!slash) {
            struct stat info;
            int status;
            do { status=fstat(fd,&info); } while (status<0 && errno==EINTR);
            if (status<0 || !S_ISREG(info.st_mode)) { close(fd); return WORKSPACE_IO; }
            return fd;
        }
        parent=fd;
        part=slash+1;
    }
}
INTERNAL int64_t laxis_native_studio_workspace_present(struct laxis_environment *env,int64_t path) {
    const int fd=workspace_open(env,path);
    if (fd<0 && fd!=WORKSPACE_MISSING) return fd;
    if (fd>=0) close(fd);
    return laxis_native_startup_bool(env,fd>=0);
}
INTERNAL int64_t laxis_native_studio_workspace_read(struct laxis_environment *env,int64_t path) {
    const int fd=workspace_open(env,path);
    if (fd<0) return fd;
    unsigned char *data=malloc(READ_LIMIT+1);
    if (!data) { close(fd); return -53; }
    size_t size=0;
    int64_t result=WORKSPACE_LIMIT;
    while (size<=READ_LIMIT) {
        ssize_t got=read(fd,data+size,READ_LIMIT+1-size);
        if (got<0 && errno==EINTR) continue;
        if (got<0) { result=WORKSPACE_IO; break; }
        if (!got) { result=laxis_native_startup_literal_text(env,data,(int64_t)size); break; }
        size+=(size_t)got;
    }
    close(fd);
    free(data);
    return result;
}
