#define _POSIX_C_SOURCE 200809L
#include "runtime-bindings.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define INTERNAL __attribute__((visibility("hidden")))
enum { PATH_LIMIT=240, READ_LIMIT=1048576 };
enum { WORKSPACE_PATH=-61, WORKSPACE_MISSING=-62, WORKSPACE_IO=-63, WORKSPACE_LIMIT=-64 };
struct text_view { const unsigned char *data; uint64_t length; };
extern struct text_view laxis_arena_text_view(void*,int64_t);
extern int64_t laxis_native_startup_bool(struct laxis_environment*,int64_t);

extern int64_t laxis_native_studio_workspace_path(struct laxis_environment *,
        int64_t,char *,int64_t);
static int workspace_path(struct laxis_environment *env,int64_t name,char local[PATH_LIMIT+1]) {
    return laxis_native_studio_workspace_path(env,name,local,0);
}
extern int64_t laxis_native_studio_workspace_open_kind(struct laxis_environment *,
        int64_t,int64_t);
extern int64_t laxis_native_studio_workspace_same_bytes(int,const unsigned char *,size_t);
#if defined(__aarch64__)
_Static_assert(offsetof(struct laxis_environment,studio_entry_fd_plus_one)==120,"workspace fd ABI");
_Static_assert(offsetof(struct laxis_environment,studio_source_bytes)==144,"workspace source ABI");
_Static_assert(offsetof(struct laxis_environment,studio_source_length)==152,"workspace source size ABI");
_Static_assert(sizeof(struct stat)==128 && offsetof(struct stat,st_mode)==16 &&
               offsetof(struct stat,st_size)==48,"workspace Bionic stat ABI");
_Static_assert((O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK)==559104 &&
               O_DIRECTORY==16384 && AT_SYMLINK_NOFOLLOW==256 && EINTR==4 && ENOENT==2,
               "workspace Bionic POSIX flag ABI");
#endif

#ifndef LAXIS_STOCK_NATIVE_TEST
__attribute__((weak))
#endif
extern int64_t laxis_studio_stock_test_run(struct laxis_environment*,int64_t,int64_t);

INTERNAL int64_t laxis_native_studio_stock_test(struct laxis_environment *env,
        int64_t program,int64_t dependency) {
    if (!env || !env->arena || env->open || !env->studio_entry_fd_plus_one) return -50;
#ifndef LAXIS_STOCK_NATIVE_TEST
    if (!laxis_studio_stock_test_run) return 0;
#endif
    return laxis_studio_stock_test_run(env,program,dependency);
}

static int workspace_directory(int fd,const char *name) {
    int result;
    do { result=openat(fd,name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC); }
    while (result<0 && errno==EINTR);
    return result;
}

static int workspace_parent(struct laxis_environment *env,char *path,char **leaf,int create) {
    int fd=workspace_directory(env->studio_entry_fd_plus_one-1,".");
    if (fd<0) return WORKSPACE_IO;
    for (;;) {
        char *slash=strchr(path,'/');
        if (!slash) { *leaf=path; return fd; }
        *slash=0;
        if (!strcmp(path,".git")) { close(fd); return WORKSPACE_PATH; }
        int next=workspace_directory(fd,path);
        if (create && next<0 && errno==ENOENT) {
            if (mkdirat(fd,path,0700)==0 || errno==EEXIST) next=workspace_directory(fd,path);
        }
        const int error=errno;
        close(fd);
        if (next<0) return !create && error==ENOENT ? WORKSPACE_MISSING : WORKSPACE_IO;
        fd=next;
        path=slash+1;
    }
}

/* Stat a confined leaf without opening it or following symlinks. The
 * linked LAXIS caller decides which modes are eligible for a listing. */
INTERNAL int64_t laxis_native_studio_workspace_entry_mode(struct laxis_environment *env,int64_t name) {
    char local[PATH_LIMIT+1], *leaf=NULL;
    const int valid=workspace_path(env,name,local);
    if (valid<0) return valid;
    const int parent=workspace_parent(env,local,&leaf,0);
    if (parent<0) return parent;
    struct stat info;
    int status;
    do { status=fstatat(parent,leaf,&info,AT_SYMLINK_NOFOLLOW); }
    while (status<0 && errno==EINTR);
    const int error=errno;
    close(parent);
    if (status<0) return error==ENOENT ? WORKSPACE_MISSING : WORKSPACE_IO;
    return info.st_mode;
}

static int sync_workspace_fd(int fd) {
    int status;
    do { status=fsync(fd); } while (status<0 && errno==EINTR);
    return status;
}

static int atomic_workspace_write(int parent,const char *leaf,const unsigned char *data,size_t size) {
    char temp[64];
    int fd=-1;
    for (unsigned attempt=0;attempt<64;++attempt) {
        snprintf(temp,sizeof(temp),".laxis-write-%ld-%u",(long)getpid(),attempt);
        fd=openat(parent,temp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
        if (fd>=0 || errno!=EEXIST) break;
    }
    if (fd<0) return WORKSPACE_IO;
    int result=0;
    for (size_t offset=0;offset<size;) {
        ssize_t count=write(fd,data+offset,size-offset);
        if (count<0 && errno==EINTR) continue;
        if (count<=0) { result=WORKSPACE_IO; break; }
        offset+=(size_t)count;
    }
    if (result==0 && sync_workspace_fd(fd)<0) result=WORKSPACE_IO;
    if (close(fd)<0) result=WORKSPACE_IO;
    if (result==0 && renameat(parent,temp,parent,leaf)<0) result=WORKSPACE_IO;
    if (result<0) (void)unlinkat(parent,temp,0);
    return result;
}

static int64_t workspace_write_kind(struct laxis_environment *env,
        int64_t path,int64_t value,int assembly) {
    char local[PATH_LIMIT+1],*leaf;
    const int valid=laxis_native_studio_workspace_path(env,path,local,assembly);
    if (valid<0) return valid;
    const struct text_view text=laxis_arena_text_view(env->arena,value);
    if (!text.data) return -3;
    if (text.length>READ_LIMIT) return WORKSPACE_LIMIT;
    const int64_t yes=laxis_native_startup_bool(env,1);
    if (yes<0) return yes;
    const int parent=workspace_parent(env,local,&leaf,1);
    if (parent<0) return parent;
    int old;
    do { old=openat(parent,leaf,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK); }
    while (old<0 && errno==EINTR);
    int status;
    if (old>=0) {
        struct stat info;
        status=fstat(old,&info)==0 && S_ISREG(info.st_mode)
            ? laxis_native_studio_workspace_same_bytes(old,text.data,(size_t)text.length) : WORKSPACE_IO;
        close(old);
    } else status=errno==ENOENT ? 0 : WORKSPACE_IO;
    if (status==0) status=atomic_workspace_write(parent,leaf,text.data,(size_t)text.length);
    close(parent);
    return status<0 ? status : yes;
}

/* The LAXIS project transition invalidates borrowed debugger handles.
 * This only resets transport references, not Studio's own timer session. */
INTERNAL int64_t laxis_native_studio_clear_project_watch(struct laxis_environment *env,
        int64_t project) {
    if (!env || !env->arena || env->open || !env->studio_entry_fd_plus_one) return -50;
    if (!laxis_arena_text_view(env->arena,project).data) return -3;
    env->studio_watch_frame=0;
    env->studio_watch_frame_class=0;
    env->studio_watch_macro_class=0;
    return laxis_native_startup_bool(env,1);
}

/* Create an empty document without replacing a concurrently created leaf. */
INTERNAL int64_t laxis_native_studio_workspace_create(struct laxis_environment *env,
        int64_t path) {
    char local[PATH_LIMIT+1],*leaf;
    const int valid=workspace_path(env,path,local);
    if (valid<0) return valid;
    const int64_t yes=laxis_native_startup_bool(env,1);
    if (yes<0) return yes;
    const int64_t no=laxis_native_startup_bool(env,0);
    if (no<0) return no;
    const int parent=workspace_parent(env,local,&leaf,1);
    if (parent<0) return parent;
    int fd;
    do { fd=openat(parent,leaf,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600); }
    while (fd<0 && errno==EINTR);
    const int error=errno;
    const int result=fd>=0 ? close(fd) : -1;
    close(parent);
    if (fd<0 && error==EEXIST) return no;
    return result<0 ? WORKSPACE_IO : yes;
}

INTERNAL int64_t laxis_native_studio_workspace_write(struct laxis_environment *env,
        int64_t path,int64_t value) {
    return workspace_write_kind(env,path,value,0);
}
INTERNAL int64_t laxis_native_studio_workspace_write_assembly(struct laxis_environment *env,
        int64_t path,int64_t value) {
    return workspace_write_kind(env,path,value,1);
}

INTERNAL int64_t laxis_native_studio_assembly_matches(struct laxis_environment *env,
        int64_t path,int64_t expected) {
    if (!env || !env->arena || env->open || !env->studio_entry_fd_plus_one) return -50;
    const struct text_view text=laxis_arena_text_view(env->arena,expected);
    if (!text.data || text.length>READ_LIMIT) return -52;
    const int fd=laxis_native_studio_workspace_open_kind(env,path,1);
    if (fd<0) return laxis_native_startup_bool(env,0);
    const int matches=laxis_native_studio_workspace_same_bytes(fd,text.data,(size_t)text.length);
    close(fd);
    return laxis_native_startup_bool(env,matches==1);
}

/* Delete only the fixed assembly leaf inside a validated build output path.
 * Unlike a write, cleaning a missing output must not create directories. */
INTERNAL int64_t laxis_native_studio_remove_assembly(struct laxis_environment *env,int64_t path) {
    char local[PATH_LIMIT+1],*leaf;
    const int valid=laxis_native_studio_workspace_path(env,path,local,1);
    if (valid<0) return valid;
    const char *folder=strrchr(local,'/');
    if (!folder || strcmp(folder+1,"module.S") || folder-local<14 ||
        memcmp(folder-4,".lxs",4)) return WORKSPACE_PATH;
    const int64_t yes=laxis_native_startup_bool(env,1);
    if (yes<0) return yes;
    const int parent=workspace_parent(env,local,&leaf,0);
    if (parent<0) return parent==WORKSPACE_MISSING ? yes : parent;
    struct stat info;
    int status;
    do { status=fstatat(parent,leaf,&info,AT_SYMLINK_NOFOLLOW); }
    while (status<0 && errno==EINTR);
    if (status==0 && !S_ISREG(info.st_mode)) {
        close(parent);
        return WORKSPACE_IO;
    }
    if (status==0) {
        do { status=unlinkat(parent,leaf,0); } while (status<0 && errno==EINTR);
    }
    const int error=errno;
    close(parent);
    return status==0 || error==ENOENT ? yes : WORKSPACE_IO;
}
