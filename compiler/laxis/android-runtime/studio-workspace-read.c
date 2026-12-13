#define _POSIX_C_SOURCE 200809L
#include "runtime-bindings.h"
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#define INTERNAL __attribute__((visibility("hidden")))
struct text_view { const unsigned char *data; uint64_t length; };
extern struct text_view laxis_arena_text_view(void*,int64_t);
extern int64_t laxis_native_startup_bool(struct laxis_environment*,int64_t);
#if defined(__aarch64__)
_Static_assert(offsetof(struct laxis_environment,studio_entry_fd_plus_one)==120,"workspace fd ABI");
_Static_assert(offsetof(struct laxis_environment,studio_source_bytes)==144,"workspace source ABI");
_Static_assert(offsetof(struct laxis_environment,studio_source_length)==152,"workspace source size ABI");
_Static_assert(sizeof(struct stat)==128 && offsetof(struct stat,st_mode)==16 &&
               offsetof(struct stat,st_size)==48,"workspace Bionic stat ABI");
_Static_assert((O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK)==559104 &&
               (O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC)==557249 &&
               O_DIRECTORY==16384 && AT_SYMLINK_NOFOLLOW==256 && EINTR==4 && ENOENT==2 && EEXIST==17,
               "workspace Bionic POSIX flag ABI");
#endif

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
