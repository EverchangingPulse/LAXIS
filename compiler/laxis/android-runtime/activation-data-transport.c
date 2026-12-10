#include "activation-data.h"
#include "linked-calls.h"

#define INTERNAL __attribute__((visibility("hidden")))

extern int64_t laxis_arena_text(void*,const unsigned char*,int64_t);
extern int64_t laxis_arena_scalar(void*,int64_t,int64_t);
extern int64_t laxis_reader_activate_verified_data(struct laxis_environment*,
    const struct laxis_data_activation_record*,int64_t,struct laxis_activation_failure*);

INTERNAL int64_t laxis_activation_field(const struct laxis_data_activation_record *rows,
        int64_t at,int64_t field) {
    const struct laxis_data_activation_record *r=rows+at;
    switch (field) {
        case 0: return r->op;
        case 1: return r->frame;
        case 2: return (intptr_t)r->name;
        case 3: return r->name_length;
        case 4: return r->word;
        case 5: return (intptr_t)r->operand;
        case 6: return r->operand_length;
        default: return -1;
    }
}
INTERNAL int64_t laxis_activation_scalar(struct laxis_environment *env,int64_t kind,int64_t word) {
    return laxis_arena_scalar(env->arena,kind,word);
}
INTERNAL int64_t laxis_activation_primitive(struct laxis_environment *env,int64_t id) {
    return laxis_linked_primitive_new(env->arena,id);
}
INTERNAL int64_t laxis_activation_text(struct laxis_environment *env,const unsigned char *bytes,int64_t n) {
    return laxis_arena_text(env->arena,bytes,n);
}
INTERNAL int64_t laxis_activation_report(struct laxis_activation_failure *out,int64_t at,int64_t status) {
    if (out) *out=(struct laxis_activation_failure){at,status};
    return status;
}
int64_t laxis_activate_verified_data(struct laxis_environment *env,
        const struct laxis_data_activation_record *records,int64_t count,
        struct laxis_activation_failure *failure) {
    if (failure) *failure=(struct laxis_activation_failure){-1,0};
    return laxis_reader_activate_verified_data(env,records,count,failure);
}
