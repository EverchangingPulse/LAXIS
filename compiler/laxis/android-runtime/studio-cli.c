/* Native Studio command transport; no file evaluator or alternate runtime. */
#include "studio-request-json.h"
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { REPLY_LIMIT=8388608 };
static const struct laxis_studio_text absent={0};

static struct laxis_studio_text bytes(const char *text) {
    return (struct laxis_studio_text){(const unsigned char*)text,(int64_t)strlen(text)};
}

static int emit(const struct laxis_studio_json_buffer *out) {
    return out->used && fwrite(out->data,1,(size_t)out->used,stdout)==out->used &&
        fputc('\n',stdout)!=EOF && fflush(stdout)==0;
}

int main(int argc,char **argv) {
    if (argc<3 || strcmp(argv[1],"studio-request")!=0 || (argc-3)%3!=0) {
        fputs("Usage: lisp studio-request WORKSPACE [EVENT ARGUMENT EDITED ...]\n",stderr);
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
