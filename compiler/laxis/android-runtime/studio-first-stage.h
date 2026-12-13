#ifndef LAXIS_ANDROID_STUDIO_FIRST_STAGE_H
#define LAXIS_ANDROID_STUDIO_FIRST_STAGE_H
#include "runtime-bindings.h"
#if defined(__ANDROID__) && defined(__aarch64__)
#include <sys/stat.h>
#include <dirent.h>
#include <fcntl.h>
#endif

enum laxis_studio_first_stage_phase {
    LAXIS_STUDIO_STAGE_COMPLETE=0,
    LAXIS_STUDIO_STAGE_ADMISSION=1,
    LAXIS_STUDIO_STAGE_STATE=2,
    LAXIS_STUDIO_STAGE_SEED=3,
    LAXIS_STUDIO_STAGE_COMPANIONS=4
};
struct laxis_studio_first_stage_result {
    int64_t phase,status,record,files_created;
};

#if defined(__ANDROID__) && defined(__aarch64__)
#if defined(__cplusplus)
#define LAXIS_STAGE_ABI_ASSERT static_assert
#else
#define LAXIS_STAGE_ABI_ASSERT _Static_assert
#endif
LAXIS_STAGE_ABI_ASSERT(sizeof(struct stat) == 128 && offsetof(struct stat, st_mode) == 16 &&
    S_IFMT == 61440 && S_IFDIR == 16384, "Studio first-stage directory scratch ABI");
LAXIS_STAGE_ABI_ASSERT(offsetof(struct dirent, d_name) == 19 && S_IFREG == 32768, "Studio seed project-scan ABI");
LAXIS_STAGE_ABI_ASSERT((O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC) == 573440 &&
    AT_SYMLINK_NOFOLLOW == 256, "Studio seed project-scan flags");
LAXIS_STAGE_ABI_ASSERT((O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC) == 557249,
    "Studio seed staging flags");
LAXIS_STAGE_ABI_ASSERT((O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK) == 559104 &&
    offsetof(struct stat, st_dev) == 0 && offsetof(struct stat, st_ino) == 8 &&
    offsetof(struct stat, st_size) == 48 && offsetof(struct stat, st_mtim) == 88 &&
    offsetof(struct stat, st_ctim) == 104 && sizeof(struct timespec) == 16,
    "Studio companion identity ABI");
LAXIS_STAGE_ABI_ASSERT(offsetof(struct laxis_environment, arena) == 0 &&
    offsetof(struct laxis_environment, frames) == 8 && offsetof(struct laxis_environment, rows) == 16 &&
    offsetof(struct laxis_environment, frames_used) == 40 && offsetof(struct laxis_environment, rows_used) == 48 &&
    offsetof(struct laxis_environment, committed_frames) == 56 && offsetof(struct laxis_environment, committed_rows) == 64 &&
    offsetof(struct laxis_environment, native_entries) == 96 && offsetof(struct laxis_environment, native_count) == 104,
    "Studio first-stage environment ABI");
LAXIS_STAGE_ABI_ASSERT(sizeof(struct laxis_studio_first_stage_result) == 32 &&
    offsetof(struct laxis_studio_first_stage_result, record) == 16 &&
    offsetof(struct laxis_studio_first_stage_result, files_created) == 24,
    "Studio first-stage result ABI");
#undef LAXIS_STAGE_ABI_ASSERT
#endif

/* A trusted caller supplies a pristine initialized session and a borrowed
 * app-private workspace directory fd before starting workspace writers. Failure: discard session; filesystem
 * effects are not rolled back. Success does not imply Studio is ready:
 * later companion/upgrade forms and dispatch still need to run. */
int64_t laxis_studio_first_stage(struct laxis_environment*,int workspace_fd,
    struct laxis_studio_first_stage_result*);
#endif
