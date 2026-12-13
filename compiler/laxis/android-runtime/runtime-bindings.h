#ifndef LAXIS_ANDROID_RUNTIME_BINDINGS_H
#define LAXIS_ANDROID_RUNTIME_BINDINGS_H
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct laxis_scope_frame { int64_t parent, head; };
struct laxis_scope_row { int64_t frame, name, value, previous; };
struct laxis_native_descriptor;
struct laxis_timer_session;
struct laxis_native_trace_frame;
struct laxis_native_handler_group;
enum { LAXIS_STUDIO_LITERAL_SLOTS=512, LAXIS_STUDIO_LINKED_FUNCTIONS=1024 };
struct laxis_studio_literal { const void *site; int64_t value; };
struct laxis_environment {
    void *arena; /* Initialized standalone value arena; dedicated owner. */
    struct laxis_scope_frame *frames;
    struct laxis_scope_row *rows;
    int64_t frame_capacity, row_capacity;
    int64_t frames_used, rows_used, committed_frames, committed_rows, open;
    uint64_t saved_slots, saved_text;
    const struct laxis_native_descriptor *native_entries;
    int64_t native_count;
    struct laxis_timer_session *timer_session;
    int studio_entry_fd_plus_one; /* Borrowed only while the linked entry runs. */
    int studio_dispatch_stage;
    uint64_t studio_workspace_device, studio_workspace_inode;
    /* Owned by the verified linked image for the lifetime of this session. */
    const unsigned char *studio_source_bytes;
    int64_t studio_source_length, studio_source_handle;
    /* Lazy canonical handles for the build-owned Studio helper table. */
    int64_t studio_linked_functions[LAXIS_STUDIO_LINKED_FUNCTIONS];
    int64_t studio_car_function;
    struct laxis_studio_literal studio_literals[LAXIS_STUDIO_LITERAL_SLOTS];
    /* Borrow only handles from this environment's stopped interpreter. */
    int64_t studio_watch_frame, studio_watch_frame_class, studio_watch_macro_class;
    /* Only committed immutable values enter these caches. */
    int64_t boxed_boolean[2], boxed_unit, boxed_small_word[137];
    int64_t studio_primitive_functions[94];
    struct laxis_native_trace_frame *native_trace_frame;
    struct laxis_native_handler_group *native_handler_group;
    int64_t native_gensym_serial;
    /* Private compiled Studio service capability. Zero in stock/borrowed
     * environments; never published as a LAXIS arena value. */
    void *studio_sparse_queue_owner;
};
#if defined(__aarch64__)
#if defined(__cplusplus)
static_assert(offsetof(struct laxis_environment, studio_sparse_queue_owner) == 18480,
              "native sparse owner capability offset");
static_assert(sizeof(struct laxis_environment) == 18488, "native Studio environment span");
static_assert(sizeof(((struct laxis_environment *)0)->studio_primitive_functions) / sizeof(int64_t) == 94, "native Studio primitive owner ABI");
static_assert(offsetof(struct laxis_environment, studio_primitive_functions) == 17704, "native Studio primitive owner ABI");
static_assert(offsetof(struct laxis_environment, studio_car_function) == 8360, "native Studio primitive owner ABI");
static_assert(offsetof(struct laxis_environment, timer_session) == 112, "native Studio primitive owner ABI");
static_assert(offsetof(struct laxis_environment, open) == 72, "native Studio primitive owner ABI");
static_assert(offsetof(struct laxis_environment, studio_entry_fd_plus_one) == 120 &&
              offsetof(struct laxis_environment, studio_source_bytes) == 144 &&
              offsetof(struct laxis_environment, studio_source_length) == 152 &&
              offsetof(struct laxis_environment, studio_watch_frame) == 16560 &&
              offsetof(struct laxis_environment, studio_watch_frame_class) == 16568 &&
              offsetof(struct laxis_environment, studio_watch_macro_class) == 16576,
              "native scoped Studio file owner ABI");
#else
_Static_assert(offsetof(struct laxis_environment, studio_sparse_queue_owner) == 18480,
               "native sparse owner capability offset");
_Static_assert(sizeof(struct laxis_environment) == 18488, "native Studio environment span");
_Static_assert(sizeof(((struct laxis_environment *)0)->studio_primitive_functions) / sizeof(int64_t) == 94, "native Studio primitive owner ABI");
_Static_assert(offsetof(struct laxis_environment, studio_primitive_functions) == 17704, "native Studio primitive owner ABI");
_Static_assert(offsetof(struct laxis_environment, studio_car_function) == 8360, "native Studio primitive owner ABI");
_Static_assert(offsetof(struct laxis_environment, timer_session) == 112, "native Studio primitive owner ABI");
_Static_assert(offsetof(struct laxis_environment, open) == 72, "native Studio primitive owner ABI");
_Static_assert(offsetof(struct laxis_environment, studio_entry_fd_plus_one) == 120 &&
              offsetof(struct laxis_environment, studio_source_bytes) == 144 &&
              offsetof(struct laxis_environment, studio_source_length) == 152 &&
              offsetof(struct laxis_environment, studio_watch_frame) == 16560 &&
              offsetof(struct laxis_environment, studio_watch_frame_class) == 16568 &&
              offsetof(struct laxis_environment, studio_watch_macro_class) == 16576,
              "native scoped Studio file owner ABI");
#endif
#endif

/* Neither table nor arena may alias the environment or each other.
 * No sharing, resetting the value arena, or mutating older slots while
 * this environment owns it. Root is frame 0. */
int64_t laxis_environment_init(struct laxis_environment*, void *arena,
    struct laxis_scope_frame*, int64_t frame_capacity,
    struct laxis_scope_row*, int64_t row_capacity);
int64_t laxis_environment_begin(struct laxis_environment*);
int64_t laxis_environment_commit(struct laxis_environment*);
int64_t laxis_environment_rollback(struct laxis_environment*);
int64_t laxis_environment_new_frame(struct laxis_environment*, int64_t parent);
/* Canonical same-arena symbol handle from exact nonempty name bytes.
 * Requires an open transaction; handles from rolled-back allocations expire. */
int64_t laxis_environment_intern(struct laxis_environment*, const unsigned char *name, int64_t length);
int64_t laxis_environment_define(struct laxis_environment*, int64_t frame,
    int64_t name_handle, int64_t value_handle);
int64_t laxis_environment_lookup(struct laxis_environment*, int64_t frame,
    const unsigned char *name, int64_t length, int64_t preview);
/* Only a committed root row may be updated; value slots stay immutable. */
int64_t laxis_environment_assign_root(struct laxis_environment*,
    const unsigned char *name,int64_t length,int64_t value);

/* Studio worker ABI: publish a stopped, same-arena frame, then clear by
 * passing three zero handles before resume, reset, or teardown. */
int64_t laxis_studio_watch_publish(struct laxis_environment *,
    int64_t frame,int64_t frame_class,int64_t symbol_macro_class);

#ifdef __cplusplus
}
#endif
#endif
