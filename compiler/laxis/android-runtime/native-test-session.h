#ifndef LAXIS_NATIVE_TEST_SESSION_H
#define LAXIS_NATIVE_TEST_SESSION_H
#include "native-callables.h"
#include <stddef.h>

typedef int64_t (*laxis_test_install)(struct laxis_environment*);
struct laxis_test_result {
    char *text;
    size_t length;
    int64_t elapsed_ms;
    int passed;
};
#if defined(__aarch64__)
#if defined(__cplusplus)
static_assert(sizeof(struct laxis_test_result) == 32 &&
    offsetof(struct laxis_test_result, length) == 8 &&
    offsetof(struct laxis_test_result, elapsed_ms) == 16 &&
    offsetof(struct laxis_test_result, passed) == 24, "LAXIS stock Test result ABI");
#else
_Static_assert(sizeof(struct laxis_test_result) == 32 &&
    offsetof(struct laxis_test_result, length) == 8 &&
    offsetof(struct laxis_test_result, elapsed_ms) == 16 &&
    offsetof(struct laxis_test_result, passed) == 24, "LAXIS stock Test result ABI");
#endif
#endif

/* The installer and catalogue indices come from a linked native test
 * image, not from user-provided addresses. Each execution owns its arena.
 * The output must be zero-initialized; dispose it after a successful call.
 * Zero status means a result was received, not necessarily a passing test. */
int64_t laxis_native_test_execute(laxis_test_install install,int64_t bridge_index,
    int64_t entry_index,struct laxis_test_result *result);
void laxis_native_test_result_dispose(struct laxis_test_result *result);
#endif
