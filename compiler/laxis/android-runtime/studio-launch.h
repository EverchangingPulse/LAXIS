#ifndef LAXIS_ANDROID_STUDIO_LAUNCH_H
#define LAXIS_ANDROID_STUDIO_LAUNCH_H
#include "studio-first-stage.h"
#include "timer-session.h"

enum laxis_studio_launch_phase {
    LAXIS_STUDIO_LAUNCH_RUNNING=0,
    LAXIS_STUDIO_LAUNCH_FIRST_STAGE=1,
    LAXIS_STUDIO_LAUNCH_SERVICES=2,
    LAXIS_STUDIO_LAUNCH_ENTRY=3,
    LAXIS_STUDIO_LAUNCH_PREFERENCES=4
};
struct laxis_studio_launch_result {
    int64_t phase,status,value;
    struct laxis_studio_first_stage_result first_stage;
};
/* All storage and the app-private workspace fd are supplied by the platform
 * adapter. The compiled entry and startup data are linked together at build
 * time. Use once on a pristine session; discard the session on failure. */
int64_t laxis_studio_launch(struct laxis_environment*,int workspace_fd,
    struct laxis_timer_session*,struct laxis_timer_entry*,int64_t,
    struct laxis_event_entry*,int64_t,struct laxis_studio_launch_result*);
#endif
