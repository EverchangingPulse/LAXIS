/* The platform only supplies raw counters. Studio owns formatting and
 * conditions in the compiled LAXIS memory-report handler. */
#include "runtime-bindings.h"

#define INTERNAL __attribute__((visibility("hidden")))
extern int laxis_platform_read_memory(int64_t values[6]) __attribute__((weak));
extern int64_t laxis_native_box_i64(struct laxis_environment *,int64_t);
extern int64_t laxis_native_startup_bool(struct laxis_environment *,int64_t);
extern int64_t laxis_native_startup_pair(struct laxis_environment *,int64_t,int64_t);

INTERNAL int64_t laxis_native_studio_memory_values(struct laxis_environment *env) {
    if (!env || !env->arena || env->open || !env->studio_entry_fd_plus_one) return -50;
    int64_t words[6]={0};
    if (!laxis_platform_read_memory || !laxis_platform_read_memory(words)) return 0;
    for (int i=0;i<5;++i) if (words[i]<0) return 0;
    if (words[5]!=0 && words[5]!=1) return 0;
    int64_t status=laxis_environment_begin(env);
    if (status<0) return status;
    int64_t result=0;
    for (int i=5;i>=0 && result>=0;--i) {
        const int64_t value=i==5 ? laxis_native_startup_bool(env,words[i]) : laxis_native_box_i64(env,words[i]);
        result=value<0 ? value : laxis_native_startup_pair(env,value,result);
    }
    status=result<0 ? result : laxis_environment_commit(env);
    if (status>=0) return result;
    (void)laxis_environment_rollback(env);
    return status;
}
