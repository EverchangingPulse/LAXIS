#pragma once
#include "lisp.hpp"
#include <exception>
#include <limits>
#include <optional>
#include <span>
namespace laxis::native {
struct Frame {
    std::span<lisp::Value> slots;
    std::exception_ptr failure;
    // First failing thunk's requested output slot. Absent until a thunk fails.
    std::optional<unsigned> failure_slot{};
    lisp::Runtime* runtime = nullptr; // Standalone bindings and named self-tail activations only.
};
inline constexpr unsigned self_tail_frame_marker=std::numeric_limits<unsigned>::max();
inline constexpr unsigned self_tail_max_arguments=8;
struct SelfTailFrame : Frame {
    const lisp::Function* owner;
    std::size_t successful_edges=0;
    unsigned edge_site=0;
};
inline constexpr unsigned verified_call_frame_marker=self_tail_frame_marker-1;
inline constexpr unsigned verified_initializer_frame_marker=verified_call_frame_marker-1;
inline constexpr unsigned verified_multicall_frame_marker=verified_initializer_frame_marker-1;
inline constexpr unsigned verified_local_nullary_frame_marker=verified_multicall_frame_marker-1;
inline constexpr unsigned verified_owned_predicate_frame_marker=verified_local_nullary_frame_marker-1;
// The preceding two markers are reserved by iterator execution and construction.
inline constexpr unsigned verified_live_class_frame_marker=verified_owned_predicate_frame_marker-3;
// Live unary promise-style construction uses a MultiCall-derived frame.
inline constexpr unsigned verified_live_nested_class_frame_marker=verified_live_class_frame_marker-2;
inline constexpr unsigned verified_text_map_frame_marker=verified_live_nested_class_frame_marker-2;
inline constexpr unsigned verified_two_site_tail_marker=verified_text_map_frame_marker-1;
struct TwoSiteTailFrame : SelfTailFrame {
    unsigned first,second;
    std::uint64_t history=0;
};
unsigned require_two_site_tail(void*,unsigned) noexcept;
unsigned require_two_site_tail_let(void*,unsigned) noexcept;
unsigned rebind_two_site_tail(void*,unsigned,const unsigned char*,unsigned) noexcept;
struct TextMapFrame final : Frame {
    const lisp::Value* outer;
    const lisp::Value* map;
    const lisp::Value* decode;
    lisp::Environment* diagnostic;
    unsigned arity;
};
struct LiveClassFrame final : Frame {
    const lisp::Value* branch;
    const lisp::Value* object_test;
    const lisp::Value* equality;
    const lisp::Value* class_of;
    const lisp::Value* global;
    lisp::Environment* diagnostic_env;
};
struct CrossCallFrame : SelfTailFrame {
    const lisp::Value* call_site;
    const lisp::Value* self_edge;
    lisp::Environment* diagnostic_env;
    unsigned call_slot;
    unsigned import_rank;
};
struct InitializerCallFrame final : CrossCallFrame {
    const lisp::Value* enclosing_let;
};
struct CallSite {
    unsigned slot;
    unsigned arity;
    // Own the source path, so copied prepared callables never retain pointers
    // into another callable's site vector.
    std::vector<lisp::Value> path;
};
struct MultiCallFrame : CrossCallFrame {
    std::span<const CallSite> calls;
};
struct OwnedPredicateBinding {
    unsigned slot;
    lisp::Value source;
    lisp::Function::Native invoke;
    std::optional<std::pair<unsigned,lisp::Value>> quoted_list;
    std::function<lisp::Value(lisp::Runtime&,lisp::Environment&)> construct_nested;
};
struct OwnedPredicateFrame : MultiCallFrame {
    std::span<const OwnedPredicateBinding> predicates;
};
struct LocalPredicateFrame final : CrossCallFrame {
    std::span<const lisp::Value> predicate_path;
};
// Optional linked-assembly literal activation, used only when the program exports
// laxis_value_literal_v1, laxis_value_literal_words_v1 and laxis_value_literal_flags_v1.
// Construct once per activation, then seed each fresh Frame before calling its entry.
// The assembly object and its Runtime must outlive the activation.
class StandaloneLiteralSite {
    lisp::AdvancedCollectionRef storage_;
public:
    StandaloneLiteralSite(lisp::Runtime&,std::span<const std::int64_t> descriptor,unsigned flags);
    void seed(Frame&) const;
};
}
using laxis_native_parallel_entry_v1=std::int64_t (*)(std::int64_t,std::int64_t) noexcept;
extern "C" unsigned laxis_rt_parallel_arithmetic_v1(void*,unsigned,const char*,unsigned,
                                                     laxis_native_parallel_entry_v1,laxis_native_parallel_entry_v1) noexcept;
extern "C" unsigned laxis_rt_literal_lazy_builder_v1(void*,unsigned,const char*,unsigned,const char*,unsigned) noexcept;
extern "C" unsigned laxis_rt_literal_phase_module_v1(void*,unsigned,const char*,unsigned,const char*,unsigned) noexcept;
unsigned scoped_live_class_test(void*,unsigned,unsigned,unsigned,lisp::Environment&) noexcept;
extern "C" unsigned laxis_rt_live_class_test_v1(void*,unsigned target,unsigned source,unsigned compare) noexcept;
extern "C" unsigned laxis_rt_owned_predicate_v1(void*,unsigned) noexcept;
extern "C" unsigned laxis_rt_guarded_raw_set_slot_v1(void*,unsigned,unsigned,unsigned,unsigned) noexcept;
extern "C" unsigned laxis_rt_guarded_named_codepoints_to_text_v1(void*,unsigned,unsigned) noexcept;
extern "C" unsigned laxis_rt_guarded_text_map_v1(void*,unsigned,unsigned,unsigned) noexcept;
extern "C" unsigned laxis_rt_guarded_named_text_contains_v1(void*,unsigned,unsigned,unsigned) noexcept;
extern "C" unsigned laxis_rt_guarded_named_sorted_set_v1(void*,unsigned,unsigned,unsigned,unsigned) noexcept;
extern "C" unsigned laxis_rt_guarded_named_text_length_v1(void*,unsigned,unsigned) noexcept;
extern "C" unsigned laxis_rt_guarded_named_text_plus_v1(void*,unsigned,unsigned,unsigned) noexcept;
extern "C" unsigned laxis_rt_guarded_pair_accessor_v1(void*,unsigned,unsigned,unsigned) noexcept;
extern "C" unsigned laxis_rt_guarded_named_dictionary_from_pairs_v1(void*,unsigned,unsigned) noexcept;
extern "C" unsigned laxis_rt_guarded_named_dictionary_get_v1(void*,unsigned,unsigned,unsigned,unsigned) noexcept;
extern "C" unsigned laxis_rt_guarded_raw_slot_v1(void*,unsigned,unsigned,unsigned) noexcept;
extern "C" unsigned laxis_rt_map_list_pair_v1(void*,unsigned,unsigned,unsigned) noexcept;
extern "C" unsigned laxis_rt_cons_v1(void*, unsigned, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_car_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_cdr_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_scalar_v1(void*, unsigned, unsigned, std::int64_t) noexcept;
extern "C" unsigned laxis_rt_symbol_v1(void*, unsigned, const char*, unsigned) noexcept;
namespace lisp::native_pair {
Value list_from_slots(std::span<const Value>, std::span<const unsigned char>);
Value append_from_slots(std::span<const Value>, std::span<const unsigned char>);
Value template_from_slots(std::span<const Value>, std::span<const unsigned char>);
}
extern "C" unsigned laxis_rt_list_v1(void*, unsigned, const unsigned char*, unsigned) noexcept;
extern "C" unsigned laxis_rt_is_list_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_is_cons_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_length_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_reverse_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_template_v1(void*, unsigned, const unsigned char*, unsigned) noexcept;
extern "C" unsigned laxis_rt_append_v1(void*, unsigned, const unsigned char*, unsigned) noexcept;
extern "C" unsigned laxis_rt_identity_equal_v1(void*, unsigned, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_to_bigint_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_is_string_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_is_bigint_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_text_v1(void*, unsigned, const char*, unsigned) noexcept;
extern "C" unsigned laxis_rt_is_symbol_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_is_number_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_is_float_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_is_integer_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_truth_v1(const void*, unsigned) noexcept;
extern "C" unsigned laxis_rt_copy_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_is_boolean_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_logical_not_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_is_null_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_numeric_equal_v1(void*, unsigned, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_less_v1(void*, unsigned, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_greater_v1(void*, unsigned, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_divide_v1(void*, unsigned, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_remainder_v1(void*, unsigned, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_add_v1(void*, unsigned, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_subtract_v1(void*, unsigned, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_multiply_v1(void*, unsigned, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_sqrt_v1(void*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_real_pow_v1(void*, unsigned, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_at_constant_v1(void*,unsigned,unsigned,std::int64_t) noexcept;
extern "C" unsigned laxis_rt_guarded_at_constant_v1(void*,unsigned,unsigned,std::int64_t) noexcept;
extern "C" unsigned laxis_rt_guarded_type_symbol_v1(void*, unsigned target, const char*, unsigned length) noexcept;
extern "C" unsigned laxis_rt_require_values_v1(void*, unsigned dependencies) noexcept;
extern "C" unsigned laxis_rt_define_top_level_v1(void*, unsigned, const char*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_lookup_top_level_v1(void*, unsigned, const char*, unsigned) noexcept;
extern "C" unsigned laxis_rt_assign_top_level_v1(void*, unsigned, const char*, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_activate_top_level_v1(void*, unsigned, const char*, unsigned) noexcept;
extern "C" unsigned laxis_rt_call_native_top_level_v1(void*, unsigned, unsigned, unsigned) noexcept;
extern "C" unsigned laxis_rt_require_self_tail_v1(void*, unsigned trace_target) noexcept;
extern "C" unsigned laxis_rt_tail_rebind_v1(void*, unsigned trace_target, const unsigned char*, unsigned count) noexcept;
extern "C" unsigned laxis_rt_raise_literal_error_v1(void*,unsigned target_slot,unsigned source_slot) noexcept;
extern "C" unsigned laxis_rt_capture_verified_multicall_v1(void*,unsigned target,unsigned count) noexcept;
extern "C" unsigned laxis_rt_invoke_verified_multicall_v1(void*,unsigned target,const unsigned char* slots,unsigned count) noexcept;
extern "C" unsigned laxis_rt_capture_verified_args_v1(void*,unsigned target,unsigned count) noexcept;
extern "C" unsigned laxis_rt_invoke_verified_args_v1(void*,unsigned target,const unsigned char* slots,unsigned count) noexcept;
extern "C" unsigned laxis_rt_capture_verified_local_predicate_v1(void*,unsigned target,unsigned source) noexcept;
extern "C" unsigned laxis_rt_invoke_verified_local_predicate_v1(void*,unsigned target,unsigned operand) noexcept;
extern "C" unsigned laxis_rt_invoke_verified_local_nullary_v1(void*,unsigned target,unsigned source) noexcept;
extern "C" unsigned laxis_rt_invoke_verified_v1(void*, unsigned target_slot, unsigned source_slot) noexcept;
