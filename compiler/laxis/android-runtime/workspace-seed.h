#ifndef LAXIS_ANDROID_WORKSPACE_SEED_H
#define LAXIS_ANDROID_WORKSPACE_SEED_H
#include <stdint.h>

/* Implemented only in a build-owned seed archive. A trusted host supplies
 * a borrowed app-private workspace directory descriptor. Use one workspace
 * owner at a time. Returns 0 (not empty), 4 (seeded), or a negative status.
 * Individual files publish atomically; the seed is not a multi-file txn. */
int64_t laxis_aot_seed_workspace(int workspace_fd);
#endif
