#define _POSIX_C_SOURCE 200809L
#include "runtime-bindings.h"
#include <dirent.h>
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
extern int64_t laxis_native_startup_literal_text(struct laxis_environment*,const unsigned char*,int64_t);
extern int64_t laxis_native_startup_bool(struct laxis_environment*,int64_t);

static int path_char(unsigned char ch) {
    return (ch>='a' && ch<='z') || (ch>='A' && ch<='Z') ||
        (ch>='0' && ch<='9') || ch=='.' || ch=='-' || ch=='_';
}
static int workspace_path_kind(struct laxis_environment *env,int64_t name,
        char local[PATH_LIMIT+1],int assembly) {
    if (!env || !env->arena || env->open || !env->studio_entry_fd_plus_one) return -3;
    const struct text_view path=laxis_arena_text_view(env->arena,name);
    if (!path.data || path.length<1 || path.length>PATH_LIMIT) return WORKSPACE_PATH;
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
    if (!suffix || suffix==local+start) return WORKSPACE_PATH;
    if (assembly==1)
        return !strncmp(local,"build-asm/",10) && !strcmp(suffix,".S") ? 0 : WORKSPACE_PATH;
    if (assembly==2) {
        if (strncmp(local,"projects/",9)) return WORKSPACE_PATH;
        const char *project_end=strchr(local+9,'/');
        return project_end && !strncmp(project_end,"/assets/",8) ? 0 : WORKSPACE_PATH;
    }
    if (strcmp(suffix,".lisp") && strcmp(suffix,".lxs") && strcmp(suffix,".lxp") &&
        strcmp(suffix,".lxw") && strcmp(suffix,".lxd")) return WORKSPACE_PATH;
    return 0;
}
static int workspace_path(struct laxis_environment *env,int64_t name,char local[PATH_LIMIT+1]) {
    return workspace_path_kind(env,name,local,0);
}
static int workspace_open_kind(struct laxis_environment *env,int64_t name,int assembly) {
    char local[PATH_LIMIT+1];
    const int valid=workspace_path_kind(env,name,local,assembly);
    if (valid<0) return valid;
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
static int workspace_open(struct laxis_environment *env,int64_t name) {
    return workspace_open_kind(env,name,0);
}

INTERNAL int64_t laxis_native_studio_workspace_present(struct laxis_environment *env,int64_t path) {
    const int fd=workspace_open(env,path);
    if (fd<0 && fd!=WORKSPACE_MISSING) return fd;
    if (fd>=0) close(fd);
    return laxis_native_startup_bool(env,fd>=0);
}
/* The standalone LAXIS policy validates asset types and names first;
 * this capability answers only whether the confined leaf is regular. */
INTERNAL int64_t laxis_native_studio_app_asset_present(struct laxis_environment *env,int64_t name) {
    if (!env || !env->arena || env->open || !env->studio_entry_fd_plus_one) return -50;
    const int fd=workspace_open_kind(env,name,2);
    if (fd>=0) close(fd);
    return laxis_native_startup_bool(env,fd>=0);
}

/* A valid source path need not exist yet. Never follow existing symlinks,
 * and do not open the leaf (it may be special). */
INTERNAL int64_t laxis_native_studio_workspace_safe(struct laxis_environment *env,int64_t name) {
    char local[PATH_LIMIT+1];
    const int valid=workspace_path(env,name,local);
    if (valid<0) return valid==WORKSPACE_PATH ? laxis_native_startup_bool(env,0) : valid;
    const int root=env->studio_entry_fd_plus_one-1;
    int parent=root;
    int safe=0;
    char *part=local;
    for (;;) {
        char *slash=strchr(part,'/');
        if (!slash) {
            struct stat info;
            int status;
            do { status=fstatat(parent,part,&info,AT_SYMLINK_NOFOLLOW); }
            while (status<0 && errno==EINTR);
            safe=status==0 ? !S_ISLNK(info.st_mode) : errno==ENOENT;
            break;
        }
        *slash='\0';
        int fd;
        do { fd=openat(parent,part,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC); }
        while (fd<0 && errno==EINTR);
        if (fd<0) { safe=errno==ENOENT; break; }
        if (parent!=root) close(parent);
        parent=fd;
        part=slash+1;
    }
    if (parent!=root) close(parent);
    return laxis_native_startup_bool(env,safe);
}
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

extern int64_t laxis_native_studio_source(struct laxis_environment*);
static int same_workspace_bytes(int fd,const unsigned char *data,size_t size);

/* Read an already-confined descriptor, counting bytes from the descriptor
 * rather than trusting its size or handing a pathname back to the caller. */
static int64_t workspace_read_owned(struct laxis_environment *env,int fd) {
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

/* Only the private compiled LAXIS asset gate calls this transport. It is
 * not a source-read or guest primitive. */
INTERNAL int64_t laxis_native_studio_app_asset_bytes(struct laxis_environment *env,int64_t name) {
    const int fd=workspace_open_kind(env,name,2);
    return fd<0 ? fd : workspace_read_owned(env,fd);
}

INTERNAL int64_t laxis_native_studio_workspace_read(struct laxis_environment *env,int64_t path) {
    const int fd=workspace_open(env,path);
    if (fd<0) return fd;
    /* Share immutable linked bytes by value only after an exact bounded read.
     * An edited file still follows normal path, size and allocation rules. */
    struct stat info;
    if (env->studio_source_bytes && env->studio_source_length>0 &&
        env->studio_source_length<=READ_LIMIT && fstat(fd,&info)==0 &&
        info.st_size==env->studio_source_length) {
        const int exact=same_workspace_bytes(fd,env->studio_source_bytes,
            (size_t)env->studio_source_length);
        if (exact!=0 || lseek(fd,0,SEEK_SET)!=0) {
            close(fd);
            return exact>0 ? laxis_native_studio_source(env) : WORKSPACE_IO;
        }
    }
    return workspace_read_owned(env,fd);
}

/* Platform directory transport. File eligibility is the linked LAXIS
 * workspace policy, shared with the seed reader. Never trust d_type. */
enum { SCAN_DEPTH=32, SCAN_ENTRIES=10000, SCAN_PATH=4096, SCAN_BYTES=1048576 };
struct workspace_listing {
    char **names;
    size_t count, bytes, remaining;
    char path[SCAN_PATH];
};
extern int64_t laxis_reader_seed_project_name(const char*,int64_t);
extern int64_t laxis_native_startup_pair(struct laxis_environment*,int64_t,int64_t);

static int workspace_directory(int fd,const char *name) {
    int result;
    do { result=openat(fd,name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC); }
    while (result<0 && errno==EINTR);
    return result;
}

static int list_directory(int parent,const char *directory,
        struct workspace_listing *listing,size_t prefix,unsigned depth) {
    if (depth>=SCAN_DEPTH) return WORKSPACE_LIMIT;
    const int fd=workspace_directory(parent,directory);
    if (fd<0) return errno==ENOENT ? 0 : WORKSPACE_IO;
    DIR *stream=fdopendir(fd);
    if (!stream) { close(fd); return WORKSPACE_IO; }
    int status=0;
    for (;;) {
        errno=0;
        struct dirent *entry=readdir(stream);
        if (!entry) { if (errno) status=WORKSPACE_IO; break; }
        const char *name=entry->d_name;
        if (!strcmp(name,".") || !strcmp(name,"..") || !strcmp(name,".git")) continue;
        if (!listing->remaining) { status=WORKSPACE_LIMIT; break; }
        --listing->remaining;
        struct stat info;
        int checked;
        do { checked=fstatat(fd,name,&info,AT_SYMLINK_NOFOLLOW); }
        while (checked<0 && errno==EINTR);
        if (checked<0) {
            if (errno==ENOENT) continue;
            status=WORKSPACE_IO; break;
        }
        const size_t size=strlen(name);
        const int folder=S_ISDIR(info.st_mode);
        if (!folder && (!S_ISREG(info.st_mode) || !laxis_reader_seed_project_name(name,(int64_t)size)))
            continue;
        if (prefix+size+1>=sizeof(listing->path)) { status=WORKSPACE_LIMIT; break; }
        memcpy(listing->path+prefix,name,size+1);
        const size_t length=prefix+size;
        if (folder) {
            listing->path[length]='/';
            status=list_directory(fd,name,listing,length+1,depth+1);
            if (status<0) break;
        } else {
            if (length+1>SCAN_BYTES-listing->bytes) { status=WORKSPACE_LIMIT; break; }
            char *copy=strdup(listing->path);
            if (!copy) { status=-53; break; }
            listing->names[listing->count++]=copy;
            listing->bytes+=length+1;
        }
    }
    const int closed=closedir(stream);
    return status==0 && closed!=0 ? WORKSPACE_IO : status;
}

static int compare_paths(const void *a,const void *b) {
    return strcmp(*(const char *const *)a,*(const char *const *)b);
}

INTERNAL int64_t laxis_native_studio_workspace_files(struct laxis_environment *env) {
    if (!env || !env->arena || env->open || !env->studio_entry_fd_plus_one) return -3;
    struct workspace_listing listing={.remaining=SCAN_ENTRIES};
    listing.names=calloc(SCAN_ENTRIES,sizeof(*listing.names));
    if (!listing.names) return -53;
    int64_t result=list_directory(env->studio_entry_fd_plus_one-1,".",&listing,0,0);
    if (result==0 && listing.count) {
        qsort(listing.names,listing.count,sizeof(*listing.names),compare_paths);
        result=laxis_environment_begin(env);
        if (result==0) {
            /* The arena's canonical empty list is handle zero. */
            for (size_t i=listing.count; i>0 && result>=0; --i) {
                const char *name=listing.names[i-1];
                const int64_t path=laxis_native_startup_literal_text(env,(const unsigned char *)name,(int64_t)strlen(name));
                result=path<0 ? path : laxis_native_startup_pair(env,path,result);
            }
            if (result>=0) {
                const int64_t committed=laxis_environment_commit(env);
                if (committed<0) result=committed;
            }
            if (result<0) (void)laxis_environment_rollback(env);
        }
    }
    for (size_t i=0;i<listing.count;++i) free(listing.names[i]);
    free(listing.names);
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

static int same_workspace_bytes(int fd,const unsigned char *data,size_t size) {
    unsigned char chunk[4096];
    size_t offset=0;
    for (;;) {
        ssize_t got=read(fd,chunk,sizeof(chunk));
        if (got<0 && errno==EINTR) continue;
        if (got<0) return WORKSPACE_IO;
        if (!got) return offset==size;
        if ((size_t)got>size-offset || memcmp(chunk,data+offset,(size_t)got)) return 0;
        offset+=(size_t)got;
    }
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
    const int valid=workspace_path_kind(env,path,local,assembly);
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
            ? same_workspace_bytes(old,text.data,(size_t)text.length) : WORKSPACE_IO;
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
    const int fd=workspace_open_kind(env,path,1);
    if (fd<0) return laxis_native_startup_bool(env,0);
    const int matches=same_workspace_bytes(fd,text.data,(size_t)text.length);
    close(fd);
    return laxis_native_startup_bool(env,matches==1);
}

/* Delete only the fixed assembly leaf inside a validated build output path.
 * Unlike a write, cleaning a missing output must not create directories. */
INTERNAL int64_t laxis_native_studio_remove_assembly(struct laxis_environment *env,int64_t path) {
    char local[PATH_LIMIT+1],*leaf;
    const int valid=workspace_path_kind(env,path,local,1);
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
