#ifndef LAXIS_ANDROID_STUDIO_LAUNCH_H
#define LAXIS_ANDROID_STUDIO_LAUNCH_H
#include "studio-first-stage.h"
#include "timer-session.h"
#include <sys/stat.h>

enum laxis_studio_launch_phase {
    LAXIS_STUDIO_LAUNCH_RUNNING=0,
    LAXIS_STUDIO_LAUNCH_FIRST_STAGE=1,
    LAXIS_STUDIO_LAUNCH_SERVICES=2,
    LAXIS_STUDIO_LAUNCH_ENTRY=3,
    LAXIS_STUDIO_LAUNCH_PREFERENCES=4,
    LAXIS_STUDIO_LAUNCH_INIT_REQUEST=5,
    LAXIS_STUDIO_LAUNCH_POST_SEED=6,
    LAXIS_STUDIO_LAUNCH_SOURCE=7
};
struct laxis_studio_launch_result {
    int64_t phase,status,value;
    struct laxis_studio_first_stage_result first_stage;
};
#if defined(__aarch64__)
#if defined(__cplusplus)
#define LAXIS_LAUNCH_ASSERT static_assert
#else
#define LAXIS_LAUNCH_ASSERT _Static_assert
#endif
LAXIS_LAUNCH_ASSERT(
    offsetof(struct laxis_environment, arena) == 0 &&
    offsetof(struct laxis_environment, open) == 72 &&
    offsetof(struct laxis_environment, timer_session) == 112 &&
    offsetof(struct laxis_environment, studio_entry_fd_plus_one) == 120 &&
    offsetof(struct laxis_environment, studio_dispatch_stage) == 124 &&
    offsetof(struct laxis_environment, studio_workspace_device) == 128 &&
    offsetof(struct laxis_environment, studio_workspace_inode) == 136 &&
    offsetof(struct laxis_environment, studio_source_bytes) == 144 &&
    offsetof(struct laxis_environment, studio_source_length) == 152 &&
    offsetof(struct laxis_environment, studio_source_handle) == 160,
    "native Studio launch source and request ABI");
LAXIS_LAUNCH_ASSERT(sizeof(struct laxis_studio_launch_result) == 56 &&
    offsetof(struct laxis_studio_launch_result, status) == 8 &&
    offsetof(struct laxis_studio_launch_result, value) == 16 &&
    offsetof(struct laxis_studio_launch_result, first_stage) == 24,
    "native Studio launch result ABI");
#if defined(__ANDROID__)
LAXIS_LAUNCH_ASSERT(sizeof(struct stat) == 128 &&
    offsetof(struct stat, st_dev) == 0 &&
    offsetof(struct stat, st_ino) == 8 &&
    offsetof(struct stat, st_mode) == 16,
    "native Studio Bionic fstat ABI");
#endif
#undef LAXIS_LAUNCH_ASSERT
#endif
/* All storage and the app-private workspace fd are supplied by the platform
 * adapter. The compiled entry and startup data are linked together at build
 * time. Use once on a pristine session; discard the session on failure. */
int64_t laxis_studio_launch(struct laxis_environment*,int workspace_fd,
    struct laxis_timer_session*,struct laxis_timer_entry*,int64_t,
    struct laxis_event_entry*,int64_t,struct laxis_studio_launch_result*);
/* Android's text arguments are length-delimited. The adapter owns the
 * input bytes and single-threaded session. Outputs are local arena handles. */
struct laxis_studio_text { const unsigned char *data; int64_t length; };
int64_t laxis_studio_launch_with_init(struct laxis_environment*,int workspace_fd,
    struct laxis_timer_session*,struct laxis_timer_entry*,int64_t,
    struct laxis_event_entry*,int64_t,
    struct laxis_studio_text argument,struct laxis_studio_text edited,
    struct laxis_studio_launch_result*);
int64_t laxis_studio_dispatch(struct laxis_environment*,int workspace_fd,
    struct laxis_studio_text event,struct laxis_studio_text argument,struct laxis_studio_text edited);
/* Only the build-owned read-only query entry is reachable. Inputs and
 * the synchronous encoder buffer must not alias owner storage. */
int64_t laxis_studio_query(struct laxis_environment*,int workspace_fd,
    struct laxis_studio_text first,struct laxis_studio_text second,void *out);
#endif
