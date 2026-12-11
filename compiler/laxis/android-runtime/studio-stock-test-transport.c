#include "native-test-session.h"
#include <string.h>

extern int64_t laxis_studio_stock_test_install(struct laxis_environment*);
extern const int64_t laxis_studio_stock_test_bridge,laxis_studio_stock_test_entry;
extern const unsigned char laxis_studio_stock_test_source[],laxis_studio_stock_test_dependency[];
extern const uint64_t laxis_studio_stock_test_source_size,laxis_studio_stock_test_dependency_size;
struct stock_text { const unsigned char *data; uint64_t length; };
extern struct stock_text laxis_arena_text_view(void*,int64_t);
extern int64_t laxis_native_startup_literal_text(struct laxis_environment*,const unsigned char*,int64_t);
extern int64_t laxis_native_startup_bool(struct laxis_environment*,int64_t);
extern int64_t laxis_native_box_i64(struct laxis_environment*,int64_t);
extern int64_t laxis_native_startup_pair(struct laxis_environment*,int64_t,int64_t);

static int matches(void *arena,int64_t value,const unsigned char *bytes,uint64_t size) {
    const struct stock_text text=laxis_arena_text_view(arena,value);
    return text.data && text.length==size && memcmp(text.data,bytes,(size_t)size)==0;
}

__attribute__((visibility("hidden")))
int64_t laxis_studio_stock_test_run(struct laxis_environment *env,int64_t program,int64_t dependency) {
    if (!matches(env->arena,program,laxis_studio_stock_test_source,laxis_studio_stock_test_source_size) ||
        !matches(env->arena,dependency,laxis_studio_stock_test_dependency,laxis_studio_stock_test_dependency_size))
        return 0;
    struct laxis_test_result result={0};
    const int64_t status=laxis_native_test_execute(laxis_studio_stock_test_install,
        laxis_studio_stock_test_bridge,laxis_studio_stock_test_entry,&result);
    if (status<0) return status;
    const int64_t message=laxis_native_startup_literal_text(env,(const unsigned char*)result.text,
        (int64_t)result.length);
    const int64_t passed=result.passed, elapsed=result.elapsed_ms;
    laxis_native_test_result_dispose(&result);
    if (message<0) return message;
    const int64_t time=laxis_native_box_i64(env,elapsed);
    if (time<0) return time;
    const int64_t flag=laxis_native_startup_bool(env,passed);
    if (flag<0) return flag;
    const int64_t last=laxis_native_startup_pair(env,time,0);
    if (last<0) return last;
    const int64_t tail=laxis_native_startup_pair(env,message,last);
    return tail<0 ? tail : laxis_native_startup_pair(env,flag,tail);
}
