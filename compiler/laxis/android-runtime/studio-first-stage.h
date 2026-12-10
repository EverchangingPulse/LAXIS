#ifndef LAXIS_ANDROID_STUDIO_FIRST_STAGE_H
#define LAXIS_ANDROID_STUDIO_FIRST_STAGE_H
#include "runtime-bindings.h"

enum laxis_studio_first_stage_phase {
    LAXIS_STUDIO_STAGE_COMPLETE=0,
    LAXIS_STUDIO_STAGE_ADMISSION=1,
    LAXIS_STUDIO_STAGE_STATE=2,
    LAXIS_STUDIO_STAGE_SEED=3,
    LAXIS_STUDIO_STAGE_COMPANIONS=4,
    LAXIS_STUDIO_STAGE_IMPORTS=5
};
struct laxis_studio_first_stage_result {
    int64_t phase,status,record,files_created;
};

/* A trusted caller supplies a pristine initialized session and a borrowed
 * app-private workspace directory fd before starting workspace writers. Failure: discard session; filesystem
 * effects are not rolled back. Success does not imply Studio is ready:
 * remaining startup imports and dispatch still need to run. The imports
 * phase reports -61 when Bytecode differs from its compiled source. */
int64_t laxis_studio_first_stage(struct laxis_environment*,int workspace_fd,
    struct laxis_studio_first_stage_result*);
#endif
