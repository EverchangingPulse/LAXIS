/* Command-line transport for a single build-owned compiled test image. */
#include "native-test-session.h"
#include <inttypes.h>
#include <stdio.h>

extern int64_t laxis_aot_install_native_entries(struct laxis_environment*);
extern const int64_t laxis_aot_test_bridge_index;
extern const int64_t laxis_aot_test_entry_index;

int main(int argc,char **argv) {
    (void)argv;
    if (argc!=1) return 2;
    struct laxis_test_result result={0};
    const int64_t status=laxis_native_test_execute(laxis_aot_install_native_entries,
        laxis_aot_test_bridge_index,laxis_aot_test_entry_index,&result);
    if (status<0) {
        fprintf(stderr,"Native test image failed (status %" PRId64 ")\n",status);
        return 2;
    }
    const int delivered=fwrite(result.text,1,result.length,stdout)==result.length &&
        fputc('\n',stdout)!=EOF && fflush(stdout)==0;
    const int exit_code=delivered ? (result.passed ? 0 : 1) : 2;
    laxis_native_test_result_dispose(&result);
    return exit_code;
}
