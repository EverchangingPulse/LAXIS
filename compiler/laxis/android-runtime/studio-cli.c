/* Native Studio command transport; no file evaluator or alternate runtime. */
#include "studio-request-json.h"
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum { REPLY_LIMIT=8388608, ARGUMENT_LIMIT=16384 };
static const struct laxis_studio_text absent={0};
extern struct laxis_studio_text laxis_aot_studio_source_view(void)
    __attribute__((weak,visibility("hidden")));
extern int64_t laxis_arena_kind(const void*,int64_t);
extern int64_t laxis_arena_car(const void*,int64_t);
extern int64_t laxis_arena_cdr(const void*,int64_t);
extern int64_t laxis_arena_scalar_payload(const void*,int64_t);
extern struct laxis_studio_text laxis_arena_text_view(const void*,int64_t);

static struct laxis_studio_text bytes(const char *text) {
    return (struct laxis_studio_text){(const unsigned char*)text,(int64_t)strlen(text)};
}

static int emit(const struct laxis_studio_json_buffer *out) {
    return out->used && fwrite(out->data,1,(size_t)out->used,stdout)==out->used &&
        fputc('\n',stdout)!=EOF && fflush(stdout)==0;
}

/* Authenticate the legacy source argument against what will actually execute.
 * The linked source is the anchor; this path never evaluates the caller file. */
static int matches_linked_source(const char *path) {
    if (!laxis_aot_studio_source_view) return 0;
    const struct laxis_studio_text source=laxis_aot_studio_source_view();
    if (!source.data || source.length<1) return 0;
    const int fd=open(path,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);
    if (fd<0) return 0;
    struct stat st;
    int ok=!fstat(fd,&st) && S_ISREG(st.st_mode) && st.st_size==source.length;
    int64_t offset=0;
    unsigned char chunk[4096];
    while (ok && offset<source.length) {
        const int64_t remaining=source.length-offset;
        const size_t count=remaining<(int64_t)sizeof chunk ? (size_t)remaining : sizeof chunk;
        const ssize_t n=read(fd,chunk,count);
        if (n<0 && errno==EINTR) continue;
        if (n<=0 || memcmp(chunk,source.data+offset,(size_t)n)) ok=0;
        else offset+=n;
    }
    if (ok) {
        ssize_t end;
        do { end=read(fd,chunk,1); } while (end<0 && errno==EINTR);
        ok=end==0;
    }
    close(fd);
    return ok;
}

/* Marshal four argv strings as one data-only Studio argument. */
static struct laxis_studio_text task_argument(char *const *items,unsigned char *out) {
    static const char hex[]="0123456789abcdef";
    size_t length=0;
    out[length++]='(';
    for (int i=0;i<4;i++) {
        if (i) out[length++]=' ';
        out[length++]='"';
        for (const unsigned char *p=(const unsigned char*)items[i];*p;p++) {
            if (length>ARGUMENT_LIMIT-24) return absent;
            const unsigned char c=*p;
            if (c=='"' || c=='\\') { out[length++]='\\'; out[length++]=c; }
            else if (c<32) {
                memcpy(out+length,"\\u00",4);
                length+=4;
                out[length++]=hex[c>>4]; out[length++]=hex[c&15];
            } else out[length++]=c;
        }
        out[length++]='"';
    }
    out[length++]=')';
    return (struct laxis_studio_text){out,(int64_t)length};
}

static int64_t discard_init(const void *arena,int64_t value,void *context) {
    (void)arena; (void)value; (void)context;
    return 0;
}

/* Consume the existing compiled agent-task ABI: (boolean report-text). */
static int64_t emit_task(const void *arena,int64_t value,void *context) {
    if (laxis_arena_kind(arena,value)!=2) return -52;
    const int64_t flag=laxis_arena_car(arena,value), tail=laxis_arena_cdr(arena,value);
    if (laxis_arena_kind(arena,flag)!=4 || laxis_arena_kind(arena,tail)!=2 ||
        laxis_arena_cdr(arena,tail)!=0) return -52;
    const struct laxis_studio_text report=laxis_arena_text_view(arena,laxis_arena_car(arena,tail));
    const int64_t passed=laxis_arena_scalar_payload(arena,flag);
    if (!report.data || report.length<0 || (passed!=0 && passed!=1)) return -52;
    if (fwrite(report.data,1,(size_t)report.length,stdout)!=(size_t)report.length ||
        fputc('\n',stdout)==EOF || fflush(stdout)) return -1;
    *(int*)context=passed ? 0 : 1;
    return 0;
}

static int ide_task(char **argv) {
    if (!matches_linked_source(argv[3])) {
        fputs("IDE source does not match the linked Studio build\n",stderr);
        return 1;
    }
    unsigned char encoded[ARGUMENT_LIMIT];
    const struct laxis_studio_text argument=task_argument(argv+4,encoded);
    if (!argument.data) {
        fputs("IDE task arguments exceed the Studio request limit\n",stderr);
        return 1;
    }
    const int fd=open(argv[2],O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
    if (fd<0) { perror("open Studio workspace"); return 1; }
    struct laxis_studio_owner *owner=NULL;
    struct laxis_studio_launch_result diagnostic;
    int result=1;
    int64_t status=laxis_studio_owner_start(fd,absent,absent,discard_init,NULL,&owner,&diagnostic);
    close(fd);
    if (status>=0)
        status=laxis_studio_owner_request(owner,bytes("agent-task"),argument,absent,emit_task,&result);
    laxis_studio_owner_destroy(owner);
    if (status<0) {
        fprintf(stderr,"Compiled Studio task failed (phase %" PRId64 ", status %" PRId64 ")\n",
            diagnostic.phase,status);
        return 1;
    }
    return result;
}

int main(int argc,char **argv) {
    if (argc==8 && strcmp(argv[1],"ide-task")==0) return ide_task(argv);
    if (argc<3 || strcmp(argv[1],"studio-request")!=0 || (argc-3)%3!=0) {
        fputs("Usage: lisp studio-request WORKSPACE [EVENT ARGUMENT EDITED ...]\n"
              "       lisp ide-task WORKSPACE LINKED_STUDIO_SOURCE PROJECT ACTION TARGET PROFILE\n",stderr);
        return 2;
    }
    const int fd=open(argv[2],O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
    if (fd<0) { perror("open Studio workspace"); return 1; }
    struct laxis_studio_json_buffer out={malloc(REPLY_LIMIT),REPLY_LIMIT,0};
    struct laxis_studio_owner *owner=NULL;
    struct laxis_studio_launch_result diagnostic={.phase=LAXIS_STUDIO_LAUNCH_SERVICES};
    int64_t status=out.data ? laxis_studio_owner_start_json(fd,absent,absent,&out,&owner,&diagnostic) : -53;
    close(fd);
    if (status>=0) {
        if (argc==3 && !emit(&out)) status=-1;
        for (int i=3;i<argc && status>=0;i+=3) {
            status=laxis_studio_owner_request_json(owner,bytes(argv[i]),bytes(argv[i+1]),bytes(argv[i+2]),&out);
            if (status>=0 && !emit(&out)) status=-1;
        }
    }
    laxis_studio_owner_destroy(owner);
    free(out.data);
    if (status<0) {
        fprintf(stderr,"Compiled Studio request failed (phase %" PRId64 ", status %" PRId64 ")\n",
            diagnostic.phase,status);
        return 1;
    }
    return 0;
}
