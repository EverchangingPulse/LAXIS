#define _POSIX_C_SOURCE 200809L
#include "studio-first-stage.h"
#include "activation-data.h"
#include <errno.h>
#include <sys/stat.h>

#define INTERNAL __attribute__((visibility("hidden")))
extern int64_t laxis_aot_activate_startup(struct laxis_environment*,struct laxis_activation_failure*);
extern int64_t laxis_aot_activate_startup_imports(struct laxis_environment*,struct laxis_activation_failure*);
extern int64_t laxis_reader_studio_first_stage(struct laxis_environment*,int64_t,
    struct laxis_studio_first_stage_result*);

INTERNAL int64_t laxis_studio_first_stage_session_valid(const struct laxis_environment *env) {
    return env && env->arena && env->frames && env->rows && !env->open &&
        !env->native_entries && !env->native_count && env->frames_used==1 &&
        env->committed_frames==1 && env->rows_used==0 && env->committed_rows==0;
}
INTERNAL int64_t laxis_studio_first_stage_fd_valid(int fd) {
    if (fd<0) return 0;
    struct stat info;
    int result;
    do { result=fstat(fd,&info); } while (result!=0 && errno==EINTR);
    return result==0 && S_ISDIR(info.st_mode);
}
INTERNAL int64_t laxis_studio_first_stage_activate(struct laxis_environment *env,
        struct laxis_studio_first_stage_result *out) {
    struct laxis_activation_failure failure={-1,0};
    const int64_t status=laxis_aot_activate_startup(env,&failure);
    if (out) out->record=failure.record;
    return status;
}
INTERNAL int64_t laxis_studio_first_stage_imports(struct laxis_environment *env,
        struct laxis_studio_first_stage_result *out) {
    struct laxis_activation_failure failure={-1,0};
    const int64_t status=laxis_aot_activate_startup_imports(env,&failure);
    if (out) out->record=failure.record;
    return status;
}
INTERNAL int64_t laxis_studio_first_stage_report(struct laxis_studio_first_stage_result *out,
        int64_t phase,int64_t status,int64_t files) {
    if (out) {
        out->phase=phase;
        out->status=status;
        out->files_created=files;
    }
    return status;
}
int64_t laxis_studio_first_stage(struct laxis_environment *env,int fd,
        struct laxis_studio_first_stage_result *out) {
    if (out) *out=(struct laxis_studio_first_stage_result){LAXIS_STUDIO_STAGE_ADMISSION,0,-1,0};
    return laxis_reader_studio_first_stage(env,fd,out);
}
