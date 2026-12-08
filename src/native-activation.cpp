#include "native-activation.hpp"
#include "stdlib_bootstrap.hpp"
#include "native-local-assignment.hpp"
#include "native-iterator.hpp"
#include "native-iterator-plan.hpp"
#include "native-pending-plan.hpp"
#include "native-forward-guard.hpp"
#include "native-private-forward-import.hpp"
#include "native-text-join.hpp"
#include "native-lexical-loop.hpp"
#include "native-lexical-control.hpp"
#include "artifact.hpp"
#ifdef LAXIS_PORT_AOT
#include "native-studio-alien-dispatch.hpp"
#endif
#include "wiki_bootstrap.hpp"
#include "managed-frame.hpp"
#include "managed-sink.hpp"
#ifdef LAXIS_PORT_AOT
#include "bytecode_vm.hpp"
#include "port-files.hpp"
#endif
#include "native-pair-trace.hpp"
#include "native-pair-bindings.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <bit>
#include <cstring>
#include <iostream>
#include <sstream>
#include <set>
#if defined(__aarch64__) && defined(__linux__)
#include <sys/mman.h>
#endif

extern "C" unsigned laxis_rt_checked_module_call_v1(void*,unsigned,const char*,unsigned) noexcept;
extern "C" unsigned laxis_rt_saved_phase_v1(void*,unsigned,const char*,unsigned,unsigned) noexcept;
extern "C" unsigned laxis_rt_protected_region_v1(void*,unsigned,unsigned (*)(void*),
                                                  unsigned (*)(void*),bool) noexcept;

using namespace lisp;
namespace {
using laxis::native::PairProgram;
using AddressTable=std::array<std::uintptr_t,static_cast<unsigned>(laxis::native::PairThunk::Count)>;
using Entry=unsigned (*)(laxis::native::Frame*,const AddressTable*) noexcept;
unsigned iterator_factory_make(void*,unsigned,unsigned) noexcept;
Function::Native prepare_iterator_factory(const Function&,const PairProgram&);
unsigned live_class_construct(void*,unsigned,unsigned) noexcept;
unsigned live_nested_class_construct(void*,unsigned,unsigned) noexcept;
unsigned captured_factory_make(void*,unsigned,unsigned) noexcept;
unsigned captured_callback_call(void*,unsigned,unsigned,unsigned) noexcept;
unsigned capture_compose_outer(void*,unsigned,unsigned) noexcept;
Function::Native prepare_captured_call_factory(const Function&,const PairProgram&);
const AddressTable thunks{
    reinterpret_cast<std::uintptr_t>(&laxis_rt_cons_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_car_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_cdr_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_scalar_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_symbol_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_list_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_is_list_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_is_cons_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_length_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_reverse_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_append_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_identity_equal_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_to_bigint_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_is_string_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_is_bigint_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_text_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_is_symbol_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_is_number_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_is_float_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_is_integer_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_truth_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_copy_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_is_boolean_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_logical_not_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_is_null_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_numeric_equal_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_less_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_greater_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_divide_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_remainder_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_add_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_subtract_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_multiply_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_sqrt_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_real_pow_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_at_constant_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_require_self_tail_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_tail_rebind_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_invoke_verified_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_raise_literal_error_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_capture_verified_args_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_invoke_verified_args_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_guarded_at_constant_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_map_list_pair_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_owned_predicate_v1),
    reinterpret_cast<std::uintptr_t>(&iterator_factory_make),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_live_class_test_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_guarded_raw_slot_v1),
    reinterpret_cast<std::uintptr_t>(&live_class_construct),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_guarded_raw_set_slot_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_guarded_named_codepoints_to_text_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_guarded_text_map_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_guarded_named_text_contains_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_guarded_named_sorted_set_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_guarded_named_dictionary_get_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_guarded_named_dictionary_from_pairs_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_guarded_pair_accessor_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_guarded_named_text_plus_v1),
    reinterpret_cast<std::uintptr_t>(&laxis_rt_guarded_named_text_length_v1),
};
const AddressTable captured_factory_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::OwnedIterator)]=
        reinterpret_cast<std::uintptr_t>(&captured_factory_make);
    return table;
}();
const AddressTable captured_callback_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::CaptureVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&capture_compose_outer);
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerified)]=
        reinterpret_cast<std::uintptr_t>(&captured_callback_call);
    return table;
}();
const AddressTable two_site_tail_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::TailGuard)]=
        reinterpret_cast<std::uintptr_t>(&laxis::native::require_two_site_tail);
    table[static_cast<unsigned>(laxis::native::PairThunk::TailRebind)]=
        reinterpret_cast<std::uintptr_t>(&laxis::native::rebind_two_site_tail);
    return table;
}();
const AddressTable two_site_let_thunks=[] {
    auto table=two_site_tail_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::TailGuard)]=
        reinterpret_cast<std::uintptr_t>(&laxis::native::require_two_site_tail_let);
    return table;
}();
unsigned require_nested_tail_let(void* opaque,unsigned target) noexcept {
    const auto offset=laxis::native::tail_let_guard_site-target;
    if (offset>=2) return laxis_rt_require_self_tail_v1(opaque,target);
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (frame.failure_slot!=laxis::native::self_tail_frame_marker || !frame.runtime)
            throw Error("invalid generated nested tail let activation");
        native_pair::require_managed_let_syntax(NativePairTraceAccess::top_level(*frame.runtime));
        return 0;
    } catch (...) {
        frame.failure_slot=static_cast<unsigned>(frame.slots.size())+offset;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable nested_tail_let_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::TailGuard)]=
        reinterpret_cast<std::uintptr_t>(&require_nested_tail_let);
    return table;
}();
const AddressTable multicall_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::CaptureVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&laxis_rt_capture_verified_multicall_v1);
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&laxis_rt_invoke_verified_multicall_v1);
    return table;
}();
unsigned invoke_captured_result(void*,unsigned,unsigned) noexcept;
unsigned read_live_minus_callback(void*,unsigned) noexcept;
const AddressTable dynamic_result_thunks=[] {
    auto table=multicall_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::TailGuard)]=
        reinterpret_cast<std::uintptr_t>(&read_live_minus_callback);
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerified)]=
        reinterpret_cast<std::uintptr_t>(&invoke_captured_result);
    return table;
}();
unsigned construct_semaphore_operand(void*,unsigned,unsigned) noexcept;
const AddressTable semaphore_operand_thunks=[] {
    auto table=multicall_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::TailGuard)]=
        reinterpret_cast<std::uintptr_t>(&construct_semaphore_operand);
    return table;
}();
const AddressTable nested_constructor_thunks=[] {
    auto table=multicall_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::LiveClassConstruct)]=
        reinterpret_cast<std::uintptr_t>(&live_nested_class_construct);
    return table;
}();
const AddressTable local_nullary_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerified)]=
        reinterpret_cast<std::uintptr_t>(&laxis_rt_invoke_verified_local_nullary_v1);
    return table;
}();
const AddressTable local_predicate_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::CaptureVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&laxis_rt_capture_verified_local_predicate_v1);
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerified)]=
        reinterpret_cast<std::uintptr_t>(&laxis_rt_invoke_verified_local_predicate_v1);
    return table;
}();
struct Mapping {
    void* memory=nullptr;
    std::size_t size=0;
#if defined(__aarch64__) && defined(__linux__)
    ~Mapping() { if (memory) munmap(memory,size); }
#endif
    Mapping()=default;
    Mapping(const Mapping&)=delete;
    Mapping& operator=(const Mapping&)=delete;
};
// Iterator closure engine: its callable and frame are private. The caller's
// standard Frame and any other native thunk table stay unchanged.
using enum native_pair::IteratorSlot;
constexpr auto iterator_run_marker=laxis::native::verified_owned_predicate_frame_marker-1;
constexpr auto iterator_factory_marker=iterator_run_marker-1;
static_assert(laxis::native::verified_live_class_frame_marker!=iterator_run_marker &&
              laxis::native::verified_live_class_frame_marker!=iterator_factory_marker);
struct IteratorBodyFrame : laxis::native::Frame {
    Value* cursor;
};
template<class Operation>
unsigned on_iterator_step(void* opaque,unsigned target,Operation operation) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (frame.failure_slot!=iterator_run_marker || !frame.runtime || target>=frame.slots.size())
            throw Error("invalid native iterator frame");
        auto& run=static_cast<IteratorBodyFrame&>(frame);
        frame.slots[target]=operation(run);
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
const Environment& iterator_root(IteratorBodyFrame& run) {
    return NativePairTraceAccess::top_level(*run.runtime);
}
unsigned iterator_test(void* opaque,unsigned target,unsigned source) noexcept {
    return on_iterator_step(opaque,target,[=](auto& run) -> Value {
        if (source!=Cursor || target!=Empty ||
            !native_pair::bindings_match(iterator_root(run),native_pair::mask(native_pair::Primitive::IsNull)))
            throw Error("compiled iterator requires canonical null? binding");
        return std::holds_alternative<Nil>(run.slots[source].data);
    });
}
unsigned iterator_car(void* opaque,unsigned target,unsigned source) noexcept {
    return on_iterator_step(opaque,target,[=](auto& run) {
        native_pair::require_managed_let_syntax(iterator_root(run));
        if (source!=Cursor || target!=Element ||
            !native_pair::bindings_match(iterator_root(run),native_pair::mask(native_pair::Primitive::Car)))
            throw Error("compiled iterator requires canonical car binding");
        return car(run.slots[source]);
    });
}
unsigned iterator_cdr(void* opaque,unsigned target,unsigned source) noexcept {
    return on_iterator_step(opaque,target,[=](auto& run) {
        if (source!=Cursor || target!=Tail ||
            !native_pair::bindings_match(iterator_root(run),native_pair::mask(native_pair::Primitive::Cdr)))
            throw Error("compiled iterator requires canonical cdr binding");
        return cdr(run.slots[source]);
    });
}
unsigned iterator_assign(void* opaque,unsigned target,unsigned source) noexcept {
    return on_iterator_step(opaque,target,[=](auto& run) -> Value {
        if (!run.cursor || source!=Tail || target!=Assign)
            throw Error("invalid native iterator assignment");
        *run.cursor=std::move(run.slots[source]);
        return Unit{};
    });
}
const Value& plain_iterator_local(const Value& value) {
    const auto* function=std::get_if<std::shared_ptr<Function>>(&value.data);
    if (function && *function && (*function)->symbol_macro)
        throw Error("compiled iterator requires a non-transforming captured local");
    return value;
}
unsigned iterator_values(void* opaque,unsigned target,const unsigned char* slots,unsigned count) noexcept {
    return on_iterator_step(opaque,target,[=](auto& run) {
        if (target!=Result || !slots || count!=2 || slots[0]!=Present || slots[1]!=Element ||
            !native_pair::canonical_values(iterator_root(run)))
            throw Error("compiled iterator requires canonical values binding");
        if (std::get<bool>(run.slots[Present].data)) plain_iterator_local(run.slots[Element]);
        return native_pair::list_from_slots(run.slots,std::span(slots,count));
    });
}
const AddressTable iterator_body_thunks=[] {
    auto table=thunks;
    const auto set=[&](auto kind,auto function) {
        table[static_cast<unsigned>(kind)]=reinterpret_cast<std::uintptr_t>(function);
    };
    using laxis::native::PairThunk;
    set(PairThunk::IsNull,&iterator_test);
    set(PairThunk::Car,&iterator_car);
    set(PairThunk::Cdr,&iterator_cdr);
    set(PairThunk::Copy,&iterator_assign);
    set(PairThunk::List,&iterator_values);
    return table;
}();

struct Site { Value form; int parent=-1; bool tail_branch=false; };

std::vector<const Value*> source_call_path(std::span<const Site> sites,unsigned slot) {
    std::vector<const Value*> path;
    bool skip=false;
    for (auto i=static_cast<int>(slot);i>=0;i=sites[i].parent) {
        if (!skip) path.push_back(&sites[i].form);
        skip=sites[i].tail_branch;
    }
    std::reverse(path.begin(),path.end());
    return path;
}


template<bool OwnedPredicate=false>
int map_sites(const Value& form,std::vector<Site>& sites,bool computed_binary_operator=false) {
    if(std::holds_alternative<Symbol>(form.data))return -1;
    if constexpr (OwnedPredicate)
        if (native_pair::literal_owned_native_predicate(form)) {
            const auto index=static_cast<int>(sites.size());
            sites.push_back({form});
            return index;
        }
    std::vector<int> children;
    if (std::holds_alternative<Pair>(form.data)) {
        const auto call=list(form);
        const bool computed=!call.empty() && !std::holds_alternative<Symbol>(call.front().data);
        if (!call.empty() && (computed || symbol(call.front())!="quote"))
            for(std::size_t i=computed?0:1;i<call.size();++i) {
       