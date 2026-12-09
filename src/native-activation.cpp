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
#include "native-studio-memory-report.hpp"
#include "native-studio-memory-report.hpp"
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
                const auto child=[&] {
                    if (computed_binary_operator && i==1 && call.size()==2 && call[i]==Value(Symbol{"-"})) {
                        const auto index=static_cast<int>(sites.size());
                        sites.push_back({call[i]});
                        return index;
                    }
                    return map_sites<OwnedPredicate>(call[i],sites,OwnedPredicate && computed && i==0 && call.size()==3);
                }();
                if (child>=0 && i>=2 && !computed && symbol(call.front())=="if")
                    sites[child].tail_branch=true;
                children.push_back(child);
            }
    }
    const auto index=static_cast<int>(sites.size());
    sites.push_back({form});
    for (auto child:children) if(child>=0)sites[child].parent=index;
    return index;
}

int collect_lexical_sites(const Value& form,std::vector<Site>& values,std::vector<Site>& structural,
                          bool sequence=false) {
    if (std::holds_alternative<Symbol>(form.data)) return -1;
    const auto link=[&](int child,int parent,bool tail) {
        if (child==-1) return;
        auto& site=child>=0 ? values[child] : structural[-child-2];
        site.parent=parent;
        site.tail_branch=tail;
    };
    List call;
    if (std::holds_alternative<Pair>(form.data)) call=list(form);
    if (call.size()==3 && call.front()==Value(Symbol{"let"})) {
        const auto bindings=list(call[1]);
        std::vector<int> initializers;
        initializers.reserve(bindings.size());
        for (const auto& binding:bindings)
            initializers.push_back(collect_lexical_sites(list(binding)[1],values,structural));
        const auto body=collect_lexical_sites(call[2],values,structural,sequence);
        // Negative refs below -1 are metadata-only lexical ancestors. Keeping them separate
        // preserves the exact postorder source addresses of all machine Value slots.
        const auto scope=-2-static_cast<int>(structural.size());
        structural.push_back({form});
        for (const auto initializer:initializers) link(initializer,scope,false);
        link(body,scope,true);
        return scope;
    }
    std::vector<int> children;
    if (!call.empty() && symbol(call.front())!="quote")
        for (std::size_t i=1;i<call.size();++i)
            children.push_back(collect_lexical_sites(call[i],values,structural));
    if (sequence && !children.empty() && call.front()==Value(Symbol{"do"})) {
        const auto scope=-2-static_cast<int>(structural.size());
        structural.push_back({form});
        for (std::size_t i=0;i<children.size();++i) link(children[i],scope,i+1==children.size());
        return scope;
    }
    const auto index=static_cast<int>(values.size());
    values.push_back({form});
    const auto conditional=!call.empty() && symbol(call.front())=="if";
    for (std::size_t i=0;i<children.size();++i) link(children[i],index,conditional && i>=1);
    return index;
}
std::size_t map_lexical_let_sites(const Value& form,std::vector<Site>& sites,bool sequence=false) {
    std::vector<Site> structural;
    collect_lexical_sites(form,sites,structural,sequence);
    const auto first=static_cast<int>(sites.size());
    const auto normalize=[first](Site& site) {
        if (site.parent < -1) site.parent=first-site.parent-2;
    };
    for (auto& site:sites) normalize(site);
    for (auto& site:structural) {
        normalize(site);
        sites.push_back(std::move(site));
    }
    return structural.size();
}

void arity(const List& args,std::size_t n) {
    if(args.size()!=n) throw TypedError(":arity-error","incorrect argument count",
         List{Symbol{"expected"},std::int64_t(n),Symbol{"actual"},std::int64_t(args.size())});
}

std::shared_ptr<void> seal(const PairProgram& program) {
#if defined(__aarch64__) && defined(__linux__)
    auto mapping=std::make_shared<Mapping>();
    mapping->size=program.words.size()*sizeof(std::uint32_t);
    auto* entry=mmap(nullptr,mapping->size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if(entry==MAP_FAILED) throw Error("cannot allocate native code mapping");
    mapping->memory=entry;
    std::memcpy(mapping->memory,program.words.data(),mapping->size);
    auto* begin=static_cast<char*>(mapping->memory);
    __builtin___clear_cache(begin,begin+mapping->size);
    if(mprotect(mapping->memory,mapping->size,PROT_READ|PROT_EXEC)!=0)
        throw Error("cannot seal native code mapping");
    return std::shared_ptr<void>(std::move(mapping),entry);
#else
    (void)program;
    throw Error("requires an ARM64 runtime");
#endif
}

void require_type_of_binding(const Environment& root) {
    if (!native_pair::canonical_type_of(root))
        throw Error("compiled type-of requires canonical type-of binding");
}
void require_named_at_binding(const Environment& root) {
    if (!native_pair::canonical_at(root))
        throw Error("compiled named at requires canonical at binding");
}
std::optional<std::pair<std::string,unsigned>> terminal_import(const Function& fn) {
    if (auto multiple=native_pair::literal_named_native_arguments(fn.debug_name,fn.body.front()))
        return multiple;
    if (auto unary=native_pair::literal_named_native_terminal(fn.debug_name,fn.body.front()))
        return std::pair{std::move(*unary),1u};
    return std::nullopt;
}

// Rank zero denotes an unpublished import closure; verified import-free
// functions are represented separately and have rank zero after authentication.
template<class Invoke> struct ImportedCall {
    Invoke invoke;
    const Function* owner;
    unsigned site, self_site;
    std::uint64_t literals;
    unsigned rank=0;

    Value operator()(Runtime& runtime,Environment& env,const List& arguments) const {
        if (!rank) throw Error("unlinked verified native import");
        return invoke(runtime,env,arguments,owner,site,self_site,literals,rank);
    }
};
template<class Invoke> struct LocalNativeCall {
    Invoke invoke;
    const Function* owner;
    unsigned rank=1; // One dynamic edge, whose live target must be an authenticated leaf.

    Value operator()(Runtime& runtime,Environment& env,const List& arguments) const {
        return invoke(runtime,env,arguments,owner,1);
    }
};
template<class Invoke> struct LocalNativePredicate {
    Invoke invoke;
    const Function* owner;
    laxis::native::CallSite predicate;
    unsigned self_site;
    unsigned rank=1;

    Value operator()(Runtime& runtime,Environment& env,const List& arguments) const {
        return invoke(runtime,env,arguments,owner,predicate.slot,self_site,0,rank,
                      std::span<const laxis::native::CallSite>(&predicate,1));
    }
};
template<class Invoke> struct ImportedTree {
    Invoke invoke;
    const Function* owner;
    std::vector<laxis::native::CallSite> calls;
    unsigned rank=0;

    Value operator()(Runtime& runtime,Environment& env,const List& arguments) const {
        if (!rank) throw Error("unlinked verified native import");
        return invoke(runtime,env,arguments,owner,0,0,0,rank,calls);
    }
};

template<class Invoke> struct ImportedPredicateTree {
    Invoke invoke;
    const Function* owner;
    std::vector<laxis::native::CallSite> calls;
    std::vector<laxis::native::OwnedPredicateBinding> predicates;
    unsigned rank=0;

    Value operator()(Runtime& runtime,Environment& env,const List& arguments) const {
        if (!rank) throw Error("unlinked verified native import");
        return invoke(runtime,env,arguments,owner,0,0,0,rank,calls,predicates);
    }
};

Function::Native prepare_predicate_code(const Function&,const PairProgram&,std::shared_ptr<void>);
std::function<Value(Runtime&,Environment&)> prepare_owned_nested_constructor(
    native_pair::CapturedCallFactorySource,std::shared_ptr<void>);

laxis::native::OwnedPredicateBinding map_owned_predicate(const PairProgram& program,
                                                         const std::vector<Site>& sites,
                                                         const std::shared_ptr<void>& entry,
                                                         const laxis::native::OwnedPredicateSite& predicate,
                                                         unsigned next_offset) {
    if (predicate.slot<program.arity || predicate.slot>=program.slots ||
        !predicate.word_offset || !predicate.word_count || predicate.word_offset>=program.words.size() ||
        next_offset>program.words.size() || next_offset<=predicate.word_offset ||
        predicate.word_count!=next_offset-predicate.word_offset ||
        !native_pair::literal_owned_native_predicate(sites[predicate.slot].form))
        throw Error("invalid generated native predicate metadata");
    std::optional<std::pair<unsigned,Value>> quoted_list;
    if (predicate.quoted_slot) {
        const auto slot=*predicate.quoted_slot;
        if (slot!=predicate.slot+1 || slot>=program.slots ||
            sites[slot].parent!=sites[predicate.slot].parent)
            throw Error("invalid generated native predicate quote slot");
        auto quoted=native_pair::literal_owned_predicate_quote(sites[slot].form);
        if (!quoted) throw Error("invalid generated native predicate quote source");
        quoted_list.emplace(slot,std::move(*quoted));
    }
    const auto& source=sites[predicate.slot].form;
    auto* address=static_cast<std::uint8_t*>(entry.get())+sizeof(std::uint32_t)*predicate.word_offset;
    auto child_entry=std::shared_ptr<void>(entry,address);
    if (auto nested=native_pair::literal_named_captured_call_factory(Nil{},source)) {
        if (predicate.slots!=3 || predicate.result_slot!=2 || predicate.dependencies || quoted_list)
            throw Error("invalid generated nested owned callback metadata");
        return {predicate.slot,source,{},{},
                prepare_owned_nested_constructor(std::move(*nested),std::move(child_entry))};
    }
    const auto lambda=list(source);
    Function shape;
    const auto nullary=native_pair::literal_owned_nullary_action(source);
    if (nullary) {
        const auto parent=sites[predicate.slot].parent;
        const auto promise_operand=program.arity==0 && parent>=0 &&
            [&] {
                const auto call=list(sites[parent].form);
                if (call.size()!=2 || call.front()!=Value(Symbol{"make-promise"}) || call[1]!=source)
                    return false;
                if (parent==static_cast<int>(program.result_slot)) return true;
                if (sites[parent].parent!=static_cast<int>(program.result_slot)) return false;
                const auto outer=list(sites[program.result_slot].form);
                return outer.size()==2 && outer.front()==Value(Symbol{"force"}) &&
                       outer[1]==sites[parent].form;
            }();
        if ((!program.semaphore_operand && !promise_operand) || predicate.slots!=1 ||
            predicate.result_slot || predicate.dependencies || quoted_list)
            throw Error("invalid generated owned nullary action metadata");
    } else shape.params.push_back(symbol(car(lambda[1])));
    shape.body.push_back(lambda[2]);
    PairProgram child;
    child.arity=nullary?0:1;
    child.slots=predicate.slots;
    child.result_slot=predicate.result_slot;
    child.dependencies=predicate.dependencies;
    auto callable=prepare_predicate_code(shape,child,std::move(child_entry));
    return {predicate.slot,source,std::move(callable),std::move(quoted_list),{}};
}

std::vector<native_pair::VerifiedImportSite> tree_imports(const Function& fn) {
    if (!fn.result_type.empty() || !fn.rest_parameter.empty() ||
        std::any_of(fn.types.begin(),fn.types.end(),[](const auto& type){ return !type.empty(); }))
        return {};
    List signature;
    signature.reserve(fn.params.size());
    for (const auto& name:fn.params) signature.emplace_back(Symbol{name});
    return native_pair::literal_named_native_import_tree(fn.debug_name,Value(std::move(signature)),fn.body.front());
}

std::vector<laxis::native::CallSite> map_import_tree(const std::vector<Site>& sites,const PairProgram& program,
                                                   std::span<const native_pair::VerifiedImportSite> descriptors,
                                                   bool single_nested_constructor=false) {
    const auto minimum=program.arity && !single_nested_constructor ? 2u : 1u;
    const auto limit=program.arity ? 4u : 8u;
    if (descriptors.size()<minimum || descriptors.size()>limit)
        throw Error("invalid generated native import tree");
    std::vector<laxis::native::CallSite> calls;
    calls.reserve(descriptors.size());
    for (const auto& descriptor:descriptors) {
        const auto& [slot,name,arity,source]=descriptor;
        if (slot<program.arity || slot>=program.slots || !arity || arity>laxis::native::self_tail_max_arguments ||
            std::any_of(calls.begin(),calls.end(),[slot](const auto& site){ return site.slot==slot; }))
            throw Error("invalid generated native import slot");
        const auto* mapped=std::get_if<Pair>(&sites[slot].form.data);
        const auto* verified=std::get_if<Pair>(&source.data);
        if (!mapped || !verified || *mapped!=*verified ||
            name!=symbol(car(source)) || list(source).size()!=arity+1)
            throw Error("invalid generated native import source");
        std::vector<Value> path;
        bool skip=false;
        for (auto i=static_cast<int>(slot);i>=0;i=sites[i].parent) {
            if (!skip) path.push_back(sites[i].form);
            skip=sites[i].tail_branch;
        }
        std::reverse(path.begin(),path.end());
        calls.push_back({slot,arity,std::move(path)});
    }
    return calls;
}

std::optional<Value> local_predicate(const Function& fn) {
    if (fn.params.size()!=2 || fn.types.size()!=2 || !fn.types[0].empty() || !fn.types[1].empty() ||
        !fn.result_type.empty()) return std::nullopt;
    return native_pair::literal_named_local_predicate_tail(fn.debug_name,
        Value(List{Symbol{fn.params[0]},Symbol{fn.params[1]}}),fn.body.front());
}
constexpr unsigned max_import_rank=4;
constexpr unsigned max_closed_import_rank=max_import_rank+1;

void require_map_list_pair(const Environment& root) {
    if (!native_pair::canonical_map_list_pair(root))
        throw Error("compiled map/list requires canonical map and list bindings");
}
int map_cond_sites(const Value& form,std::vector<Site>& sites) {
    const auto clauses=list(form);
    std::vector<std::pair<int,int>> children;
    children.reserve(clauses.size()-1);
    for (std::size_t i=1;i<clauses.size();++i) {
        const auto clause=list(clauses[i]);
        const auto test=map_sites(clause[0],sites);
        const auto body=map_sites(clause[1],sites);
        children.emplace_back(test,body);
    }
    const auto index=static_cast<int>(sites.size());
    sites.push_back({form});
    for (const auto& [test,body]:children) {
        if (test>=0) sites[test].parent=index;
        if (body>=0) {
            sites[body].parent=index;
            sites[body].tail_branch=true;
        }
    }
    return index;
}
template<bool RequiresTypeOf, bool OwnsQuotedTail=false, bool LexicalLet=false, bool RequiresAt=false,
         bool SelfTail=false, bool VerifiedTerminal=false, bool OwnsBigInt=false, bool VerifiedInitializer=false,
         bool RequiresMapListPair=false, bool VerifiedTree=false, bool VerifiedLocalNullary=false,
         bool VerifiedLocalPredicate=false, bool OwnedPredicate=false, native_pair::ObjectCall RawSlotMode=native_pair::ObjectCall::Identity,
         bool LexicalWrites=false,bool NamedCond=false,bool TwoSiteTail=false,bool NestedOneTail=false,
         class Isolation=std::nullptr_t>
auto prepare_native(const Function& fn,const PairProgram& program,
                    std::span<const native_pair::VerifiedImportSite> descriptors={},
                    std::shared_ptr<void> sealed_entry={},Isolation isolated_owner=nullptr) {
    if(program.arity!=fn.params.size())throw Error("invalid generated arity");
    std::vector<Site> sites(program.arity);
    std::size_t structural_count=0;
    if constexpr (LexicalLet) structural_count=map_lexical_let_sites(fn.body.front(),sites,LexicalWrites);
    else if constexpr (NamedCond) map_cond_sites(fn.body.front(),sites);
    else map_sites<OwnedPredicate>(fn.body.front(),sites);
    if(sites.size()!=program.slots+structural_count || program.result_slot>=program.slots || program.slots>64)
        throw Error("invalid generated metadata");
    if constexpr (NestedOneTail) {
        static_assert(SelfTail && LexicalLet && !TwoSiteTail);
        if (structural_count!=2 || car(sites[program.slots].form)!=Value(Symbol{"let"}) ||
            car(sites[program.slots+1].form)!=Value(Symbol{"let"}))
            throw Error("invalid generated nested tail lexical metadata");
    }
    if constexpr (OwnsQuotedTail) {
        if (sites.size()!=program.arity+2 || program.result_slot!=program.arity+1)
            throw Error("invalid generated quoted tail sites");
    }
    if constexpr (OwnsBigInt) {
        for (auto mask=program.retained_bigint_slots;mask;mask&=mask-1) {
            const auto slot=static_cast<unsigned>(std::countr_zero(mask));
            if (slot<program.arity || slot>=program.slots ||
                !std::holds_alternative<BigInt>(sites[slot].form.data))
                throw Error("invalid generated BigInt literal site");
        }
    }
    unsigned terminal_site=0, self_site=0;
    if constexpr (VerifiedTerminal) {
        const auto terminal=terminal_import(fn);
        if (!terminal) throw Error("missing generated native terminal call");
        for (auto i=program.arity;i<sites.size();++i) {
            const auto& site=sites[i].form;
            if ((!sites[i].tail_branch && sites[i].parent>=0) || !std::holds_alternative<Pair>(site.data))
                continue;
            const auto head=car(site);
            const auto* name=std::get_if<Symbol>(&head.data);
            if (!name || name->lexical_context) continue;
            if (name->name()==terminal->first && list(site).size()==terminal->second+1) {
                if (terminal_site) throw Error("ambiguous generated native terminal call");
                terminal_site=i;
            } else if (SelfTail && name->name()==fn.debug_name) {
                if (self_site) throw Error("ambiguous generated native self call");
                self_site=i;
            }
        }
        if (!terminal_site || (SelfTail && !self_site)) throw Error("missing generated native call sites");
    }
    if constexpr (VerifiedInitializer) {
        const auto import=native_pair::literal_named_native_initializer(fn.debug_name,fn.body.front());
        if (!import) throw Error("missing generated native initializer call");
        for (auto i=program.arity;i<program.slots;++i) {
            const auto& site=sites[i];
            if (site.tail_branch || site.parent<static_cast<int>(program.slots) ||
                !std::holds_alternative<Pair>(site.form.data))
                continue;
            const auto head=car(site.form);
            const auto* name=std::get_if<Symbol>(&head.data);
            if (!name || name->lexical_context || name->name()!=import->first ||
                list(site.form).size()!=import->second+1)
                continue;
            if (terminal_site) throw Error("ambiguous generated native initializer call");
            terminal_site=i;
        }
        if (!terminal_site) throw Error("missing generated native initializer call site");
    }
    if constexpr (VerifiedLocalNullary) {
        if (program.arity!=1 || program.slots!=2 || program.result_slot!=1)
            throw Error("invalid generated local nullary call metadata");
    }
    auto calls=[&] {
        if constexpr (VerifiedTree) return map_import_tree(sites,program,descriptors);
        else return std::monostate{};
    }();
    auto predicate=[&] {
        if constexpr (VerifiedLocalPredicate) {
            auto source=local_predicate(fn);
            if (!source || program.arity!=2) throw Error("missing generated native predicate");
            const auto mapped=std::get<Pair>(source->data);
            unsigned predicate_site=0;
            for (auto i=program.arity;i<program.slots;++i) {
                const auto* candidate=std::get_if<Pair>(&sites[i].form.data);
                if (!candidate) continue;
                if (*candidate==mapped) {
                    if (predicate_site) throw Error("ambiguous generated native predicate");
                    predicate_site=i;
                }
                const auto op=car(sites[i].form);
                if (sites[i].tail_branch && std::holds_alternative<Symbol>(op.data) && symbol(op)==fn.debug_name) {
                    if (self_site) throw Error("ambiguous generated native predicate self call");
                    self_site=i;
                }
            }
            if (!predicate_site || !self_site) throw Error("missing generated native predicate site");
            std::vector<Value> path;
            bool skip=false;
            for (auto i=static_cast<int>(predicate_site);i>=0;i=sites[i].parent) {
                if (!skip) path.push_back(sites[i].form);
                skip=sites[i].tail_branch;
            }
            std::reverse(path.begin(),path.end());
            if (path.size()!=2) throw Error("invalid generated native predicate path");
            return laxis::native::CallSite{predicate_site,1,std::move(path)};
        } else return std::monostate{};
    }();
    const auto tail_sites=[&] {
        std::array<unsigned,2> edges{};
        if constexpr (TwoSiteTail) {
            static_assert(SelfTail && !VerifiedTerminal && !VerifiedInitializer && !VerifiedTree);
            if constexpr (LexicalLet) {
                if (structural_count!=1 || car(sites.back().form)!=Value(Symbol{"let"}))
                    throw Error("invalid generated two-site tail let metadata");
            }
            auto count=0u;
            for (auto i=program.arity;i<program.slots;++i) {
                if (!std::holds_alternative<Pair>(sites[i].form.data) ||
                    car(sites[i].form)!=Value(Symbol{fn.debug_name})) continue;
                if (count==edges.size() || !sites[i].tail_branch)
                    throw Error("invalid generated two-site tail metadata");
                edges[count++]=i;
            }
            if constexpr (LexicalLet)
                if (count==1 && native_pair::literal_named_single_lexical_tail(fn.debug_name,fn.body.front()))
                    edges[count++]=edges[0];
            if (count!=edges.size()) throw Error("missing generated two-site tail edges");
        }
        return edges;
    }();
    auto mapping=sealed_entry ? std::move(sealed_entry) : seal(program);
    auto owned_predicate=[&] {
        if constexpr (OwnedPredicate) {
            std::vector<laxis::native::OwnedPredicateBinding> bindings;
            if (!program.owned_predicate) {
                if (!program.dynamic_result_call) throw Error("missing generated native predicate");
                return bindings;
            }
            const auto& first=*program.owned_predicate;
            const auto& second=program.owned_predicate_sibling;
            bindings.push_back(map_owned_predicate(program,sites,mapping,first,
                second ? second->word_offset : static_cast<unsigned>(program.words.size())));
            if (second) {
                if (second->slot!=first.slot+1 || second->slot>=sites.size() || first.quoted_slot ||
                    second->quoted_slot || sites[first.slot].parent!=sites[second->slot].parent)
                    throw Error("invalid generated native predicate sibling");
                bindings.push_back(map_owned_predicate(program,sites,mapping,*second,
                    static_cast<unsigned>(program.words.size())));
            }
            return bindings;
        }
        else return std::monostate{};
    }();
    auto mapped_entry=[&] {
        if constexpr (std::is_same_v<Isolation,Runtime*>)
            return std::pair{mapping,isolated_owner};
        else return mapping;
    }();
    auto invoke=[mapped_entry=std::move(mapped_entry),sites=std::move(sites),dependencies=program.dependencies,
               result=program.result_slot,required=program.arity,slot_count=program.slots,
               dynamic=program.dynamic_result_call,semaphore=program.semaphore_operand](Runtime& runtime,Environment& current,
                                           const List& arguments,const Function* owner,
                                           unsigned terminal=0,unsigned self=0,std::uint64_t literals=0,unsigned rank=0,
                                           std::span<const laxis::native::CallSite> imports={},
                                           std::span<const laxis::native::OwnedPredicateBinding> owned={})->Value {
        auto* const code_address=[&] {
            if constexpr (std::is_same_v<Isolation,Runtime*>) {
                NativePairTraceAccess::require_isolated_native_leaf(runtime,mapped_entry.second);
                return mapped_entry.first.get();
            } else {
                NativePairTraceAccess::require_native_context(runtime);
                return mapped_entry.get();
            }
        }();
        auto& lexical=NativePairTraceAccess::top_level(runtime);
        if constexpr (RawSlotMode!=native_pair::ObjectCall::Identity) {
            if (!native_pair::canonical_object_call(lexical,RawSlotMode))
                throw Error(RawSlotMode==native_pair::ObjectCall::RawSlot ?
                    "compiled raw-slot requires canonical binding" : "compiled raw-set-slot requires canonical binding");
        }
        if constexpr (RequiresTypeOf) require_type_of_binding(lexical);
        if constexpr (RequiresMapListPair) require_map_list_pair(lexical);
        if constexpr (RequiresAt) require_named_at_binding(lexical);
        if constexpr (NamedCond) native_pair::require_managed_cond_syntax(lexical);
        if constexpr (LexicalLet && !TwoSiteTail && !NestedOneTail) native_pair::require_managed_let_syntax(lexical);
        if constexpr (NestedOneTail)
            native_pair::require_unshadowed_managed_syntax(lexical,"if","compiled nested tail requires unshadowed if syntax");
        if constexpr (LexicalWrites) native_pair::require_managed_do_syntax(lexical);
        if(!native_pair::bindings_match(lexical,dependencies))
            throw Error("compiled pairs require canonical primitive bindings");
        std::vector<Value> slots(slot_count);
        for(std::size_t i=0;i<arguments.size();++i) {
            const auto callable=std::get_if<std::shared_ptr<Function>>(&arguments[i].data);
            if(callable && *callable && (*callable)->symbol_macro)
                throw Error("symbol macro arguments are outside managed native compilation");
            slots[i]=arguments[i];
        }
        if constexpr (OwnedPredicate) {
            // Built-in quote returns this exact source value. The closed
            // caller owns it already; do not copy cons cells at invocation.
            if (!owned.empty() && owned.front().quoted_list) {
                const auto& [slot,value]=*owned.front().quoted_list;
                slots[slot]=value;
            }
        }
        if constexpr (OwnsQuotedTail) {
            // The quote source site owns the original ConsCell for this callable.
            // Copy its shared value, not any cells. Distinct sites remain distinct.
            const auto& quote=*std::get<Pair>(sites[required].form.data);
            slots[required]=std::get<Pair>(quote.tail.data)->head;
        }
        if constexpr (OwnsBigInt) {
            for (;literals;literals&=literals-1) {
                const auto slot=std::countr_zero(literals);
                slots[slot]=sites[slot].form;
            }
        }
        auto frame=[&] {
            if constexpr (VerifiedTerminal)
                return laxis::native::CrossCallFrame{
                    laxis::native::SelfTailFrame{laxis::native::Frame{
                        slots,{},laxis::native::verified_call_frame_marker,&runtime},owner},
                    &sites[terminal].form,SelfTail ? &sites[self].form : nullptr,&current,terminal,rank};
            else if constexpr (VerifiedInitializer)
                return laxis::native::InitializerCallFrame{
                    laxis::native::CrossCallFrame{
                        laxis::native::SelfTailFrame{laxis::native::Frame{
                            slots,{},laxis::native::verified_initializer_frame_marker,&runtime},owner},
                        &sites[terminal].form,nullptr,&current,terminal,rank},
                    &sites[sites[terminal].parent].form};
            else if constexpr (VerifiedLocalPredicate)
                return laxis::native::LocalPredicateFrame{
                    laxis::native::CrossCallFrame{
                        laxis::native::SelfTailFrame{laxis::native::Frame{
                            slots,{},laxis::native::verified_call_frame_marker,&runtime},owner},
                        &sites[terminal].form,&sites[self].form,&current,terminal,rank},imports[0].path};
            else if constexpr (VerifiedLocalNullary)
                return laxis::native::CrossCallFrame{
                    laxis::native::SelfTailFrame{laxis::native::Frame{
                        slots,{},laxis::native::verified_local_nullary_frame_marker,&runtime},owner},
                    &sites[terminal].form,nullptr,&current,terminal,1};
            else if constexpr (OwnedPredicate)
                return laxis::native::OwnedPredicateFrame{
                    laxis::native::MultiCallFrame{
                        laxis::native::CrossCallFrame{
                            laxis::native::SelfTailFrame{laxis::native::Frame{
                                slots,{},laxis::native::verified_owned_predicate_frame_marker,&runtime},owner},
                            dynamic||semaphore ? &sites[result].form : nullptr,
                            dynamic && sites.front().form==Value(Symbol{"-"}) ? &sites.front().form :
                                semaphore ? &sites[1].form : nullptr,
                            &current,result,rank},imports},owned};
            else if constexpr (VerifiedTree)
                return laxis::native::MultiCallFrame{
                    laxis::native::CrossCallFrame{
                        laxis::native::SelfTailFrame{laxis::native::Frame{
                            slots,{},laxis::native::verified_multicall_frame_marker,&runtime},owner},
                        nullptr,nullptr,&current,0,rank},imports};
            else if constexpr (TwoSiteTail)
                return laxis::native::TwoSiteTailFrame{laxis::native::SelfTailFrame{laxis::native::Frame{
                    slots,{},laxis::native::verified_two_site_tail_marker,&runtime},owner,0,LexicalLet ? slot_count : 0},
                    terminal,self};
            else if constexpr (SelfTail)
                return laxis::native::SelfTailFrame{laxis::native::Frame{
                    slots,{},laxis::native::self_tail_frame_marker,&runtime},owner};
            else if constexpr (RawSlotMode!=native_pair::ObjectCall::Identity) return laxis::native::Frame{slots,{}, {},&runtime};
            else if constexpr (LexicalLet) return laxis::native::Frame{slots,{}, {},&runtime};
            else return laxis::native::Frame{slots,{}, {},&runtime};
        }();
        const auto entry=reinterpret_cast<Entry>(code_address);
        const auto* table=TwoSiteTail ? (LexicalLet ? &two_site_let_thunks : &two_site_tail_thunks) :
            NestedOneTail ? &nested_tail_let_thunks :
            VerifiedLocalPredicate ? &local_predicate_thunks :
            VerifiedLocalNullary ? &local_nullary_thunks :
            (OwnedPredicate && dynamic) ? &dynamic_result_thunks :
            (OwnedPredicate && semaphore) ? &semaphore_operand_thunks :
            VerifiedTree ? &multicall_thunks : &thunks;
        const auto code=entry(&frame,table);
        if(frame.failure) {
            // The verified-call thunk owns this cross-function failure and
            // has reconstructed the live caller and callee trace exactly once.
            if constexpr (VerifiedTerminal || VerifiedInitializer || VerifiedLocalNullary || VerifiedLocalPredicate) {
                if (frame.failure_slot==terminal) std::rethrow_exception(frame.failure);
            }
            if constexpr (OwnedPredicate) {
                if ((dynamic && (frame.failure_slot==result || (frame.self_edge && frame.failure_slot==0))) ||
                    (semaphore && frame.failure_slot==1))
                    std::rethrow_exception(frame.failure);
                if (std::any_of(owned.begin(),owned.end(),[&](const auto& child){
                        return frame.failure_slot==child.slot;
                    })) std::rethrow_exception(frame.failure);
            }
            if constexpr (VerifiedTree) {
                if (std::any_of(imports.begin(),imports.end(),[&](const auto& site) {
                        return frame.failure_slot==site.slot;
                    })) std::rethrow_exception(frame.failure);
            }
            if constexpr (TwoSiteTail) {
                NativePairTraceAccess::replay_binary_native_tail(runtime,*owner,
                    sites[frame.first].form,sites[frame.second].form,frame.history,frame.successful_edges);
            } else if constexpr (SelfTail) {
                if (frame.successful_edges)
                    NativePairTraceAccess::repeat_native_tail(runtime,*owner,sites.at(frame.edge_site).form,frame.successful_edges);
            }
            if(!frame.failure_slot || *frame.failure_slot<required || *frame.failure_slot>=sites.size())
                throw Error("missing generated failure site");
            const auto call_path=source_call_path(sites,*frame.failure_slot);
            if(!std::holds_alternative<Pair>(call_path.back()->data))std::rethrow_exception(frame.failure);
            const auto op=symbol(car(*call_path.back()));
            if(op=="quote" || op=="if" || op=="cond")std::rethrow_exception(frame.failure);
            if constexpr ((TwoSiteTail && LexicalLet) || NestedOneTail) {
                if (op=="let") {
                    NativePairTraceAccess::native_failure_expression(runtime,*call_path.back());
                    std::rethrow_exception(frame.failure);
                }
            }
            if ((op=="car" && !native_pair::bindings_match(lexical,native_pair::mask(native_pair::Primitive::Car))) ||
                (op=="cdr" && !native_pair::bindings_match(lexical,native_pair::mask(native_pair::Primitive::Cdr)))) {
                NativePairTraceAccess::native_failure_expression(runtime,*call_path.back());
                std::rethrow_exception(frame.failure);
            }
            if ((op=="dictionary-get" && !native_pair::canonical_dictionary_call(lexical,native_pair::DictionaryCall::Get)) ||
                (op=="dictionary-contains?" && !native_pair::canonical_dictionary_call(lexical,native_pair::DictionaryCall::Contains))) {
                NativePairTraceAccess::native_failure_expression(runtime,*call_path.back());
                std::rethrow_exception(frame.failure);
            }
            if (op=="text-length" && !native_pair::canonical_text_length(lexical)) {
                NativePairTraceAccess::native_failure_expression(runtime,*call_path.back());
                std::rethrow_exception(frame.failure);
            }
            if (op=="apply" && native_pair::named_text_apply_form(*call_path.back())) {
                // Forwarding validation fails before ordinary apply enters its selected function.
                NativePairTraceAccess::native_failure_expression(runtime,*call_path.back());
                std::rethrow_exception(frame.failure);
            }
            if (op=="text+" && !native_pair::canonical_text_plus(lexical)) {
                NativePairTraceAccess::native_failure_expression(runtime,*call_path.back());
                std::rethrow_exception(frame.failure);
            }
            if (op=="dictionary-from-pairs" &&
                !native_pair::canonical_dictionary_call(lexical,native_pair::DictionaryCall::FromPairs)) {
                NativePairTraceAccess::native_failure_expression(runtime,*call_path.back());
                std::rethrow_exception(frame.failure);
            }
            if ((op=="sorted-set-add" && !native_pair::canonical_sorted_set(lexical,native_pair::SortedSetOperation::Add)) ||
                (op=="sorted-set-contains?" && !native_pair::canonical_sorted_set(lexical,native_pair::SortedSetOperation::Contains))) {
                NativePairTraceAccess::native_failure_expression(runtime,*call_path.back());
                std::rethrow_exception(frame.failure);
            }
            if (op=="text-contains?" && !native_pair::canonical_text_search(lexical,native_pair::TextSearch::Contains)) {
                NativePairTraceAccess::native_failure_expression(runtime,*call_path.back());
                std::rethrow_exception(frame.failure);
            }
            if (op=="codepoints->text" && !native_pair::canonical_codepoints_to_text(lexical)) {
                NativePairTraceAccess::native_failure_expression(runtime,*call_path.back());
                std::rethrow_exception(frame.failure);
            }
            if constexpr (SelfTail) {
                if (op==owner->debug_name) {
                    NativePairTraceAccess::native_failure_expression(runtime,*call_path.back());
                    std::rethrow_exception(frame.failure);
                }
            }
            if (op=="at" && !native_pair::canonical_at(lexical)) {
                // A visited guarded at may refuse an incompatible live binding
                // without invoking or constructing a primitive trace for it.
                NativePairTraceAccess::native_failure_expression(runtime,*call_path.back());
                std::rethrow_exception(frame.failure);
            }
            if constexpr (LexicalLet) {
                if ((op=="raw-slot" && !native_pair::canonical_object_call(lexical,native_pair::ObjectCall::RawSlot)) ||
                    (LexicalWrites && op=="raw-set-slot" &&
                        !native_pair::canonical_object_call(lexical,native_pair::ObjectCall::RawSetSlot))) {
                    NativePairTraceAccess::native_failure_expression(runtime,*call_path.back());
                    std::rethrow_exception(frame.failure);
                }
            }
            if (op=="error")
                NativePairTraceAccess::raise_literal_error(runtime,current,call_path,
                    canonical_literal_error(lexical),frame.failure);
            const auto callee=std::get<std::shared_ptr<Function>>(lexical.get(op).data);
            NativePairTraceAccess::raise(runtime,current,call_path,*callee,frame.failure);
        }
        if(code)throw Error("native entry failed");
        return slots[result];
    };
    if constexpr (OwnedPredicate) {
        return ImportedPredicateTree{std::move(invoke),&fn,std::move(calls),std::move(owned_predicate)};
    } else if constexpr (VerifiedTree) {
        return ImportedTree{std::move(invoke),&fn,std::move(calls)};
    } else if constexpr (VerifiedLocalPredicate) {
        return LocalNativePredicate{std::move(invoke),&fn,std::move(predicate),self_site};
    } else if constexpr (VerifiedLocalNullary) {
        return LocalNativeCall{std::move(invoke),&fn};
    } else if constexpr (VerifiedTerminal || VerifiedInitializer) {
        return ImportedCall{std::move(invoke),&fn,terminal_site,self_site,program.retained_bigint_slots};
    } else if constexpr (TwoSiteTail) {
        return [invoke=std::move(invoke),owner=&fn,tail_sites](Runtime& rt,Environment& current,const List& arguments) {
            return invoke(rt,current,arguments,owner,tail_sites[0],tail_sites[1]);
        };
    } else if constexpr (SelfTail) {
        return [invoke=std::move(invoke),owner=&fn](Runtime& rt,Environment& current,const List& arguments) {
            return invoke(rt,current,arguments,owner);
        };
    } else if constexpr (OwnsBigInt) {
        return [invoke=std::move(invoke),literals=program.retained_bigint_slots](
            Runtime& rt,Environment& current,const List& arguments) {
            return invoke(rt,current,arguments,nullptr,0,0,literals);
        };
    } else {
        return [invoke=std::move(invoke)](Runtime& rt,Environment& current,const List& arguments) {
            return invoke(rt,current,arguments,nullptr);
        };
    }
}

Function::Native prepare_predicate_code(const Function& shape,const PairProgram& child,std::shared_ptr<void> entry) {
    return prepare_native<false>(shape,child,{},std::move(entry));
}

struct IteratorCollectorFrame : laxis::native::CrossCallFrame {
    std::span<const Value> callback_path;
};
template<class Operation>
unsigned on_iterator_collect(void* opaque,unsigned target,Operation operation) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (frame.failure_slot!=laxis::native::verified_call_frame_marker ||
            !frame.runtime || target>=frame.slots.size())
            throw Error("invalid native iterator collector frame");
        auto& step=static_cast<IteratorCollectorFrame&>(frame);
        frame.slots[target]=operation(step);
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
void restore_collector_tail(IteratorCollectorFrame& step) {
    if (!step.successful_edges) return;
    NativePairTraceAccess::repeat_native_tail(*step.runtime,*step.owner,*step.self_edge,step.successful_edges);
    step.successful_edges=0;
}
unsigned iterator_collect_call(void* opaque,unsigned target,unsigned source) noexcept {
    return on_iterator_collect(opaque,target,[=](auto& step) -> Value {
        using namespace native_pair;
        if (target!=CollectorValues || source!=CollectorIterator ||
            !step.diagnostic_env || !step.self_edge || step.callback_path.size()!=2)
            throw Error("invalid native iterator collector call site");
        auto& rt=*step.runtime;
        auto& env=*step.diagnostic_env;
        restore_collector_tail(step);
        auto& root=NativePairTraceAccess::top_level(rt);
        try {
            if (NativePairTraceAccess::has_call_transformer(rt,root,step.callback_path.front()))
                throw Error("compiled iterator collector requires unshadowed let-values syntax");
            const auto* binding=std::get_if<std::shared_ptr<Function>>(&step.slots[source].data);
            if (!binding || !*binding) throw TypedError(":type-error","expected function");
            const auto& fn=**binding;
            if (is_verified_pair_callable(fn,root) && !fn.params.empty())
                NativePairTraceAccess::raise_native_callback_arity(rt,env,step.callback_path,fn,0);
            if (!is_verified_nullary_pair_leaf_callable(fn,root))
                throw Error("compiled iterator collector requires verified native nullary leaf");
            return NativePairTraceAccess::invoke_native_multicall(rt,env,step.callback_path,fn,List{});
        } catch (const ConditionError& condition) {
            if (condition.owner()==&rt) throw;
            NativePairTraceAccess::raise_native_multicall(rt,env,step.callback_path,std::current_exception());
        } catch (...) {
            NativePairTraceAccess::raise_native_multicall(rt,env,step.callback_path,std::current_exception());
        }
    });
}
unsigned iterator_collect_bind(void* opaque,unsigned target,unsigned source) noexcept {
    return on_iterator_collect(opaque,target,[=](auto& step) {
        using namespace native_pair;
        if (target!=CollectorHas || source!=CollectorValues)
            throw Error("invalid native iterator collector binding site");
        const auto& value=step.slots[source];
        if (const auto* first=std::get_if<Pair>(&value.data)) {
            if (const auto* second=std::get_if<Pair>(&(*first)->tail.data);
                second && std::holds_alternative<Nil>((*second)->tail.data)) {
                step.slots[CollectorItem]=(*second)->head;
                return plain_iterator_local((*first)->head);
            }
        }
        if (!is_list(value)) throw Error("expected proper list");
        throw Error("multiple value count mismatch");
    });
}
unsigned iterator_collect_cons(void* opaque,unsigned target,unsigned head,unsigned tail) noexcept {
    return on_iterator_collect(opaque,target,[=](auto& step) {
        using namespace native_pair;
        if (target!=CollectorCons || head!=CollectorItem || tail!=CollectorAccumulator ||
            !bindings_match(NativePairTraceAccess::top_level(*step.runtime),mask(Primitive::Cons)))
            throw Error("compiled iterator collector requires canonical cons binding");
        const auto& item=plain_iterator_local(step.slots[head]);
        const auto& rest=plain_iterator_local(step.slots[tail]);
        return cons(item,rest);
    });
}
unsigned iterator_collect_reverse(void* opaque,unsigned target,unsigned source) noexcept {
    return on_iterator_collect(opaque,target,[=](auto& step) {
        using namespace native_pair;
        if (target!=CollectorResult || source!=CollectorAccumulator ||
            !bindings_match(NativePairTraceAccess::top_level(*step.runtime),mask(Primitive::Reverse)))
            throw Error("compiled iterator collector requires canonical reverse binding");
        return list_reverse(plain_iterator_local(step.slots[source]));
    });
}
const AddressTable iterator_collector_thunks=[] {
    auto table=thunks;
    const auto set=[&](auto kind,auto function) {
        table[static_cast<unsigned>(kind)]=reinterpret_cast<std::uintptr_t>(function);
    };
    using laxis::native::PairThunk;
    set(PairThunk::InvokeVerified,&iterator_collect_call);
    set(PairThunk::CaptureVerifiedArgs,&iterator_collect_bind);
    set(PairThunk::Cons,&iterator_collect_cons);
    set(PairThunk::Reverse,&iterator_collect_reverse);
    return table;
}();

std::optional<native_pair::IteratorCollectorSites> collector_sites(const Function& fn) {
    if (fn.params.size()!=2 || fn.params[0]!="it" || fn.params[1]!="acc" ||
        fn.types.size()!=2 || !fn.types[0].empty() || !fn.types[1].empty() ||
        !fn.result_type.empty() || fn.body.size()!=1) return std::nullopt;
    return native_pair::iterator_collector_sites(fn.body.front(),fn.debug_name);
}

struct VerifiedIteratorCollector {
    std::shared_ptr<void> mapping;
    const Function* owner;
    std::array<Value,2> callback_path;
    Value self_edge, cons_site, reverse_site;
    unsigned rank=1;

    Value operator()(Runtime& runtime,Environment& env,const List& arguments) const {
        using namespace native_pair;
        NativePairTraceAccess::require_native_context(runtime);
        if (arguments.size()!=2) throw TypedError(":arity-error","incorrect argument count");
        std::array<Value,CollectorSlots> slots;
        slots[CollectorIterator]=arguments[0];
        slots[CollectorAccumulator]=arguments[1];
        IteratorCollectorFrame frame{
            laxis::native::CrossCallFrame{
                laxis::native::SelfTailFrame{laxis::native::Frame{
                    slots,{},laxis::native::verified_call_frame_marker,&runtime},owner},
                &callback_path.back(),&self_edge,&env,CollectorValues,rank},callback_path};
        const auto entry=reinterpret_cast<Entry>(mapping.get());
        const auto status=entry(&frame,&iterator_collector_thunks);
        if (frame.failure) {
            if (frame.failure_slot==CollectorValues) std::rethrow_exception(frame.failure);
            restore_collector_tail(frame);
            if (frame.failure_slot==CollectorTail || frame.failure_slot==CollectorHas) {
                NativePairTraceAccess::native_failure_expression(runtime,
                    frame.failure_slot==CollectorTail ? self_edge : callback_path.front());
                NativePairTraceAccess::raise_native_terminal(runtime,env,frame.failure);
            }
            const auto& root=NativePairTraceAccess::top_level(runtime);
            if (frame.failure_slot==CollectorCons &&
                bindings_match(root,mask(Primitive::Cons))) {
                const auto fn=std::get<std::shared_ptr<Function>>(root.get("cons").data);
                const std::array path{&self_edge,&cons_site};
                NativePairTraceAccess::raise(runtime,env,path,*fn,frame.failure);
            }
            if (frame.failure_slot==CollectorResult &&
                bindings_match(root,mask(Primitive::Reverse))) {
                const auto fn=std::get<std::shared_ptr<Function>>(root.get("reverse").data);
                const std::array path{&reverse_site};
                NativePairTraceAccess::raise(runtime,env,path,*fn,frame.failure);
            }
            std::rethrow_exception(frame.failure);
        }
        if (status) throw Error("native iterator collector entry failed");
        return std::move(slots[CollectorResult]);
    }
};

enum NestedConstructorSlot : unsigned { NestedArgument, NestedInitializer, NestedNew, NestedSlots };
struct NestedConstructorFrame final : laxis::native::MultiCallFrame {
    const Value* class_name;
    const Value* construction;
    std::shared_ptr<Function> allocator{};
    Value type{};
};
struct VerifiedNestedConstructor {
    const Function* owner;
    std::shared_ptr<void> mapping;
    std::vector<laxis::native::CallSite> calls;
    Value construction,class_name;
    unsigned rank=0;

    Value operator()(Runtime& rt,Environment& env,const List& arguments) const {
        NativePairTraceAccess::require_native_context(rt);
        if (!rank) throw Error("unlinked verified native class constructor");
        arity(arguments,1);
        if (const auto* fn=std::get_if<std::shared_ptr<Function>>(&arguments.front().data);
            fn && *fn && (*fn)->symbol_macro)
            throw Error("symbol macro arguments are outside managed native compilation");
        std::array<Value,NestedSlots> slots;
        slots[NestedArgument]=arguments.front();
        NestedConstructorFrame frame{
            laxis::native::MultiCallFrame{
                laxis::native::CrossCallFrame{
                    laxis::native::SelfTailFrame{laxis::native::Frame{
                        slots,{},laxis::native::verified_live_nested_class_frame_marker,&rt},owner},
                    nullptr,nullptr,&env,0,rank},calls},
            &class_name,&construction};
        const auto entry=reinterpret_cast<Entry>(mapping.get());
        const auto code=entry(&frame,&nested_constructor_thunks);
        if (frame.failure) std::rethrow_exception(frame.failure);
        if (code) throw Error("native nested class constructor entry failed");
        return std::move(slots[NestedNew]);
    }
};
bool named_nested_class_constructor(const Function& fn) {
    return fn.params.size()==1 && fn.types.size()==1 && fn.types.front().empty() && fn.result_type.empty() &&
           native_pair::literal_named_nested_class_constructor(fn.debug_name,fn.params.front(),fn.body.front());
}
auto prepare_nested_class_constructor(const Function& fn,const PairProgram& program) {
    if (program.arity!=1 || program.slots!=NestedSlots || program.result_slot!=NestedNew || program.dependencies)
        throw Error("invalid generated nested class constructor metadata");
    const auto& body=fn.body.front();
    const auto outer=list(body);
    std::vector<Site> sites(1);
    map_sites(body,sites);
    auto imports=tree_imports(fn);
    if (sites.size()!=NestedSlots || imports.size()!=1 ||
        imports.front().slot!=NestedInitializer || imports.front().arity!=1)
        throw Error("invalid generated nested class constructor source");
    return VerifiedNestedConstructor{&fn,seal(program),map_import_tree(sites,program,imports,true),body,outer[1]};
}

struct VerifiedRawThunkCall {
    std::shared_ptr<void> entry;
    const Function* owner;
    std::array<Value,2> source_path;
    unsigned rank=1;

    Value operator()(Runtime& runtime,Environment& env,const List& arguments) const {
        NativePairTraceAccess::require_native_context(runtime);
        if (arguments.size()!=1) throw Error("invalid generated raw thunk call arity");
        std::array<Value,4> slots;
        slots[0]=arguments.front();
        const auto* symbol_macro=std::get_if<std::shared_ptr<Function>>(&slots[0].data);
        if (symbol_macro && *symbol_macro && (*symbol_macro)->symbol_macro)
            throw Error("symbol macro arguments are outside managed native compilation");
        laxis::native::CrossCallFrame frame{
            laxis::native::SelfTailFrame{laxis::native::Frame{
                slots,{},laxis::native::verified_local_nullary_frame_marker,&runtime},owner},
            &source_path[0],nullptr,&env,3,rank};
        const auto status=reinterpret_cast<Entry>(entry.get())(&frame,&local_nullary_thunks);
        if (frame.failure) {
            if (frame.failure_slot==2) {
                auto& root=NativePairTraceAccess::top_level(runtime);
                if (!native_pair::canonical_object_call(root,native_pair::ObjectCall::RawSlot))
                    NativePairTraceAccess::raise_native_multicall(runtime,env,source_path,frame.failure);
                const auto fn=std::get<std::shared_ptr<Function>>(root.get("raw-slot").data);
                const std::array<const Value*,2> path{&source_path[0],&source_path[1]};
                NativePairTraceAccess::raise(runtime,env,path,*fn,frame.failure);
            }
            // The shared local-nullary ABI already restored the callback
            // source and native condition; do not attach a second trace.
            std::rethrow_exception(frame.failure);
        }
        if (status) throw Error("native raw thunk call entry failed");
        return std::move(slots[3]);
    }
};
std::optional<Value> raw_thunk_read(const Function& fn) {
    if (fn.params.size()!=1 || fn.types.size()!=1 || !fn.types.front().empty() ||
        !fn.result_type.empty() || fn.body.size()!=1)
        return std::nullopt;
    return native_pair::literal_named_raw_thunk_call(fn.body.front(),fn.params.front());
}

bool named_scoped_callback_finally(const Function& fn) {
    if (fn.params.size()!=2 || fn.types.size()!=2 || !fn.types[0].empty() ||
        !fn.types[1].empty() || !fn.result_type.empty())
        return false;
    return native_pair::literal_scoped_callback_finally(
        Value(List{Symbol{fn.params[0]},Symbol{fn.params[1]}}),fn.body.front());
}

constexpr unsigned protected_callback_marker=std::numeric_limits<unsigned>::max()-32;
enum ProtectedCallbackSlot : unsigned { ProtectedAction, ProtectedCleanup, ProtectedResult, ProtectedSlots };
struct ProtectedCallbackFrame : laxis::native::Frame {
    std::span<const Value> action_path, cleanup_path;
    Environment* diagnostic;
};

template<bool Cleanup>
unsigned run_protected_callback(void* opaque) {
    auto& frame=*static_cast<ProtectedCallbackFrame*>(opaque);
    auto& rt=*frame.runtime;
    auto& root=NativePairTraceAccess::top_level(rt);
    const auto path=Cleanup ? frame.cleanup_path : frame.action_path;
    const auto& argument=frame.slots[Cleanup ? ProtectedCleanup : ProtectedAction];
    const auto* callback=std::get_if<std::shared_ptr<Function>>(&argument.data);
    try {
        if (!callback || !*callback || !is_verified_nullary_pair_leaf_callable(**callback,root))
            throw Error("compiled try/finally requires an actual verified native nullary callback");
    } catch (...) {
        NativePairTraceAccess::raise_native_multicall(rt,*frame.diagnostic,path,std::current_exception());
    }
    auto value=NativePairTraceAccess::invoke_native_multicall(rt,*frame.diagnostic,path,**callback,{});
    if constexpr (!Cleanup)
        frame.slots[ProtectedResult]=std::move(value);
    return 0;
}

unsigned invoke_protected_callback(void* opaque,unsigned target) noexcept {
    auto& base=*static_cast<laxis::native::Frame*>(opaque);
    try {
        if (base.failure_slot!=protected_callback_marker || base.slots.size()!=ProtectedSlots ||
            target!=ProtectedResult || !base.runtime)
            throw Error("invalid generated native try/finally region");
        auto& frame=static_cast<ProtectedCallbackFrame&>(base);
        auto& root=NativePairTraceAccess::top_level(*base.runtime);
        if (!frame.diagnostic || frame.action_path.size()!=2 || frame.cleanup_path.size()!=2)
            throw Error("invalid generated native try/finally source");
        if (NativePairTraceAccess::has_call_transformer(*base.runtime,root,frame.action_path.front()))
            throw Error("compiled try/finally requires unshadowed try syntax");
        return laxis_rt_protected_region_v1(opaque,target,
            &run_protected_callback<false>,&run_protected_callback<true>,true);
    } catch (...) {
        base.failure_slot=target;
        base.failure=std::current_exception();
        return 1;
    }
}

const AddressTable scoped_callback_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerified)]=
        reinterpret_cast<std::uintptr_t>(&invoke_protected_callback);
    return table;
}();

struct VerifiedScopedFinally {
    std::shared_ptr<void> mapping;
    const Function* owner;
    std::array<Value,2> action_path, cleanup_path;
    unsigned rank=1;

    Value operator()(Runtime& rt,Environment& env,const List& arguments) const {
        NativePairTraceAccess::require_native_context(rt);
        arity(arguments,2);
        std::array<Value,ProtectedSlots> slots;
        slots[ProtectedAction]=arguments[0];
        slots[ProtectedCleanup]=arguments[1];
        ProtectedCallbackFrame frame{
            laxis::native::Frame{slots,{},protected_callback_marker,&rt},
            action_path,cleanup_path,&env};
        const auto entry=reinterpret_cast<Entry>(mapping.get());
        const auto code=entry(&frame,&scoped_callback_thunks);
        if (frame.failure) std::rethrow_exception(frame.failure);
        if (code) throw Error("native try/finally entry failed");
        return std::move(slots[ProtectedResult]);
    }
};

VerifiedScopedFinally prepare_scoped_callback_finally(const Function& fn,const PairProgram& program) {
    if (program.arity!=2 || program.slots!=ProtectedSlots || program.result_slot!=ProtectedResult ||
        program.dependencies)
        throw Error("invalid generated native try/finally metadata");
    const auto& source=fn.body.front();
    const auto form=list(source);
    return {seal(program),&fn,{source,form[1]},{source,list(form[2])[1]}};
}

bool named_shared_callback_finally(const Function& fn) {
    if ((fn.params.size()!=2 && fn.params.size()!=3) || fn.types.size()!=fn.params.size() ||
        !fn.result_type.empty() ||
        std::any_of(fn.types.begin(),fn.types.end(),[](const auto& type){ return !type.empty(); }))
        return false;
    List signature;
    for (const auto& param:fn.params) signature.emplace_back(Symbol{param});
    return native_pair::literal_shared_callback_finally(Value(std::move(signature)),fn.body.front());
}

constexpr unsigned shared_finally_marker=protected_callback_marker-1;
struct SharedFinallyFrame final : laxis::native::Frame {
    Entry body, cleanup;
    std::span<const Value> body_path, cleanup_path;
    Environment* diagnostic;
    const native_pair::SharedRawFinally* raw_cleanup;
};

bool symbol_transformer(const Value& value) {
    const auto* fn=std::get_if<std::shared_ptr<Function>>(&value.data);
    return fn && *fn && (*fn)->symbol_macro && ((*fn)->macro || (*fn)->operative);
}

unsigned invoke_shared_finally_section(void* opaque,unsigned target,unsigned source) noexcept {
    using namespace native_pair;
    auto& frame=*static_cast<SharedFinallyFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        const auto body=target==FinallyResult && source==FinallyAction;
        if (!body && !(target==FinallyIgnored && source==FinallyCleanup))
            throw Error("invalid generated shared finally callback slot");
        auto& rt=*frame.runtime;
        auto& root=NativePairTraceAccess::top_level(rt);
        auto path=body ? frame.body_path : frame.cleanup_path;
        const auto& argument=frame.slots[FinallyLocal];
        if (symbol_transformer(argument)) {
            try { throw Error("compiled shared finally requires ordinary lexical state"); }
            catch (...) {
                NativePairTraceAccess::raise_native_multicall(rt,*frame.diagnostic,path.first(path.size()-1),
                                                              std::current_exception());
            }
        }
        const auto* callback=std::get_if<std::shared_ptr<Function>>(&frame.slots[source].data);
        if (!callback || !*callback || !is_verified_untyped_pair_rank_below(**callback,root,1,1)) {
            try { throw Error("compiled shared finally requires an actual verified native unary callback"); }
            catch (...) { NativePairTraceAccess::raise_native_multicall(rt,*frame.diagnostic,path,std::current_exception()); }
        }
        frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(rt,*frame.diagnostic,path,**callback,{argument});
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}

const AddressTable shared_finally_section_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerified)]=
        reinterpret_cast<std::uintptr_t>(&invoke_shared_finally_section);
    return table;
}();

unsigned run_shared_raw_finally(SharedFinallyFrame& frame) {
    using namespace native_pair;
    auto& rt=*frame.runtime;
    auto& root=NativePairTraceAccess::top_level(rt);
    const auto& cleanup=*frame.raw_cleanup;
    try {
        // The equality operator is resolved before the raw read operands.
        if (!canonical_object_call(root,ObjectCall::Identity))
            throw Error("compiled shared finally requires canonical eq? binding");
        if (symbol_transformer(frame.slots[FinallyLocal]))
            throw Error("compiled shared finally requires ordinary lexical state");
    } catch (...) {
        std::vector<Value> path(frame.cleanup_path.begin(),frame.cleanup_path.end());
        path.insert(path.end(),{cleanup.branch,cleanup.equality});
        NativePairTraceAccess::raise_native_multicall(rt,*frame.diagnostic,path,std::current_exception());
    }
    const auto status=frame.cleanup(&frame,&shared_finally_section_thunks);
    if (!frame.failure) return status;
    const auto read=frame.failure_slot==FinallyRawRead;
    if (!read && frame.failure_slot!=FinallyRawWrite)
        std::rethrow_exception(frame.failure);
    std::vector<Value> path(frame.cleanup_path.begin(),frame.cleanup_path.end());
    if (read) path.insert(path.end(),{cleanup.branch,cleanup.equality,cleanup.read});
    else path.push_back(cleanup.write); // Tail-selected arm replaces the if expression.
    const auto operation=read ? ObjectCall::RawSlot : ObjectCall::RawSetSlot;
    if (!canonical_object_call(root,operation))
        NativePairTraceAccess::raise_native_multicall(rt,*frame.diagnostic,path,frame.failure);
    const auto primitive=std::get<std::shared_ptr<Function>>(root.get(object_call_name(operation)).data);
    std::vector<const Value*> frames;
    frames.reserve(path.size());
    for (const auto& source:path) frames.push_back(&source);
    NativePairTraceAccess::raise(rt,*frame.diagnostic,frames,*primitive,frame.failure);
}

template<bool Cleanup>
unsigned run_shared_finally_section(void* opaque) {
    auto& frame=*static_cast<SharedFinallyFrame*>(opaque);
    if constexpr (Cleanup)
        if (frame.raw_cleanup) return run_shared_raw_finally(frame);
    const auto section=Cleanup ? frame.cleanup : frame.body;
    // The existing protected coordinator crosses a C++ call boundary: pass
    // both ABI arguments explicitly and never rely on preserved scratch state.
    return section(&frame,&shared_finally_section_thunks);
}

unsigned invoke_shared_finally(void* opaque,unsigned target) noexcept {
    auto& base=*static_cast<laxis::native::Frame*>(opaque);
    try {
        if (base.failure_slot!=shared_finally_marker || !base.runtime ||
            target!=native_pair::FinallyResult)
            throw Error("invalid generated shared finally region");
        auto& frame=static_cast<SharedFinallyFrame&>(base);
        const auto slots=frame.raw_cleanup ? unsigned(native_pair::FinallyRawSlots) : unsigned(native_pair::FinallySlots);
        if (base.slots.size()!=slots)
            throw Error("invalid generated shared finally slots");
        return laxis_rt_protected_region_v1(opaque,target,
            &run_shared_finally_section<false>,&run_shared_finally_section<true>,true);
    } catch (...) {
        base.failure_slot=target;
        base.failure=std::current_exception();
        return 1;
    }
}

const AddressTable shared_finally_root_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerified)]=
        reinterpret_cast<std::uintptr_t>(&invoke_shared_finally);
    return table;
}();

struct VerifiedSharedFinally {
    std::shared_ptr<void> mapping;
    const Function* owner;
    std::vector<Value> body_path, cleanup_path;
    unsigned body_offset, cleanup_offset, result;
    std::optional<native_pair::SharedRawFinally> raw_cleanup;
    unsigned rank=1;

    Value operator()(Runtime& rt,Environment& env,const List& arguments) const {
        using namespace native_pair;
        NativePairTraceAccess::require_native_context(rt);
        arity(arguments,raw_cleanup ? 2 : 3);
        auto& root=NativePairTraceAccess::top_level(rt);
        native_pair::require_managed_let_syntax(root);
        if (NativePairTraceAccess::has_call_transformer(rt,root,body_path[body_path.size()-3]))
            throw Error("compiled shared finally requires unshadowed try syntax");
        if (symbol_transformer(arguments[0]))
            throw Error("compiled shared finally requires ordinary lexical state");
        const auto run=[&](std::span<Value> slots)->Value {
            slots[FinallyLocal]=arguments[0];
            slots[FinallyAction]=arguments[1];
            if (raw_cleanup) {
                slots[FinallyRawKey]=raw_cleanup->key;
                slots[FinallyRawMatch]=raw_cleanup->match;
                slots[FinallyRawReplacement]=raw_cleanup->replacement;
            } else slots[FinallyCleanup]=arguments[2];
            const auto words=static_cast<std::uint32_t*>(mapping.get());
            SharedFinallyFrame frame{
                laxis::native::Frame{slots,{},shared_finally_marker,&rt},
                reinterpret_cast<Entry>(words+body_offset),reinterpret_cast<Entry>(words+cleanup_offset),
                body_path,cleanup_path,&env,raw_cleanup ? &*raw_cleanup : nullptr};
            const auto entry=reinterpret_cast<Entry>(mapping.get());
            const auto code=entry(&frame,&shared_finally_root_thunks);
            if (frame.failure) std::rethrow_exception(frame.failure);
            if (code) throw Error("shared native try/finally entry failed");
            return std::move(slots[result]);
        };
        if (raw_cleanup) {
            std::array<Value,FinallyRawSlots> slots;
            return run(slots);
        }
        std::array<Value,FinallySlots> slots;
        return run(slots);
    }
};

VerifiedSharedFinally prepare_shared_callback_finally(const Function& fn,const PairProgram& program) {
    using namespace native_pair;
    const auto lexical=list(fn.body.front());
    const auto region=list(lexical[2]);
    const auto cleanup=list(region[2])[1];
    const auto return_local=lexical.size()==4;
    const auto raw=fn.params.size()==2;
    auto raw_cleanup=raw ? shared_raw_finally(cleanup,car(car(lexical[1]))) : std::nullopt;
    const auto slots=raw ? unsigned(FinallyRawSlots) : unsigned(FinallySlots);
    if ((raw && !raw_cleanup) || program.arity!=fn.params.size() || program.slots!=slots || program.dependencies ||
        program.result_slot!=(return_local ? FinallyLocal : FinallyResult) || !program.shared_finally ||
        !program.shared_finally->body_offset || program.shared_finally->body_offset>=program.shared_finally->cleanup_offset ||
        program.shared_finally->cleanup_offset>=program.words.size())
        throw Error("invalid generated shared finally sections");
    auto path=[&](const Value& assignment) {
        std::vector<Value> result;
        if (return_local) result.push_back(fn.body.front());
        result.insert(result.end(),{lexical[2],assignment,list(assignment)[2]});
        return result;
    };
    std::vector<Value> cleanup_path;
    if (raw) {
        if (return_local) cleanup_path.push_back(fn.body.front());
        cleanup_path.push_back(lexical[2]);
    } else cleanup_path=path(cleanup);
    return {seal(program),&fn,path(region[1]),std::move(cleanup_path),program.shared_finally->body_offset,
            program.shared_finally->cleanup_offset,program.result_slot,std::move(raw_cleanup)};
}

unsigned construct_semaphore_operand(void* opaque,unsigned target,unsigned capacity) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (frame.failure_slot!=laxis::native::verified_owned_predicate_frame_marker ||
            !frame.runtime || target!=1 || capacity!=0 || frame.slots.size()!=5)
            throw Error("invalid generated semaphore operand site");
        auto& scope=static_cast<laxis::native::OwnedPredicateFrame&>(frame);
        if (!scope.diagnostic_env || !scope.call_site || !scope.self_edge)
            throw Error("missing generated semaphore source");
        auto& runtime=*frame.runtime;
        auto& root=NativePairTraceAccess::top_level(runtime);
        const std::array path{*scope.call_site,*scope.self_edge};
        const Function* constructor;
        try {
            if (!native_pair::canonical_fresh_sync_call(root,native_pair::FreshSyncCall::SemaphoreMake))
                throw Error("compiled semaphore operand requires canonical semaphore constructor");
            constructor=std::get<std::shared_ptr<Function>>(root.get("semaphore").data).get();
        } catch (...) {
            NativePairTraceAccess::raise_native_multicall(runtime,*scope.diagnostic_env,path,std::current_exception());
        }
        scope.slots[target]=NativePairTraceAccess::invoke_native_multicall(
            runtime,*scope.diagnostic_env,path,*constructor,List{scope.slots[capacity]});
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
constexpr auto semaphore_scope_marker=shared_finally_marker-20;
struct SemaphoreScopeSites {
    Value branch,acquire,region,action,release,timeout;
};
struct SemaphoreScopeFrame final : laxis::native::Frame {
    const SemaphoreScopeSites* sites;
    Environment* diagnostic;
};
Value call_semaphore_operation(SemaphoreScopeFrame& scope,native_pair::FreshSyncCall operation,
                              std::span<const Value> path,const List& arguments) {
    auto& rt=*scope.runtime;
    auto& root=NativePairTraceAccess::top_level(rt);
    const Function* target;
    try {
        if (!native_pair::canonical_fresh_sync_call(root,operation))
            throw Error("compiled semaphore scope requires canonical semaphore bindings");
        target=std::get<std::shared_ptr<Function>>(root.get(symbol(car(path.back()))).data).get();
    } catch (...) {
        NativePairTraceAccess::raise_native_multicall(rt,*scope.diagnostic,path,std::current_exception());
    }
    return NativePairTraceAccess::invoke_native_multicall(rt,*scope.diagnostic,path,*target,arguments);
}
template<class Action>
unsigned on_semaphore_scope(void* opaque,unsigned target,Action action) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (frame.failure_slot!=semaphore_scope_marker || !frame.runtime ||
            frame.slots.size()!=native_pair::SemaphoreSlots || target!=native_pair::SemaphoreResult)
            throw Error("invalid generated semaphore scope");
        auto& scope=static_cast<SemaphoreScopeFrame&>(frame);
        return action(scope);
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
unsigned acquire_semaphore_scope(void* opaque,unsigned target) noexcept {
    using namespace native_pair;
    return on_semaphore_scope(opaque,target,[=](auto& scope) {
        const std::array path{scope.sites->branch,scope.sites->acquire};
        scope.slots[target]=call_semaphore_operation(scope,FreshSyncCall::SemaphoreAcquire,path,
            List{scope.slots[SemaphoreInput],scope.slots[SemaphoreTimeout]});
        return 0u;
    });
}
unsigned run_semaphore_scope_body(void* opaque) {
    using namespace native_pair;
    auto& scope=*static_cast<SemaphoreScopeFrame*>(opaque);
    auto& rt=*scope.runtime;
    auto& root=NativePairTraceAccess::top_level(rt);
    const std::array path{scope.sites->region,scope.sites->action};
    const Function* fn;
    try {
        const auto* callback=std::get_if<std::shared_ptr<Function>>(&scope.slots[SemaphoreAction].data);
        if (!callback || !*callback) throw TypedError(":type-error","expected function");
        if (!is_verified_nullary_pair_leaf_callable(**callback,root))
            throw Error("compiled semaphore scope requires a verified native nullary action");
        fn=callback->get();
    } catch (...) {
        NativePairTraceAccess::raise_native_multicall(rt,*scope.diagnostic,path,std::current_exception());
    }
    scope.slots[SemaphoreResult]=NativePairTraceAccess::invoke_native_multicall(rt,*scope.diagnostic,path,*fn,{});
    return 0;
}
unsigned release_semaphore_scope(void* opaque) {
    using namespace native_pair;
    auto& scope=*static_cast<SemaphoreScopeFrame*>(opaque);
    const std::array path{scope.sites->release};
    call_semaphore_operation(scope,FreshSyncCall::SemaphoreRelease,path,List{scope.slots[SemaphoreInput]});
    return 0;
}
unsigned invoke_semaphore_scope(void* opaque,unsigned target) noexcept {
    return on_semaphore_scope(opaque,target,[=](auto& scope) {
        auto& rt=*scope.runtime;
        auto& root=NativePairTraceAccess::top_level(rt);
        if (NativePairTraceAccess::has_call_transformer(rt,root,scope.sites->region))
            throw Error("compiled semaphore scope requires unshadowed try syntax");
        return laxis_rt_protected_region_v1(opaque,target,&run_semaphore_scope_body,&release_semaphore_scope,true);
    });
}
unsigned timeout_semaphore_scope(void* opaque,unsigned target) noexcept {
    return on_semaphore_scope(opaque,target,[=](auto& scope) -> unsigned {
        auto& rt=*scope.runtime;
        auto& root=NativePairTraceAccess::top_level(rt);
        const auto condition=canonical_literal_error(root);
        const std::array path{scope.sites->timeout};
        try {
            if (!condition) throw Error("compiled semaphore scope requires canonical error binding");
            throw DeferredLiteralError{list(scope.sites->timeout)[1]};
        } catch (...) {
            const std::array<const Value*,1> trace{&path[0]};
            NativePairTraceAccess::raise_literal_error(rt,*scope.diagnostic,trace,condition,std::current_exception());
        }
    });
}
const AddressTable semaphore_scope_thunks=[] {
    using laxis::native::PairThunk;
    auto table=thunks;
    table[static_cast<unsigned>(PairThunk::TailGuard)]=reinterpret_cast<std::uintptr_t>(&acquire_semaphore_scope);
    table[static_cast<unsigned>(PairThunk::InvokeVerified)]=reinterpret_cast<std::uintptr_t>(&invoke_semaphore_scope);
    table[static_cast<unsigned>(PairThunk::RaiseLiteralError)]=reinterpret_cast<std::uintptr_t>(&timeout_semaphore_scope);
    return table;
}();
struct VerifiedSemaphoreScope {
    std::shared_ptr<void> mapping;
    const Function* owner;
    SemaphoreScopeSites sites;

    Value operator()(Runtime& rt,Environment& env,const List& arguments) const {
        using namespace native_pair;
        NativePairTraceAccess::require_native_context(rt);
        auto& root=NativePairTraceAccess::top_level(rt);
        arity(arguments,3);
        if (owner->closure!=&root || NativePairTraceAccess::has_call_transformer(rt,root,sites.branch))
            throw Error("compiled semaphore scope requires unshadowed if syntax");
        if (symbol_transformer(arguments[0]) || symbol_transformer(arguments[1]) || symbol_transformer(arguments[2]))
            throw Error("compiled semaphore scope requires ordinary lexical arguments");
        std::array<Value,SemaphoreSlots> slots;
        std::copy(arguments.begin(),arguments.end(),slots.begin());
        SemaphoreScopeFrame frame{laxis::native::Frame{slots,{},semaphore_scope_marker,&rt},&sites,&env};
        const auto status=reinterpret_cast<Entry>(mapping.get())(&frame,&semaphore_scope_thunks);
        if (frame.failure) std::rethrow_exception(frame.failure);
        if (status) throw Error("native semaphore scope entry failed");
        return std::move(slots[SemaphoreResult]);
    }
};
std::optional<SemaphoreScopeSites> semaphore_scope_sites(const Function& fn) {
    if (fn.params.size()!=3 || fn.body.size()!=1 || !fn.result_type.empty() ||
        std::any_of(fn.types.begin(),fn.types.end(),[](const auto& type){ return !type.empty(); }))
        return std::nullopt;
    const auto& branch=fn.body.front();
    const auto parameters=List{Symbol{fn.params[0]},Symbol{fn.params[1]},Symbol{fn.params[2]}};
    if (!native_pair::guarded_semaphore_region(Value(parameters),branch)) return std::nullopt;
    const auto regions=list(branch);
    const auto body=list(regions[2]);
    return SemaphoreScopeSites{branch,regions[1],regions[2],body[1],list(body[2])[1],regions[3]};
}

std::optional<native_pair::PendingRegionPlan> named_protected_pending(const Function& fn) {
    if (fn.params.size()!=1 || fn.types.size()!=1 || !fn.types[0].empty() ||
        !fn.result_type.empty() || fn.body.size()!=1)
        return {};
    return native_pair::protected_pending_region(Value(List{Symbol{fn.params[0]}}),fn.body.front());
}

constexpr unsigned protected_pending_marker=shared_finally_marker-1;
struct ProtectedPendingFrame final : laxis::native::Frame {
    Entry body, cleanup;
    const Function* owner;
    const native_pair::PendingRegionPlan* plan;
    Environment* diagnostic;
};

[[noreturn]] void raise_pending_primitive(ProtectedPendingFrame& frame,std::span<const Value> path,
                                          native_pair::ObjectCall operation) {
    auto& rt=*frame.runtime;
    auto& root=NativePairTraceAccess::top_level(rt);
    if (!native_pair::canonical_object_call(root,operation))
        NativePairTraceAccess::raise_native_multicall(rt,*frame.diagnostic,path,frame.failure);
    const auto primitive=std::get<std::shared_ptr<Function>>(root.get(native_pair::object_call_name(operation)).data);
    std::vector<const Value*> frames;
    for (const auto& source:path) frames.push_back(&source);
    NativePairTraceAccess::raise(rt,*frame.diagnostic,frames,*primitive,frame.failure);
}

unsigned invoke_pending_thunk(void* opaque,unsigned target,unsigned source) noexcept {
    using namespace native_pair;
    auto& frame=*static_cast<ProtectedPendingFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (target!=PendingValue || source!=PendingThunk)
            throw Error("invalid generated protected callback site");
        laxis::native::CrossCallFrame callback{
            laxis::native::SelfTailFrame{laxis::native::Frame{
                frame.slots,{},laxis::native::verified_local_nullary_frame_marker,frame.runtime},frame.owner},
            &frame.plan->call,nullptr,frame.diagnostic,target,1};
        const auto& p=*frame.plan;
        const std::array path{p.lexical,p.protection,p.body,p.call};
        unsigned status=0;
        NativePairTraceAccess::run_native_section_path(*frame.runtime,path,[&] {
            status=laxis_rt_invoke_verified_local_nullary_v1(&callback,target,source);
        });
        frame.failure=std::move(callback.failure);
        frame.failure_slot=callback.failure_slot;
        return status;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}

const AddressTable protected_pending_body_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerified)]=
        reinterpret_cast<std::uintptr_t>(&invoke_pending_thunk);
    return table;
}();

unsigned run_protected_pending_body(void* opaque) {
    using namespace native_pair;
    auto& frame=*static_cast<ProtectedPendingFrame*>(opaque);
    const auto status=frame.body(&frame,&protected_pending_body_thunks);
    if (!frame.failure) return status;
    const auto& p=*frame.plan;
    if (frame.failure_slot==PendingThunk) {
        const std::array path{p.lexical,p.protection,p.body,p.call,p.read};
        raise_pending_primitive(frame,path,ObjectCall::RawSlot);
    }
    for (unsigned i=0;i<p.writes.size();++i)
        if (frame.failure_slot==PendingWrite1+i) {
            const std::array path{p.lexical,p.protection,p.body,p.writes[i]};
            raise_pending_primitive(frame,path,ObjectCall::RawSetSlot);
        }
    std::rethrow_exception(frame.failure);
}

unsigned run_protected_pending_cleanup(void* opaque) {
    auto& frame=*static_cast<ProtectedPendingFrame*>(opaque);
    const auto& p=*frame.plan;
    const std::array path{p.lexical,p.protection};
    SharedFinallyFrame cleanup{frame,frame.body,frame.cleanup,{},path,frame.diagnostic,&p.cleanup};
    try {
        const auto status=run_shared_raw_finally(cleanup);
        frame.failure=std::move(cleanup.failure);
        frame.failure_slot=cleanup.failure_slot;
        return status;
    } catch (...) {
        frame.failure_slot=cleanup.failure_slot;
        throw;
    }
}

unsigned invoke_protected_pending(void* opaque,unsigned target) noexcept {
    using namespace native_pair;
    auto& base=*static_cast<laxis::native::Frame*>(opaque);
    try {
        if (base.failure_slot!=protected_pending_marker || !base.runtime ||
            target!=FinallyResult || base.slots.size()!=PendingSlots)
            throw Error("invalid generated protected pending region");
        auto& frame=static_cast<ProtectedPendingFrame&>(base);
        auto& root=NativePairTraceAccess::top_level(*base.runtime);
        const auto& p=*frame.plan;
        if (NativePairTraceAccess::has_call_transformer(*base.runtime,root,p.protection) ||
            NativePairTraceAccess::has_call_transformer(*base.runtime,root,p.body))
            throw Error("compiled protected pending region requires ordinary try and let syntax");
        return laxis_rt_protected_region_v1(opaque,target,
            &run_protected_pending_body,&run_protected_pending_cleanup,true);
    } catch (...) {
        base.failure_slot=target;
        base.failure=std::current_exception();
        return 1;
    }
}

unsigned require_protected_pending_list(void* opaque,unsigned target) noexcept {
    using namespace native_pair;
    auto& base=*static_cast<laxis::native::Frame*>(opaque);
    try {
        if (!base.runtime || target!=PendingReturn || base.slots.size()!=PendingSlots ||
            !bindings_match(NativePairTraceAccess::top_level(*base.runtime),mask(Primitive::List)))
            throw Error("compiled protected pending region requires canonical list binding");
        return 0;
    } catch (...) {
        base.failure_slot=target;
        base.failure=std::current_exception();
        return 1;
    }
}

const AddressTable protected_pending_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerified)]=
        reinterpret_cast<std::uintptr_t>(&invoke_protected_pending);
    table[static_cast<unsigned>(laxis::native::PairThunk::TailGuard)]=
        reinterpret_cast<std::uintptr_t>(&require_protected_pending_list);
    return table;
}();

struct VerifiedProtectedPending {
    std::shared_ptr<void> mapping;
    const Function* owner;
    native_pair::PendingRegionPlan plan;
    unsigned body_offset, cleanup_offset;
    unsigned rank=1;

    Value operator()(Runtime& rt,Environment& env,const List& arguments) const {
        using namespace native_pair;
        NativePairTraceAccess::require_native_context(rt);
        arity(arguments,1);
        auto& root=NativePairTraceAccess::top_level(rt);
        require_managed_let_syntax(root);
        const auto& current=arguments.front();
        if (symbol_transformer(current))
            throw Error("compiled protected pending requires an ordinary receiver");
        // Positive provenance is checked before mutation for this explicit
        // native-only subset. Missing slots/malformed noncallables still go
        // through their ordinary operation/error path at the original sites.
        if (const auto* ref=std::get_if<ObjectRef>(&current.data); ref && *ref) {
            const auto found=(*ref)->slots.find(symbol(plan.thunk_key));
            if (found!=(*ref)->slots.end())
                if (const auto* fn=std::get_if<std::shared_ptr<Function>>(&found->second.data);
                    fn && *fn && !is_verified_nullary_pair_leaf_callable(**fn,root) &&
                    !(!(*fn)->params.empty() && is_verified_pair_callable(**fn,root)))
                    throw Error("compiled protected pending requires a verified native callback before mutation");
        }
        std::array<Value,PendingSlots> slots;
        slots[FinallyLocal]=current;
        slots[FinallyRawKey]=plan.cleanup.key;
        slots[FinallyRawMatch]=plan.cleanup.match;
        slots[FinallyRawReplacement]=plan.cleanup.replacement;
        slots[PendingResult]=Unit{};
        slots[PendingDone]=false;
        slots[PendingTrue]=true;
        slots[PendingNil]=Nil{};
        slots[PendingSetupKey]=plan.setup_key;
        slots[PendingSetupData]=plan.setup_data;
        slots[PendingThunkKey]=plan.thunk_key;
        for (unsigned i=0;i<plan.keys.size();++i) slots[PendingKey1+i]=plan.keys[i];
        slots[PendingData3]=plan.data3;
        const auto words=static_cast<std::uint32_t*>(mapping.get());
        ProtectedPendingFrame frame{
            laxis::native::Frame{slots,{},protected_pending_marker,&rt},
            reinterpret_cast<Entry>(words+body_offset),reinterpret_cast<Entry>(words+cleanup_offset),
            owner,&plan,&env};
        const auto entry=reinterpret_cast<Entry>(mapping.get());
        const auto status=entry(&frame,&protected_pending_thunks);
        if (frame.failure) {
            if (frame.failure_slot==PendingSetupOut) {
                const std::array path{plan.lexical,plan.setup};
                raise_pending_primitive(frame,path,ObjectCall::RawSetSlot);
            }
            if (frame.failure_slot==PendingReturn) {
                const std::array path{plan.output};
                NativePairTraceAccess::raise_native_multicall(rt,env,path,frame.failure);
            }
            std::rethrow_exception(frame.failure);
        }
        if (status) throw Error("native protected pending region failed");
        return std::move(slots[PendingReturn]);
    }
};

VerifiedProtectedPending prepare_protected_pending(const Function& fn,const PairProgram& program,
                                                   native_pair::PendingRegionPlan plan) {
    using namespace native_pair;
    if (program.arity!=1 || program.slots!=PendingSlots || program.result_slot!=PendingReturn ||
        program.dependencies || !program.shared_finally || !program.shared_finally->body_offset ||
        program.shared_finally->body_offset>=program.shared_finally->cleanup_offset ||
        program.shared_finally->cleanup_offset>=program.words.size())
        throw Error("invalid generated protected pending sections");
    return {seal(program),&fn,std::move(plan),program.shared_finally->body_offset,
            program.shared_finally->cleanup_offset};
}

unsigned* public_force_rank(Function::Native&,const Function&) noexcept;
const unsigned* public_force_rank(const Function::Native&,const Function&) noexcept;

unsigned* lazy_take_rank(Function::Native&,const Function&) noexcept;
const unsigned* lazy_take_rank(const Function::Native&,const Function&) noexcept;
template<class Native>
auto import_rank(Native& native,const Function& owner)
    -> std::conditional_t<std::is_const_v<Native>,const unsigned*,unsigned*> {
    if (auto* rank=lazy_take_rank(native,owner)) return rank;
    if (auto* constructor=native.template target<VerifiedNestedConstructor>();
        constructor && constructor->owner==&owner)
        return &constructor->rank;
    if (auto* protection=native.template target<VerifiedScopedFinally>();
        protection && protection->owner==&owner)
        return &protection->rank;
    if (auto* protection=native.template target<VerifiedSharedFinally>();
        protection && protection->owner==&owner)
        return &protection->rank;
    if (auto* protection=native.template target<VerifiedProtectedPending>();
        protection && protection->owner==&owner)
        return &protection->rank;
    const auto find=[&]<bool Lexical,bool Tail,bool BigInt>() -> decltype(import_rank(native,owner)) {
        using Entry=decltype(prepare_native<false,false,Lexical,false,Tail,!Lexical,BigInt,Lexical>(
            std::declval<const Function&>(),std::declval<const PairProgram&>()));
        const auto active=native.template target<Entry>();
        return active && active->owner==&owner ? &active->rank : nullptr;
    };
    if (auto rank=find.template operator()<false,true,false>()) return rank;
    if (auto rank=find.template operator()<false,false,false>()) return rank;
    if (auto rank=find.template operator()<false,false,true>()) return rank;
    if (auto rank=find.template operator()<true,false,false>()) return rank;
    if (auto rank=find.template operator()<true,false,true>()) return rank;
    const auto find_tree=[&]<bool Lexical,bool Owned=false,bool SourceQuote=false>() -> decltype(import_rank(native,owner)) {
        using Tree=decltype(prepare_native<false,SourceQuote,Lexical,false,false,false,false,false,false,true,false,false,Owned>(
            std::declval<const Function&>(),std::declval<const PairProgram&>()));
        auto* tree=native.template target<Tree>();
        return tree && tree->owner==&owner ? &tree->rank : nullptr;
    };
    if (auto rank=find_tree.template operator()<true>()) return rank;
    if (auto rank=find_tree.template operator()<false>()) return rank;
    if (auto rank=find_tree.template operator()<false,true>()) return rank;
    if (owner.debug_name.empty() && owner.params.empty())
        if (auto rank=find_tree.template operator()<false,false,true>()) return rank;
    using Local=decltype(prepare_native<false,false,false,false,false,false,false,false,false,false,true>(
        std::declval<const Function&>(),std::declval<const PairProgram&>()));
    auto* local=native.template target<Local>();
    if (local && local->owner==&owner) return &local->rank;
    using Predicate=decltype(prepare_native<false,false,false,false,true,false,false,false,false,false,false,true>(
        std::declval<const Function&>(),std::declval<const PairProgram&>()));
    auto* predicate=native.template target<Predicate>();
    if (predicate && predicate->owner==&owner) return &predicate->rank;
    auto* collector=native.template target<VerifiedIteratorCollector>();
    if (collector && collector->owner==&owner) return &collector->rank;
    auto* raw_thunk=native.template target<VerifiedRawThunkCall>();
    if (raw_thunk && raw_thunk->owner==&owner) return &raw_thunk->rank;
    return public_force_rank(native,owner);
}

bool verified_untyped_signature(const Function& function,unsigned arity) noexcept {
    return arity!=0 && arity<=laxis::native::self_tail_max_arguments &&
           function.params.size()==arity && function.types.size()==arity &&
           std::all_of(function.types.begin(),function.types.end(),[](const auto& type){ return type.empty(); }) &&
           function.result_type.empty();
}

enum class ImportKind { Terminal, Initializer, Tree };
[[noreturn]] void reject_import(ImportKind kind,const std::string& name,unsigned arity,
                                std::string_view detail={}) {
    const auto suffix=detail.empty() ? std::string{} : " ("+std::string(detail)+")";
    if (kind!=ImportKind::Terminal) {
        const auto label=kind==ImportKind::Initializer ? "initializer" : "import tree";
        throw Error("compiled native "+std::string(label)+" requires verified untyped target ("+
                    std::to_string(arity)+"): "+name+suffix);
    }
    if (arity==1) throw Error("compiled native tail requires verified untyped unary target: "+name+suffix);
    throw Error("compiled native tail requires verified untyped target ("+std::to_string(arity)+"): "+name+suffix);
}

struct NativeImport {
    std::string name;
    unsigned arity;
    ImportKind kind;
};

std::vector<NativeImport> source_imports(const Function& function) {
    if (public_force_rank(function.native,function))
        return {}; // The authentic same-artifact capability chain is linked separately.
    if (raw_thunk_read(function))
        return {}; // Runtime admits only the selected source's verified native nullary leaf.
    if (auto tree=tree_imports(function); !tree.empty()) {
        std::vector<NativeImport> imports;
        imports.reserve(tree.size());
        for (auto& site:tree) imports.push_back({std::move(site.name),site.arity,ImportKind::Tree});
        return imports;
    }
    if (auto initializer=native_pair::literal_named_native_initializer(function.debug_name,function.body.front()))
        return {{std::move(initializer->first),initializer->second,ImportKind::Initializer}};
    if (auto terminal=terminal_import(function))
        return {{std::move(terminal->first),terminal->second,ImportKind::Terminal}};
    if ((function.params.size()==1 &&
         native_pair::literal_named_local_nullary_body(function.body.front(),function.params.front())) ||
        local_predicate(function) || collector_sites(function) || named_scoped_callback_finally(function) ||
        named_shared_callback_finally(function) || named_protected_pending(function))
        return {}; // Checked against an actual verified leaf on the dynamic edge.
    throw Error("missing generated native import");
}

const Function& verified_import_target(const NativeImport& import,const Environment& lexical,
                                       const Environment& visible) {
    const auto& [name,arity,kind]=import;
    const auto binding=visible.bindings.find(name);
    const auto* callable=binding==visible.bindings.end() ? nullptr :
        std::get_if<std::shared_ptr<Function>>(&binding->second.data);
    if (!callable || !*callable || (*callable)->debug_name!=name ||
        !verified_untyped_signature(**callable,arity) || !is_verified_pair_callable(**callable,lexical))
        reject_import(kind,name,arity);
    return **callable;
}

bool link_verified_import(const Function& function,Function::Native& candidate,
                          const Environment& lexical,const Environment& visible,bool defer_pending=false) {
    auto* rank=import_rank(candidate,function);
    if (!rank || *rank) return true;
    unsigned rank_needed=0;
    for (const auto& import:source_imports(function)) {
        const auto& [name,arity,kind]=import;
        if (name=="make-promise" && arity==1 && is_sequence_lazy_promise_site(function,read_one("(make-promise thunk)"))) {
            (void)visible.get("make-promise");
            rank_needed=std::max(rank_needed,1u);
            continue;
        }
        if (name=="map" && arity==2 && is_sequence_map_leaf_site(function,read_one("(map f xs)"))) {
            if (!native_pair::canonical_map(visible)) reject_import(kind,name,arity);
            rank_needed=std::max(rank_needed,1u);
            continue;
        }
        const auto& callee=verified_import_target(import,lexical,visible);
        const auto* target=import_rank(callee.native,callee);
        if (target && !*target) {
            if (defer_pending) return false;
            reject_import(kind,name,arity,"unresolved or cyclic dependency");
        }
        const auto depth=target ? *target : 0;
        // Closed callers cannot themselves be imported (targets require a
        // positive arity). Permit one additional public entry hop only here.
        const auto limit=function.params.empty() && kind==ImportKind::Tree
            ? max_closed_import_rank : max_import_rank;
        if (depth>=limit)
            reject_import(kind,name,arity,limit==max_import_rank ? "import depth exceeds four" :
                                                               "closed import depth exceeds five");
        rank_needed=std::max(rank_needed,depth+1);
    }
    *rank=rank_needed;
    return true;
}

void check_verified_import_chain(const Function& root,const Function& current,const Function::Native& candidate,
                                 const Environment& lexical,const Environment& visible) {
    const auto* rank=import_rank(candidate,current);
    if (!rank) return;
    // The rank must descend on each edge. Validate all branches, including
    // old callables whose proofs could refer to a name being replaced.
    for (const auto& import:source_imports(current)) {
        const auto& [name,arity,kind]=import;
        if (name=="make-promise" && arity==1 && is_sequence_lazy_promise_site(current,read_one("(make-promise thunk)"))) {
            (void)visible.get("make-promise");
            continue;
        }
        if (name=="map" && arity==2 && is_sequence_map_leaf_site(current,read_one("(map f xs)"))) {
            if (!native_pair::canonical_map(visible)) reject_import(kind,name,arity);
            continue;
        }
        // The private lazy region authenticates its ordinary leaves through
        // staged weak links and its Force edge through the bundled runtime,
        // never as an ordinary untyped callable from the generic import graph.
        if (kind==ImportKind::Initializer && name=="force" && arity==1 &&
            *rank==1 && lazy_take_rank(candidate,current)) continue;
        if (name==root.debug_name)
            reject_import(kind,name,arity,"cyclic dependency");
        const auto& next=verified_import_target(import,lexical,visible);
        if (const auto* next_rank=import_rank(next.native,next)) {
            if (!*next_rank || *next_rank>=*rank)
                reject_import(kind,name,arity,"dependency rank is no longer descending");
            check_verified_import_chain(root,next,next.native,lexical,visible);
        }
    }
}

std::optional<native_pair::ForwardGuardPlan> named_forward_guard(const Function& fn) {
    if (fn.params.size()!=1 || fn.types.size()!=1 || !fn.types[0].empty() ||
        !fn.result_type.empty() || fn.body.size()!=1)
        return {};
    return native_pair::native_forward_guard(Value(List{Symbol{fn.params[0]}}),fn.body.front());
}

struct ForwardGuardFrame : laxis::native::Frame {
    const native_pair::ForwardGuardPlan* plan;
    Environment* diagnostic;
};
struct BundledForwardGuardFrame final : ForwardGuardFrame {
    Environment* library;
};
template<class Frame>
Environment& forward_lexical(Frame& frame) {
    if constexpr (std::is_same_v<Frame,BundledForwardGuardFrame>) return *frame.library;
    else return NativePairTraceAccess::top_level(*frame.runtime);
}

template<class Frame>
unsigned invoke_forward_live_class(void* opaque,unsigned target,unsigned source,unsigned compare) noexcept {
    auto& frame=*static_cast<Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        using namespace native_pair;
        if (source!=ForwardArgument ||
            (compare==0 ? target!=ForwardObjectTest : compare!=1 || target!=ForwardClassTest))
            throw Error("invalid generated forwarding class test");
        const auto& p=*frame.plan;
        laxis::native::LiveClassFrame test{
            laxis::native::Frame{frame.slots,{},laxis::native::verified_live_class_frame_marker,frame.runtime},
            &p.outer,&p.object_test,&p.class_eq,&p.class_read,&p.expected_class,frame.diagnostic};
        unsigned status=0;
        const auto invoke=[&] {
            if constexpr (std::is_same_v<Frame,BundledForwardGuardFrame>)
                status=scoped_live_class_test(&test,target,source,compare,*frame.library);
            else status=laxis_rt_live_class_test_v1(&test,target,source,compare);
        };
        if (compare) {
            const std::array path{p.class_branch,p.class_eq};
            NativePairTraceAccess::run_native_section_path(*frame.runtime,path,invoke);
        } else invoke();
        frame.failure=std::move(test.failure);
        frame.failure_slot=test.failure_slot;
        return status;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}

template<class Frame>
unsigned require_forward_state_eq(void* opaque,unsigned target) noexcept {
    auto& frame=*static_cast<Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        using namespace native_pair;
        if (target!=ForwardCompare || !canonical_object_call(
                forward_lexical(frame),ObjectCall::Identity))
            throw Error("compiled forwarding guard requires canonical eq? binding");
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}

const AddressTable forward_guard_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::LiveClassTest)]=
        reinterpret_cast<std::uintptr_t>(&invoke_forward_live_class<ForwardGuardFrame>);
    table[static_cast<unsigned>(laxis::native::PairThunk::TailGuard)]=
        reinterpret_cast<std::uintptr_t>(&require_forward_state_eq<ForwardGuardFrame>);
    return table;
}();

unsigned bundled_forward_raw_slot(void* opaque,unsigned target,unsigned object,unsigned key) noexcept {
    auto& frame=*static_cast<BundledForwardGuardFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        using namespace native_pair;
        if (target>=frame.slots.size() || object>=frame.slots.size() || key>=frame.slots.size() ||
            !canonical_object_call(*frame.library,ObjectCall::RawSlot))
            throw Error("compiled forwarding guard requires canonical raw-slot binding");
        frame.slots[target]=ObjectRawSlotReadEntry{}(*frame.runtime,*frame.library,
            List{frame.slots[object],frame.slots[key]});
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable bundled_forward_guard_thunks=[] {
    auto table=forward_guard_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::LiveClassTest)]=
        reinterpret_cast<std::uintptr_t>(&invoke_forward_live_class<BundledForwardGuardFrame>);
    table[static_cast<unsigned>(laxis::native::PairThunk::TailGuard)]=
        reinterpret_cast<std::uintptr_t>(&require_forward_state_eq<BundledForwardGuardFrame>);
    table[static_cast<unsigned>(laxis::native::PairThunk::GuardedRawSlot)]=
        reinterpret_cast<std::uintptr_t>(&bundled_forward_raw_slot);
    return table;
}();

template<class Frame>
[[noreturn]] void raise_forward_raw_read(Frame& frame,std::span<const Value> path) {
    using namespace native_pair;
    auto& rt=*frame.runtime;
    auto& root=forward_lexical(frame);
    if (!canonical_object_call(root,ObjectCall::RawSlot))
        NativePairTraceAccess::raise_native_multicall(rt,*frame.diagnostic,path,frame.failure);
    const auto primitive=std::get<std::shared_ptr<Function>>(root.get("raw-slot").data);
    std::vector<const Value*> frames;
    for (const auto& source:path) frames.push_back(&source);
    NativePairTraceAccess::raise(rt,*frame.diagnostic,frames,*primitive,frame.failure);
}

template<bool Bundled>
Value invoke_forward_guard(Runtime& rt,Environment& env,const List& arguments,
                           const std::shared_ptr<void>& mapping,const native_pair::ForwardGuardPlan& plan,
                           Environment* library=nullptr) {
    using namespace native_pair;
    NativePairTraceAccess::require_native_context(rt);
    arity(arguments,1);
    if (symbol_transformer(arguments[0]))
        throw Error("compiled forwarding guard requires an ordinary argument");
    std::array<Value,ForwardSlots> slots;
    slots[ForwardArgument]=arguments[0];
    slots[ForwardStateKey]=plan.state_key;
    slots[ForwardStateMatch]=plan.state_match;
    slots[ForwardValueKey]=plan.value_key;
    slots[ForwardNil]=Nil{};
    ForwardGuardFrame base{laxis::native::Frame{slots,{},{},&rt},&plan,&env};
    auto frame=[&] {
        if constexpr (Bundled) return BundledForwardGuardFrame{std::move(base),library};
        else return std::move(base);
    }();
    const auto entry=reinterpret_cast<Entry>(mapping.get());
    const auto status=entry(&frame,Bundled ? &bundled_forward_guard_thunks : &forward_guard_thunks);
    if (frame.failure) {
        if (frame.failure_slot==ForwardState) {
            const std::array path{plan.state_branch,plan.state_eq,plan.state_read};
            raise_forward_raw_read(frame,path);
        }
        if (frame.failure_slot==ForwardResult) {
            const std::array path{plan.value_read};
            raise_forward_raw_read(frame,path);
        }
        if (frame.failure_slot==ForwardCompare) {
            const std::array path{plan.state_branch,plan.state_eq,car(plan.state_eq)};
            NativePairTraceAccess::raise_native_multicall(rt,env,path,frame.failure);
        }
        std::rethrow_exception(frame.failure);
    }
    if (status) throw Error("native forwarding guard entry failed");
    return std::move(slots[ForwardResult]);
}

void require_forward_guard_program(const PairProgram& program) {
    using namespace native_pair;
    if (program.arity!=1 || program.slots!=ForwardSlots || program.result_slot!=ForwardResult ||
        program.dependencies)
        throw Error("invalid generated forwarding guard metadata");
}
auto prepare_forward_guard(const Function&,const PairProgram& program,native_pair::ForwardGuardPlan plan) {
    require_forward_guard_program(program);
    return [mapping=seal(program),plan=std::move(plan)](Runtime& rt,Environment& env,const List& arguments)->Value {
        return invoke_forward_guard<false>(rt,env,arguments,mapping,plan);
    };
}

struct LexicalCarFrame : laxis::native::Frame {
    Environment* lexical;
    Environment* diagnostic;
    const Value* call;
};
enum LexicalCarSlot : unsigned { LexicalCarArgument, LexicalCarCallback, LexicalCarResult, LexicalCarSlots };

Value canonical_lexical_car(Environment& lexical) {
    if (!native_pair::bindings_match(lexical,native_pair::mask(native_pair::Primitive::Car)))
        throw Error("compiled lexical callback requires canonical car binding");
    return lexical.get("car");
}
template<class Action>
unsigned on_lexical_car(void* opaque,unsigned target,Action action) noexcept {
    auto& frame=*static_cast<LexicalCarFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (target>=frame.slots.size()) throw Error("invalid generated lexical callable slot");
        frame.slots[target]=action(frame);
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
unsigned capture_lexical_car(void* opaque,unsigned target) noexcept {
    return on_lexical_car(opaque,target,[=](auto& frame) {
        if (target!=LexicalCarCallback || frame.slots.size()!=LexicalCarSlots)
            throw Error("invalid generated lexical callable capture");
        native_pair::require_managed_let_syntax(*frame.lexical);
        return canonical_lexical_car(*frame.lexical);
    });
}
unsigned invoke_lexical_car(void* opaque,unsigned target,unsigned callback) noexcept {
    return on_lexical_car(opaque,target,[=](auto& frame) {
        if (target!=LexicalCarResult || callback!=LexicalCarCallback || frame.slots.size()!=LexicalCarSlots)
            throw Error("invalid generated lexical callable invocation");
        const auto& fn=*std::get<std::shared_ptr<Function>>(frame.slots[callback].data);
        const std::array path{*frame.call};
        return NativePairTraceAccess::invoke_native_multicall(*frame.runtime,*frame.diagnostic,
            path,fn,List{frame.slots[LexicalCarArgument]});
    });
}
const AddressTable lexical_car_thunks=[] {
    auto table=thunks;
    using laxis::native::PairThunk;
    table[static_cast<unsigned>(PairThunk::TailGuard)]=reinterpret_cast<std::uintptr_t>(&capture_lexical_car);
    table[static_cast<unsigned>(PairThunk::InvokeVerified)]=reinterpret_cast<std::uintptr_t>(&invoke_lexical_car);
    return table;
}();
enum MapCarSlot : unsigned { MapCarArgument, MapCarOperator, MapCarCallback, MapCarResult, MapCarSlots };
unsigned capture_map_car_operator(void* opaque,unsigned target) noexcept {
    return on_lexical_car(opaque,target,[=](auto& frame) {
        if (target!=MapCarOperator || frame.slots.size()!=MapCarSlots)
            throw Error("invalid generated map operator capture");
        if (!native_pair::canonical_map(*frame.lexical))
            throw Error("compiled map requires canonical map binding");
        return frame.lexical->get("map");
    });
}
unsigned capture_map_car_callback(void* opaque,unsigned target) noexcept {
    return on_lexical_car(opaque,target,[=](auto& frame) {
        if (target!=MapCarCallback || frame.slots.size()!=MapCarSlots)
            throw Error("invalid generated map callback capture");
        return canonical_lexical_car(*frame.lexical);
    });
}
unsigned invoke_map_car(void* opaque,unsigned target,unsigned map,unsigned callback) noexcept {
    return on_lexical_car(opaque,target,[=](auto& frame) {
        if (target!=MapCarResult || map!=MapCarOperator || callback!=MapCarCallback ||
            frame.slots.size()!=MapCarSlots)
            throw Error("invalid generated map callback invocation");
        const auto& fn=*std::get<std::shared_ptr<Function>>(frame.slots[map].data);
        return NativePairTraceAccess::map_native_unary(*frame.runtime,*frame.diagnostic,{frame.call,1},fn,
            frame.slots[callback],frame.slots[MapCarArgument]);
    });
}
const AddressTable map_car_thunks=[] {
    auto table=thunks;
    using laxis::native::PairThunk;
    table[static_cast<unsigned>(PairThunk::CaptureVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&capture_map_car_operator);
    table[static_cast<unsigned>(PairThunk::TailGuard)]=reinterpret_cast<std::uintptr_t>(&capture_map_car_callback);
    table[static_cast<unsigned>(PairThunk::InvokeVerifiedArgs)]=reinterpret_cast<std::uintptr_t>(&invoke_map_car);
    return table;
}();
bool named_map_car(const Function& fn) {
    return fn.debug_name!="map" && fn.params.size()==1 && fn.types.size()==1 && fn.types[0].empty() &&
           fn.result_type.empty() && fn.body.size()==1 &&
           native_pair::literal_named_map_car(fn.params.front(),fn.body.front());
}
auto prepare_map_car(const Function& fn,const PairProgram& program) {
    if (program.arity!=1 || program.slots!=MapCarSlots || program.result_slot!=MapCarResult ||
        program.dependencies)
        throw Error("invalid generated map car metadata");
    return [mapping=seal(program),lexical=fn.closure,call=fn.body.front()](
                Runtime& rt,Environment& env,const List& arguments)->Value {
        NativePairTraceAccess::require_native_context(rt);
        const auto* arg=std::get_if<std::shared_ptr<Function>>(&arguments.front().data);
        if (arg && *arg && (*arg)->symbol_macro)
            throw Error("symbol macro arguments are outside managed native compilation");
        std::array<Value,MapCarSlots> slots{};
        slots[MapCarArgument]=arguments.front();
        LexicalCarFrame frame{laxis::native::Frame{slots,{},0,&rt},lexical,&env,&call};
        const auto status=reinterpret_cast<Entry>(mapping.get())(&frame,&map_car_thunks);
        if (frame.failure) {
            if (frame.failure_slot!=MapCarResult)
                NativePairTraceAccess::native_failure_expression(rt,call);
            std::rethrow_exception(frame.failure);
        }
        if (status) throw Error("native map callback entry failed");
        return std::move(slots[MapCarResult]);
    };
}

enum MapDynamicSlot : unsigned { MapDynamicCallback, MapDynamicInput, MapDynamicOperator,
                                  MapDynamicResult, MapDynamicSlots };
unsigned capture_map_dynamic(void* opaque,unsigned target) noexcept {
    return on_lexical_car(opaque,target,[=](auto& frame) {
        if (target!=MapDynamicOperator || frame.slots.size()!=MapDynamicSlots)
            throw Error("invalid generated dynamic map operator capture");
        if (NativePairTraceAccess::has_call_transformer(*frame.runtime,*frame.lexical,*frame.call) ||
            !native_pair::canonical_map(*frame.lexical))
            throw Error("compiled map requires canonical map binding");
        return frame.lexical->get("map");
    });
}
unsigned invoke_map_dynamic(void* opaque,unsigned target,unsigned map) noexcept {
    return on_lexical_car(opaque,target,[=](auto& frame) {
        if (target!=MapDynamicResult || map!=MapDynamicOperator || frame.slots.size()!=MapDynamicSlots)
            throw Error("invalid generated dynamic map invocation");
        auto& root=NativePairTraceAccess::top_level(*frame.runtime);
        const auto* callback=std::get_if<std::shared_ptr<Function>>(&frame.slots[MapDynamicCallback].data);
        if (!callback || !*callback || !is_verified_untyped_unary_pair_callable(**callback,root))
            throw Error("compiled map requires verified native unary callback");
        const auto& fn=*std::get<std::shared_ptr<Function>>(frame.slots[map].data);
        return NativePairTraceAccess::map_native_unary(*frame.runtime,*frame.diagnostic,{frame.call,1},fn,
            frame.slots[MapDynamicCallback],frame.slots[MapDynamicInput],true);
    });
}
const AddressTable map_dynamic_thunks=[] {
    auto table=thunks;
    using laxis::native::PairThunk;
    table[static_cast<unsigned>(PairThunk::CaptureVerifiedArgs)]=reinterpret_cast<std::uintptr_t>(&capture_map_dynamic);
    table[static_cast<unsigned>(PairThunk::InvokeVerifiedArgs)]=reinterpret_cast<std::uintptr_t>(&invoke_map_dynamic);
    return table;
}();
bool named_map_dynamic(const Function& fn) {
    if (fn.debug_name=="map" || fn.params.size()!=2 || fn.types.size()!=2 ||
        !fn.types[0].empty() || !fn.types[1].empty() || !fn.result_type.empty() || fn.body.size()!=1)
        return false;
    return native_pair::literal_named_map_dynamic(List{Symbol{fn.params[0]},Symbol{fn.params[1]}},fn.body.front());
}
auto prepare_map_dynamic(const Function& fn,const PairProgram& program) {
    if (program.arity!=2 || program.slots!=MapDynamicSlots || program.result_slot!=MapDynamicResult || program.dependencies)
        throw Error("invalid generated dynamic map metadata");
    return [mapping=seal(program),lexical=fn.closure,call=fn.body.front()](
                Runtime& rt,Environment& env,const List& arguments)->Value {
        NativePairTraceAccess::require_native_context(rt);
        arity(arguments,2);
        std::array<Value,MapDynamicSlots> slots{};
        slots[MapDynamicCallback]=arguments[0];
        slots[MapDynamicInput]=arguments[1];
        LexicalCarFrame frame{laxis::native::Frame{slots,{},0,&rt},lexical,&env,&call};
        const auto status=reinterpret_cast<Entry>(mapping.get())(&frame,&map_dynamic_thunks);
        if (frame.failure) {
            if (frame.failure_slot!=MapDynamicResult) NativePairTraceAccess::native_failure_expression(rt,call);
            std::rethrow_exception(frame.failure);
        }
        if (status) throw Error("native dynamic map entry failed");
        return std::move(slots[MapDynamicResult]);
    };
}

struct ForceSlotFrame : laxis::native::Frame {
    Environment* lexical;
    Environment* diagnostic;
    const Value* force;
    const Value* raw;
    Function::Native* linked;
};
enum ForceSlot : unsigned { ForceSlotObject, ForceSlotOperator, ForceSlotPromise, ForceSlotResult, ForceSlotCount };
template<class Action>
unsigned on_force_slot(void* opaque,unsigned target,Action action) noexcept {
    auto& frame=*static_cast<ForceSlotFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (target>=frame.slots.size() || frame.slots.size()!=ForceSlotCount)
            throw Error("invalid generated Force slot frame");
        frame.slots[target]=action(frame);
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
unsigned capture_force_slot_operator(void* opaque,unsigned target) noexcept {
    return on_force_slot(opaque,target,[=](auto& frame) {
        if (target!=ForceSlotOperator) throw Error("invalid generated Force operator site");
        try {
            auto binding=frame.lexical->get("force");
            if (!NativePairTraceAccess::is_original_bundled_force(*frame.runtime,binding))
                throw Error("compiled Force slot requires the original bundled force binding");
            if (!*frame.linked) *frame.linked=NativePairTraceAccess::link_bundled_force(*frame.runtime);
            return binding;
        } catch (...) {
            const std::array path{*frame.force,car(*frame.force)};
            NativePairTraceAccess::raise_native_multicall(*frame.runtime,*frame.diagnostic,path,std::current_exception());
        }
    });
}
unsigned read_force_slot_promise(void* opaque,unsigned target,unsigned object) noexcept {
    return on_force_slot(opaque,target,[=](auto& frame) {
        if (target!=ForceSlotPromise || object!=ForceSlotObject)
            throw Error("invalid generated Force raw slot site");
        const std::array path{*frame.force,*frame.raw};
        const Function* accessor;
        try {
            if (!native_pair::canonical_object_call(*frame.lexical,native_pair::ObjectCall::RawSlot))
                throw Error("compiled Force slot requires canonical raw-slot binding");
            accessor=std::get<std::shared_ptr<Function>>(frame.lexical->get("raw-slot").data).get();
        } catch (...) {
            const std::array head_path{path[0],path[1],car(path[1])};
            NativePairTraceAccess::raise_native_multicall(*frame.runtime,*frame.diagnostic,head_path,std::current_exception());
        }
        // Capture resolves force before evaluating either raw-slot operand.
        return NativePairTraceAccess::invoke_native_multicall(*frame.runtime,*frame.diagnostic,path,*accessor,
            List{frame.slots[object],Symbol{"promise"}});
    });
}
unsigned invoke_force_slot(void* opaque,unsigned target,unsigned force,unsigned promise) noexcept {
    return on_force_slot(opaque,target,[=](auto& frame) {
        if (target!=ForceSlotResult || force!=ForceSlotOperator || promise!=ForceSlotPromise || !*frame.linked)
            throw Error("invalid generated Force slot invocation");
        const auto& original=*std::get<std::shared_ptr<Function>>(frame.slots[force].data);
        return NativePairTraceAccess::invoke_scoped_native_multicall(*frame.runtime,*frame.diagnostic,{frame.force,1},
            original,*frame.linked,List{frame.slots[promise]});
    });
}
const AddressTable force_slot_thunks=[] {
    auto table=thunks;
    using laxis::native::PairThunk;
    table[static_cast<unsigned>(PairThunk::TailGuard)]=reinterpret_cast<std::uintptr_t>(&capture_force_slot_operator);
    table[static_cast<unsigned>(PairThunk::GuardedRawSlot)]=reinterpret_cast<std::uintptr_t>(&read_force_slot_promise);
    table[static_cast<unsigned>(PairThunk::InvokeVerifiedArgs)]=reinterpret_cast<std::uintptr_t>(&invoke_force_slot);
    return table;
}();
bool named_force_slot(const Function& fn) {
    return fn.debug_name!="force" && fn.debug_name!="raw-slot" && fn.params.size()==1 && fn.types.size()==1 &&
           fn.types[0].empty() && fn.result_type.empty() && fn.body.size()==1 &&
           native_pair::literal_named_force_slot(fn.params.front(),fn.body.front());
}
auto prepare_force_slot(const Function& fn,const PairProgram& program) {
    if (program.arity!=1 || program.slots!=ForceSlotCount || program.result_slot!=ForceSlotResult || program.dependencies)
        throw Error("invalid generated Force slot metadata");
    return [mapping=seal(program),lexical=fn.closure,force=fn.body.front(),raw=list(fn.body.front())[1],
            linked=Function::Native{}](Runtime& rt,Environment& env,const List& arguments) mutable ->Value {
        NativePairTraceAccess::require_native_context(rt);
        const auto* arg=std::get_if<std::shared_ptr<Function>>(&arguments.front().data);
        if (arg && *arg && (*arg)->symbol_macro)
            throw Error("symbol macro arguments are outside managed native compilation");
        std::array<Value,ForceSlotCount> slots{};
        slots[ForceSlotObject]=arguments.front();
        ForceSlotFrame frame{laxis::native::Frame{slots,{},0,&rt},lexical,&env,&force,&raw,&linked};
        const auto status=reinterpret_cast<Entry>(mapping.get())(&frame,&force_slot_thunks);
        if (frame.failure) std::rethrow_exception(frame.failure);
        if (status) throw Error("native Force slot entry failed");
        return std::move(slots[ForceSlotResult]);
    };
}

bool named_lexical_car(const Function& fn) {
    return fn.debug_name!="car" && fn.params.size()==1 && fn.types.size()==1 && fn.types[0].empty() &&
           fn.result_type.empty() && fn.body.size()==1 &&
           native_pair::literal_named_lexical_car(fn.params.front(),fn.body.front());
}
auto prepare_lexical_car(const Function& fn,const PairProgram& program) {
    if (program.arity!=1 || program.slots!=LexicalCarSlots || program.result_slot!=LexicalCarResult ||
        program.dependencies)
        throw Error("invalid generated lexical car metadata");
    return [mapping=seal(program),lexical=fn.closure,scope=fn.body.front(),call=list(fn.body.front())[2]](
                Runtime& rt,Environment& env,const List& arguments)->Value {
        NativePairTraceAccess::require_native_context(rt);
        std::array<Value,LexicalCarSlots> slots{};
        slots[LexicalCarArgument]=arguments.front();
        // Runtime symbol transformers are not ordinary untyped slot operands.
        const auto* arg=std::get_if<std::shared_ptr<Function>>(&arguments.front().data);
        if (arg && *arg && (*arg)->symbol_macro)
            throw Error("symbol macro arguments are outside managed native compilation");
        LexicalCarFrame frame{laxis::native::Frame{slots,{},0,&rt},lexical,&env,&call};
        const auto status=reinterpret_cast<Entry>(mapping.get())(&frame,&lexical_car_thunks);
        if (frame.failure) {
            if (frame.failure_slot==LexicalCarCallback)
                NativePairTraceAccess::native_failure_expression(rt,scope);
            std::rethrow_exception(frame.failure);
        }
        if (status) throw Error("native lexical callable entry failed");
        return std::move(slots[LexicalCarResult]);
    };
}

bool named_live_class_test(const Function& fn) {
    return fn.params.size()==1 && fn.types.size()==1 && fn.types[0].empty() && fn.result_type.empty() &&
           native_pair::literal_named_live_class_test(fn.params[0],fn.body.front());
}

auto prepare_live_class_test(const Function& fn,const PairProgram& program) {
    if (program.arity!=1 || program.slots!=6 || program.result_slot!=5 || program.dependencies)
        throw Error("invalid generated live class test metadata");
    const auto body=list(fn.body.front());
    const auto equality=list(body[2]);
    return [mapping=seal(program),branch=fn.body.front(),object_test=body[1],
            equal=body[2],class_of=equality[1],global=equality[2]](
                Runtime& rt,Environment& env,const List& arguments)->Value {
        NativePairTraceAccess::require_native_context(rt);
        std::array<Value,6> slots{};
        slots[0]=arguments.front();
        laxis::native::LiveClassFrame frame{
            laxis::native::Frame{slots,{},laxis::native::verified_live_class_frame_marker,&rt},
            &branch,&object_test,&equal,&class_of,&global,&env};
        const auto entry=reinterpret_cast<Entry>(mapping.get());
        const auto code=entry(&frame,&thunks);
        if (frame.failure) std::rethrow_exception(frame.failure);
        if (code) throw Error("native entry failed");
        return slots[5];
    };
}

constexpr auto live_constructor_marker=laxis::native::verified_live_class_frame_marker-1;
enum LiveConstructorSlot : unsigned { ConstructorArgument, ConstructorPredicate, ConstructorCall,
                                      ConstructorMessage, ConstructorError, ConstructorResult, ConstructorSlots };
struct LiveConstructorSource {
    Value branch, predicate, construct, class_name, initial_state, failure;
};
struct LiveConstructorFrame : laxis::native::Frame {
    const LiveConstructorSource* source;
    Environment* diagnostic;
};
struct BundledConstructorFrame final : LiveConstructorFrame {
    Environment* library;
};
unsigned live_nested_class_construct(void* opaque,unsigned target,unsigned input) noexcept {
    auto& base=*static_cast<laxis::native::Frame*>(opaque);
    if (base.failure) return 1;
    try {
        if (base.failure_slot!=laxis::native::verified_live_nested_class_frame_marker ||
            !base.runtime || target!=NestedNew || base.slots.size()!=NestedSlots)
            throw Error("invalid generated nested class constructor frame");
        auto& frame=static_cast<NestedConstructorFrame&>(base);
        auto& rt=*base.runtime;
        auto& root=NativePairTraceAccess::top_level(rt);
        auto& diagnostic=*frame.diagnostic_env;
        if (input==NestedArgument && !frame.allocator) {
            try {
                if (!native_pair::canonical_object_call(root,native_pair::ObjectCall::New))
                    throw Error("compiled constructor requires canonical new binding");
                frame.allocator=std::get<std::shared_ptr<Function>>(root.get("new").data);
            } catch (...) {
                const std::array path{*frame.construction,car(*frame.construction)};
                NativePairTraceAccess::raise_native_multicall(rt,diagnostic,path,std::current_exception());
            }
            try {
                frame.type=root.get(symbol(*frame.class_name));
                if (NativePairTraceAccess::has_call_transformer(rt,root,*frame.class_name))
                    throw Error("compiled constructor requires an ordinary global class binding");
            } catch (...) {
                const std::array path{*frame.construction,*frame.class_name};
                NativePairTraceAccess::raise_native_multicall(rt,diagnostic,path,std::current_exception());
            }
            return 0;
        }
        if (input!=NestedInitializer || !frame.allocator)
            throw Error("invalid generated nested class constructor operands");
        try {
            base.slots[target]=native_pair::ObjectNewEntry{}(rt,root,List{frame.type,base.slots[input]});
        } catch (...) {
            const std::array<const Value*,1> path{frame.construction};
            NativePairTraceAccess::raise(rt,diagnostic,path,*frame.allocator,std::current_exception());
        }
        return 0;
    } catch (...) {
        base.failure_slot=target;
        base.failure=std::current_exception();
        return 1;
    }
}

template<class ConstructorFrame>
unsigned construct_live_class(void* opaque,unsigned target,unsigned input) noexcept {
    auto& base=*static_cast<laxis::native::Frame*>(opaque);
    if (base.failure) return 1;
    try {
        if (base.failure_slot!=live_constructor_marker || !base.runtime || input!=ConstructorArgument ||
            base.slots.size()!=ConstructorSlots || (target!=ConstructorPredicate && target!=ConstructorCall))
            throw Error("invalid generated live constructor frame");
        auto& frame=static_cast<ConstructorFrame&>(base);
        auto& rt=*base.runtime;
        auto& root=[&]() -> Environment& {
            if constexpr (std::is_same_v<ConstructorFrame,BundledConstructorFrame>)
                return *frame.library;
            else return NativePairTraceAccess::top_level(rt);
        }();
        const auto& sites=*frame.source;
        auto& diagnostic=*frame.diagnostic;
        using namespace native_pair;
        if (target==ConstructorPredicate) {
            try {
                if (!canonical_literal_meta(root,LiteralMeta::FunctionPredicate))
                    throw Error("compiled constructor requires canonical function? binding");
                base.slots[target]=function_value(base.slots[input]);
            } catch (...) {
                const std::array path{sites.branch,sites.predicate};
                NativePairTraceAccess::raise_native_multicall(rt,diagnostic,path,std::current_exception());
            }
            return 0;
        }
        try {
            if (!canonical_object_call(root,ObjectCall::New))
                throw Error("compiled constructor requires canonical new binding");
        } catch (...) {
            const std::array path{sites.construct,car(sites.construct)};
            NativePairTraceAccess::raise_native_multicall(rt,diagnostic,path,std::current_exception());
        }
        Value type;
        try {
            type=root.get(symbol(sites.class_name));
            if (NativePairTraceAccess::has_call_transformer(rt,root,sites.class_name))
                throw Error("compiled constructor requires an ordinary global class binding");
        } catch (...) {
            const std::array path{sites.construct,sites.class_name};
            NativePairTraceAccess::raise_native_multicall(rt,diagnostic,path,std::current_exception());
        }
        try {
            base.slots[target]=ObjectNewEntry{}(rt,root,List{type,base.slots[input],sites.initial_state,Nil{}});
        } catch (...) {
            const auto primitive=std::get<std::shared_ptr<Function>>(root.get("new").data);
            const std::array<const Value*,1> path{&sites.construct};
            NativePairTraceAccess::raise(rt,diagnostic,path,*primitive,std::current_exception());
        }
        return 0;
    } catch (...) {
        base.failure_slot=target;
        base.failure=std::current_exception();
        return 1;
    }
}

unsigned live_class_construct(void* opaque,unsigned target,unsigned input) noexcept {
    return construct_live_class<LiveConstructorFrame>(opaque,target,input);
}

const AddressTable bundled_constructor_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::LiveClassConstruct)]=
        reinterpret_cast<std::uintptr_t>(&construct_live_class<BundledConstructorFrame>);
    return table;
}();

bool named_live_class_constructor(const Function& fn) {
    return fn.params.size()==1 && fn.types.size()==1 && fn.types[0].empty() && fn.result_type.empty() &&
           native_pair::literal_named_live_class_constructor(fn.params[0],fn.body.front());
}
LiveConstructorSource verified_constructor_source(const Function& fn,const PairProgram& program) {
    if (program.arity!=1 || program.slots!=ConstructorSlots ||
        program.result_slot!=ConstructorResult || program.dependencies)
        throw Error("invalid generated live class constructor metadata");
    const auto& branch=fn.body.front();
    const auto body=list(branch), call=list(body[2]);
    return {branch,body[1],body[2],call[1],list(call[3])[1],body[3]};
}

template<bool Bundled>
Value invoke_live_constructor(Runtime& rt,Environment& env,const List& arguments,
                              const std::shared_ptr<void>& mapping,const LiveConstructorSource& sites,
                              Environment* library=nullptr) {
    NativePairTraceAccess::require_native_context(rt);
    arity(arguments,1);
    if (const auto* fn=std::get_if<std::shared_ptr<Function>>(&arguments.front().data);
        fn && *fn && (*fn)->symbol_macro)
        throw Error("symbol macro arguments are outside managed native compilation");
    std::array<Value,ConstructorSlots> slots;
    slots[ConstructorArgument]=arguments.front();
    LiveConstructorFrame ordinary{
        laxis::native::Frame{slots,{},live_constructor_marker,&rt},&sites,&env};
    auto frame=[&] {
        if constexpr (Bundled) return BundledConstructorFrame{std::move(ordinary),library};
        else return ordinary;
    }();
    const auto entry=reinterpret_cast<Entry>(mapping.get());
    const auto status=entry(&frame,Bundled ? &bundled_constructor_thunks : &thunks);
    if (frame.failure) {
        if (frame.failure_slot==ConstructorError) {
            const std::array<const Value*,1> path{&sites.failure};
            const auto& lexical=Bundled ? *library : NativePairTraceAccess::top_level(rt);
            NativePairTraceAccess::raise_literal_error(rt,env,path,
                canonical_literal_error(lexical),frame.failure);
        }
        std::rethrow_exception(frame.failure);
    }
    if (status) throw Error("native class constructor entry failed");
    return std::move(slots[ConstructorResult]);
}

auto prepare_live_class_constructor(const Function& fn,const PairProgram& program) {
    return [mapping=seal(program),sites=verified_constructor_source(fn,program)](
        Runtime& rt,Environment& env,const List& arguments)->Value {
        return invoke_live_constructor<false>(rt,env,arguments,mapping,sites);
    };
}

constexpr unsigned local_assignment_frame_marker=iterator_run_marker-1;
struct LocalAssignmentFrame : laxis::native::Frame {
    unsigned local_slot;
};
unsigned guarded_local_copy(void* opaque,unsigned target,unsigned source) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (frame.failure_slot!=local_assignment_frame_marker)
            throw Error("invalid native local assignment frame");
        const auto& local=static_cast<const LocalAssignmentFrame&>(frame);
        if (target==local.local_slot) {
            if (source>=frame.slots.size()) throw Error("invalid native local assignment source");
            const auto* function=std::get_if<std::shared_ptr<Function>>(&frame.slots[source].data);
            if (function && *function && (*function)->symbol_macro)
                throw Error("compiled assignment requires a non-transforming lexical local");
        }
        return laxis_rt_copy_v1(opaque,target,source);
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable local_assignment_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::Copy)]=
        reinterpret_cast<std::uintptr_t>(&guarded_local_copy);
    return table;
}();

struct VerifiedLocalAssignment {
    std::shared_ptr<void> entry;
    const Function* owner;
    std::vector<Site> sites;
    unsigned arity, slots, local, result, dependencies;

    Value operator()(Runtime& runtime,Environment& env,const List& arguments) const {
        NativePairTraceAccess::require_native_context(runtime);
        auto& root=NativePairTraceAccess::top_level(runtime);
        native_pair::require_managed_let_syntax(root);
        if (!native_pair::bindings_match(root,dependencies))
            throw Error("compiled assignment requires canonical primitive bindings");
        if (arguments.size()!=arity) throw Error("invalid native local assignment arity");
        std::vector<Value> values(slots);
        for (std::size_t i=0;i<arguments.size();++i) {
            const auto* function=std::get_if<std::shared_ptr<Function>>(&arguments[i].data);
            if (function && *function && (*function)->symbol_macro)
                throw Error("symbol macro arguments are outside managed native compilation");
            values[i]=arguments[i];
        }
        LocalAssignmentFrame frame{laxis::native::Frame{values,{},local_assignment_frame_marker},local};
        const auto status=reinterpret_cast<Entry>(entry.get())(&frame,&local_assignment_thunks);
        if (frame.failure) {
            if (!frame.failure_slot || *frame.failure_slot<arity || *frame.failure_slot>=slots)
                std::rethrow_exception(frame.failure);
            if (*frame.failure_slot==local) {
                const std::array path{sites.back().form,sites[local].form};
                NativePairTraceAccess::raise_native_multicall(runtime,env,path,frame.failure);
            }
            const auto call_path=source_call_path(sites,*frame.failure_slot);
            if (!std::holds_alternative<Pair>(call_path.back()->data)) std::rethrow_exception(frame.failure);
            const auto name=symbol(car(*call_path.back()));
            if (name=="quote" || name=="if") std::rethrow_exception(frame.failure);
            const auto fn=std::get<std::shared_ptr<Function>>(root.get(name).data);
            NativePairTraceAccess::raise(runtime,env,call_path,*fn,frame.failure);
        }
        if (status) throw Error("native local assignment entry failed");
        return std::move(values[result]);
    }
};

Function::Native prepare_local_assignment(const Function& fn,const PairProgram& program,
                                           const native_pair::LocalAssignment& assignment) {
    std::vector<Site> sites(program.arity);
    const auto initializer=map_sites(assignment.initializer,sites);
    const auto local=static_cast<unsigned>(sites.size());
    sites.push_back({assignment.assignment});
    const auto rhs=map_sites(assignment.rhs,sites);
    const auto result=map_sites(assignment.result,sites);
    if (program.arity!=fn.params.size() || sites.size()!=program.slots ||
        program.slots>64 || program.result_slot>=program.slots ||
        (result>=0 && static_cast<unsigned>(result)!=program.result_slot))
        throw Error("invalid generated local assignment metadata");
    const auto set_site=static_cast<int>(sites.size());
    sites.push_back({assignment.assignment});
    const auto lexical=static_cast<int>(sites.size());
    sites.push_back({assignment.lexical});
    if (initializer>=0) sites[initializer].parent=lexical;
    if (rhs>=0) sites[rhs].parent=set_site;
    sites[set_site].parent=lexical;
    if (result>=0) {
        sites[result].parent=lexical;
        sites[result].tail_branch=true;
    }
    return VerifiedLocalAssignment{seal(program),&fn,std::move(sites),program.arity,
                                   program.slots,local,program.result_slot,program.dependencies};
}

struct DictionaryMapFrame : laxis::native::Frame {
    const Value* outer;
    const Value* map;
    const Value* lambda;
    Environment* diagnostic;
    const Function::Native* callback;
};

unsigned execute_dictionary_map(void* opaque,unsigned target,unsigned source,unsigned reserved) noexcept {
    auto& frame=*static_cast<DictionaryMapFrame*>(opaque);
    if (frame.failure) return 1;
    auto& rt=*frame.runtime;
    auto& root=NativePairTraceAccess::top_level(rt);
    unsigned failed=target;
    try {
        if (target!=1 || source!=0 || reserved || frame.slots.size()!=3 || !frame.callback)
            throw Error("invalid generated dictionary map site");
        if (!native_pair::canonical_map(root))
            throw Error("compiled map requires canonical map binding");
        if (NativePairTraceAccess::has_call_transformer(rt,root,*frame.lambda)) {
            failed=3;
            throw Error("compiled map requires canonical fn syntax");
        }
        auto callback=NativePairTraceAccess::make_owned_predicate(rt,root,*frame.lambda,*frame.callback);
        frame.slots[target]=NativePairTraceAccess::map_native_unary(rt,*frame.diagnostic,*frame.outer,
            *frame.map,callback,frame.slots[source]);
        return 0;
    } catch (...) {
        frame.failure_slot=failed;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable dictionary_map_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::GuardedTextMap)]=
        reinterpret_cast<std::uintptr_t>(&execute_dictionary_map);
    return table;
}();
Value instantiate_unary_capture(Runtime&,Environment&,const Value& lambda,const std::string& capture,
                                const Function::Native& callback,const Value& captured);
struct WikiJoinFrame : laxis::native::Frame {
    std::span<const Site> sites;
    const native_pair::WikiJoinSource* plan;
    const Function::Native* callback;
    Environment* diagnostic;
};
unsigned wiki_join_action(void* opaque,unsigned target,unsigned operation,unsigned source) noexcept {
    using namespace native_pair;
    auto& frame=*static_cast<WikiJoinFrame*>(opaque);
    if (frame.failure) return 1;
    auto& runtime=*frame.runtime;
    auto& root=NativePairTraceAccess::top_level(runtime);
    unsigned failed=target;
    try {
        if (target>=frame.slots.size() || frame.slots.size()!=JoinSlots)
            throw Error("invalid generated Wiki join operation");
        switch (static_cast<WikiJoinStep>(operation)) {
        case WikiJoinStep::CheckText:
            if (target!=JoinText || source) throw Error("invalid generated Wiki text+ site");
            if (!canonical_text_plus(root)) throw Error("compiled text+ requires canonical binding");
            break;
        case WikiJoinStep::CheckApply:
            if (target!=JoinApplied || source) throw Error("invalid generated Wiki text apply site");
            if (!canonical_forwarding_call(root,ForwardingCall::Apply))
                throw Error("compiled apply requires canonical apply binding");
            (void)root.get("text+");
            break;
        case WikiJoinStep::CaptureMap:
            if (target!=JoinLambda || source) throw Error("invalid generated Wiki text lambda site");
            if (!canonical_map(root)) {
                failed=JoinMapped;
                throw Error("compiled map requires canonical map binding");
            }
            if (NativePairTraceAccess::has_call_transformer(runtime,root,frame.plan->lambda))
                throw Error("compiled map requires canonical fn syntax");
            frame.slots[target]=instantiate_unary_capture(runtime,root,frame.plan->lambda,
                frame.plan->separator,*frame.callback,frame.slots[JoinSeparator]);
            break;
        case WikiJoinStep::RunMap: {
            if (target!=JoinMapped || source!=JoinTail) throw Error("invalid generated Wiki text map site");
            const std::array path{frame.sites[JoinText].form,frame.sites[JoinApplied].form,frame.sites[JoinMapped].form};
            frame.slots[target]=NativePairTraceAccess::map_native_unary(runtime,*frame.diagnostic,path,
                frame.slots[JoinLambda],frame.slots[source]);
            break;
        }
        default: throw Error("invalid generated Wiki join step");
        }
        return 0;
    } catch (...) {
        frame.failure_slot=failed;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable wiki_join_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::GuardedTextMap)]=
        reinterpret_cast<std::uintptr_t>(&wiki_join_action);
    return table;
}();
struct VerifiedWikiJoin {
    const Function* owner;
    std::shared_ptr<void> entry;
    std::vector<Site> sites;
    native_pair::WikiJoinSource plan;
    Function::Native callback;
    Value operator()(Runtime& runtime,Environment& env,const List& args) const {
        using namespace native_pair;
        NativePairTraceAccess::require_native_context(runtime);
        auto& root=NativePairTraceAccess::top_level(runtime);
        if (!bindings_match(root,mask(Primitive::IsNull)))
            throw Error("compiled Wiki join requires canonical null? binding");
        arity(args,2);
        for (const auto& arg:args)
            if (const auto* binding=std::get_if<std::shared_ptr<Function>>(&arg.data);
                binding && *binding && (*binding)->symbol_macro)
                throw Error("symbol macro arguments are outside managed native compilation");
        std::array<Value,JoinSlots> values{args[0],args[1]};
        WikiJoinFrame frame{laxis::native::Frame{values,{},std::nullopt,&runtime},
            sites,&plan,&callback,&env};
        const auto status=reinterpret_cast<Entry>(entry.get())(&frame,&wiki_join_thunks);
        if (frame.failure) {
            const auto site=frame.failure_slot.value();
            const auto path=source_call_path(sites,site);
            const auto* source=path.back();
            const auto name=symbol(car(*source));
            const bool canonical=name=="text+" ? canonical_text_plus(root) :
                name=="car" ? bindings_match(root,mask(Primitive::Car)) :
                name=="cdr" ? bindings_match(root,mask(Primitive::Cdr)) :
                name=="map" && canonical_map(root);
            if (!canonical) {
                NativePairTraceAccess::native_failure_expression(runtime,*source);
                std::rethrow_exception(frame.failure);
            }
            const auto fn=std::get<std::shared_ptr<Function>>(root.get(name).data);
            NativePairTraceAccess::raise(runtime,env,path,*fn,frame.failure);
        }
        if (status) throw Error("compiled Wiki join entry failed");
        return values[JoinResult];
    }
};
Function::Native prepare_wiki_join(const Function& fn,const PairProgram& program,native_pair::WikiJoinSource plan) {
    using namespace native_pair;
    if (program.arity!=2 || program.slots!=JoinSlots || program.result_slot!=JoinResult ||
        program.dependencies!=mask(Primitive::IsNull) || !program.owned_captured_call ||
        program.owned_predicate || program.owned_iterator || program.retained_bigint_slots)
        throw Error("invalid generated Wiki join metadata");
    const auto& desc=*program.owned_captured_call;
    if (desc.slot!=JoinLambda || !desc.word_offset || desc.slots!=3 || desc.result_slot!=2 || desc.dependencies ||
        desc.word_offset>=program.words.size() || desc.word_count!=program.words.size()-desc.word_offset)
        throw Error("invalid generated Wiki join callback metadata");
    std::vector<Site> sites(program.arity);
    map_sites(fn.body.front(),sites);
    if (sites.size()!=JoinSlots || sites[JoinLambda].form!=plan.lambda)
        throw Error("invalid generated Wiki join source sites");
    const auto parts=list(plan.lambda);
    Function shape;
    shape.params={plan.separator,symbol(car(parts[1]))};
    shape.body.push_back(parts[2]);
    auto entry=seal(program);
    auto* address=static_cast<std::uint32_t*>(entry.get())+desc.word_offset;
    auto child_entry=std::shared_ptr<void>(entry,address);
    PairProgram child;
    child.arity=2;
    child.slots=desc.slots;
    child.result_slot=desc.result_slot;
    child.dependencies=desc.dependencies;
    auto callback=prepare_predicate_code(shape,child,std::move(child_entry));
    return VerifiedWikiJoin{&fn,std::move(entry),std::move(sites),std::move(plan),std::move(callback)};
}
struct VerifiedDictionaryMapPairs {
    const Function* owner;
    Function::Native invoke;
    Value operator()(Runtime& runtime,Environment& env,const List& args) const {
        return invoke(runtime,env,args);
    }
};
Value instantiate_unary_capture(Runtime& runtime,Environment& root,const Value& lambda,
                               const std::string& capture,const Function::Native& callback,const Value& captured) {
    auto callable=NativePairTraceAccess::make_captured_function(runtime,root,lambda,capture,captured);
    const auto fn=std::get<std::shared_ptr<Function>>(callable.data);
    fn->native=[captured,code=callback](Runtime& rt,Environment& env,const List& args) {
        arity(args,1);
        return code(rt,env,List{captured,args.front()});
    };
    return callable;
}
Value instantiate_dictionary_filter(Runtime& runtime,Environment& root,const native_pair::DictionaryFilterSource& plan,
                                    const Function::Native& callback,const Value& captured) {
    return instantiate_unary_capture(runtime,root,plan.lambda,plan.captured,callback,captured);
}
struct DictionaryFilterFrame : laxis::native::Frame {
    const Value* form;
    const native_pair::DictionaryFilterSource* plan;
    Environment* diagnostic;
    const Function::Native* callback;
};
unsigned execute_dictionary_filter(void* opaque,unsigned target,unsigned source,unsigned reserved) noexcept {
    auto& frame=*static_cast<DictionaryFilterFrame*>(opaque);
    if (frame.failure) return 1;
    auto& runtime=*frame.runtime;
    auto& root=NativePairTraceAccess::top_level(runtime);
    unsigned failed=target;
    try {
        if (target!=2 || source>1 || reserved || source!=frame.plan->collection_slot || frame.slots.size()!=3)
            throw Error("invalid generated dictionary filter site");
        if (!native_pair::canonical_filter(root))
            throw Error("compiled filter requires canonical filter binding");
        if (NativePairTraceAccess::has_call_transformer(runtime,root,frame.plan->lambda)) {
            failed=3;
            throw Error("compiled filter requires canonical fn syntax");
        }
        const auto callable=instantiate_dictionary_filter(runtime,root,*frame.plan,*frame.callback,frame.slots[1-source]);
        frame.slots[target]=NativePairTraceAccess::filter_native_unary(runtime,*frame.diagnostic,
            {frame.form,1},callable,frame.slots[source]);
        return 0;
    } catch (...) {
        frame.failure_slot=failed;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable dictionary_filter_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::GuardedTextMap)]=
        reinterpret_cast<std::uintptr_t>(&execute_dictionary_filter);
    return table;
}();
Function::Native prepare_dictionary_filter(const Function& fn,const PairProgram& program,
                                           native_pair::DictionaryFilterSource plan) {
    if (program.arity!=2 || program.slots!=3 || program.result_slot!=2 || program.dependencies ||
        !program.owned_captured_call || program.owned_predicate || program.owned_iterator || program.retained_bigint_slots)
        throw Error("invalid generated dictionary filter metadata");
    const auto& desc=*program.owned_captured_call;
    if (desc.slot!=2 || !desc.word_offset || desc.slots!=3 || desc.result_slot!=2 || desc.dependencies ||
        desc.word_offset>=program.words.size() || desc.word_count!=program.words.size()-desc.word_offset)
        throw Error("invalid generated dictionary filter child");
    const auto parts=list(plan.lambda);
    Function shape;
    shape.params={plan.captured,symbol(car(parts[1]))};
    shape.body.push_back(parts[2]);
    auto entry=seal(program);
    auto* address=static_cast<std::uint32_t*>(entry.get())+desc.word_offset;
    auto child_entry=std::shared_ptr<void>(entry,address);
    PairProgram child;
    child.arity=2;
    child.slots=desc.slots;
    child.result_slot=desc.result_slot;
    child.dependencies=desc.dependencies;
    auto callback=prepare_predicate_code(shape,child,std::move(child_entry));
    return [entry=std::move(entry),callback=std::move(callback),plan=std::move(plan),form=fn.body.front()](
            Runtime& rt,Environment& env,const List& args)->Value {
        NativePairTraceAccess::require_native_context(rt);
        arity(args,2);
        for (const auto& value:args)
            if (const auto* binding=std::get_if<std::shared_ptr<Function>>(&value.data);
                binding && *binding && (*binding)->symbol_macro)
                throw Error("symbol macro arguments are outside managed native compilation");
        std::array<Value,3> slots{args[0],args[1]};
        DictionaryFilterFrame frame{laxis::native::Frame{slots,{},std::nullopt,&rt},&form,&plan,&env,&callback};
        const auto status=reinterpret_cast<Entry>(entry.get())(&frame,&dictionary_filter_thunks);
        if (frame.failure) {
            if (frame.failure_slot==3)
                NativePairTraceAccess::native_failure_expression(rt,plan.lambda);
            else NativePairTraceAccess::native_failure_expression(rt,form);
            std::rethrow_exception(frame.failure);
        }
        if (status) throw Error("compiled dictionary filter entry failed");
        return slots[2];
    };
}
Function::Native prepare_dictionary_map_pairs(const Function& fn,const PairProgram& program) {
    using namespace native_pair;
    if (program.arity!=1 || program.slots!=3 || program.result_slot!=2 || program.dependencies ||
        !program.owned_predicate || program.owned_predicate_sibling || program.owned_iterator ||
        program.owned_captured_call || program.retained_bigint_slots)
        throw Error("invalid generated dictionary map metadata");
    const auto& desc=*program.owned_predicate;
    if (desc.slot!=1 || !desc.word_offset || desc.word_offset>=program.words.size() ||
        desc.word_count!=program.words.size()-desc.word_offset || desc.quoted_slot)
        throw Error("invalid generated dictionary map callback metadata");
    auto outer=fn.body.front();
    auto map=list(outer)[1];
    auto lambda=list(map)[1];
    const auto parts=list(lambda);
    Function shape;
    shape.params.push_back(symbol(car(parts[1])));
    shape.body.push_back(parts[2]);
    auto entry=seal(program);
    auto* address=static_cast<std::uint32_t*>(entry.get())+desc.word_offset;
    auto child_entry=std::shared_ptr<void>(entry,address);
    PairProgram child;
    child.arity=1;
    child.slots=desc.slots;
    child.result_slot=desc.result_slot;
    child.dependencies=desc.dependencies;
    auto callback=prepare_predicate_code(shape,child,std::move(child_entry));
    return VerifiedDictionaryMapPairs{&fn,[entry=std::move(entry),callback=std::move(callback),outer=std::move(outer),
            map=std::move(map),lambda=std::move(lambda)](Runtime& runtime,Environment& env,const List& args)->Value {
        NativePairTraceAccess::require_native_context(runtime);
        arity(args,1);
        if (const auto* value=std::get_if<std::shared_ptr<Function>>(&args.front().data);
            value && *value && (*value)->symbol_macro)
            throw Error("symbol macro arguments are outside managed native compilation");
        std::array<Value,3> slots{args.front()};
        DictionaryMapFrame frame{laxis::native::Frame{slots,{},std::nullopt,&runtime},
            &outer,&map,&lambda,&env,&callback};
        const auto status=reinterpret_cast<Entry>(entry.get())(&frame,&dictionary_map_thunks);
        if (frame.failure) {
            auto& root=NativePairTraceAccess::top_level(runtime);
            const auto site=frame.failure_slot.value();
            const auto constructor=site==2;
            const auto* form=constructor ? &outer : site==3 ? &lambda : &map;
            const bool canonical=constructor ? canonical_dictionary_call(root,DictionaryCall::FromPairs) : canonical_map(root);
            if (!canonical || site==3) {
                NativePairTraceAccess::native_failure_expression(runtime,*form);
                std::rethrow_exception(frame.failure);
            }
            const auto callee=std::get<std::shared_ptr<Function>>(root.get(symbol(car(*form))).data);
            const Value* path[]{&outer,&map};
            NativePairTraceAccess::raise(runtime,env,std::span(path,constructor?1:2),*callee,frame.failure);
        }
        if (status) throw Error("compiled dictionary map entry failed");
        return slots[2];
    }};
}
struct VerifiedTextMap {
    const Function* owner;
    std::shared_ptr<void> mapping;
    Value outer,map,decode;
    unsigned arity;
    Value operator()(Runtime& runtime,Environment& current,const List& arguments) const {
        NativePairTraceAccess::require_native_context(runtime);
        auto& root=NativePairTraceAccess::top_level(runtime);
        std::vector<Value> slots(arguments.begin(),arguments.end());
        for (const auto& value:slots) {
            const auto* fn=std::get_if<std::shared_ptr<Function>>(&value.data);
            if (fn && *fn && (*fn)->symbol_macro)
                throw Error("symbol macro arguments are outside managed native compilation");
        }
        slots.resize(arity+3);
        laxis::native::TextMapFrame frame{laxis::native::Frame{
            slots,{},laxis::native::verified_text_map_frame_marker,&runtime},&outer,&map,&decode,&current,arity};
        const auto code=reinterpret_cast<Entry>(mapping.get())(&frame,&thunks);
        if (frame.failure) {
            const Value* path[]{&outer,&map,&decode};
            const auto site=frame.failure_slot.value();
            const auto n=site==arity ? 3u : site==arity+1 ? 2u : 1u;
            const auto* head=path[n-1];
            const auto operation=symbol(car(*head));
            const bool canonical=n==3 ? native_pair::canonical_text_to_codepoints(root) :
                n==2 ? native_pair::canonical_map(root) : native_pair::canonical_codepoints_to_text(root);
            if (!canonical) {
                NativePairTraceAccess::native_failure_expression(runtime,*head);
                std::rethrow_exception(frame.failure);
            }
            const auto callee=std::get<std::shared_ptr<Function>>(root.get(operation).data);
            NativePairTraceAccess::raise(runtime,current,std::span(path,n),*callee,frame.failure);
        }
        if (code) throw Error("native text map entry failed");
        return slots[arity+2];
    }
};
Function::Native prepare_text_map(const Function& fn,const PairProgram& program) {
    if (program.arity!=fn.params.size() || program.slots!=program.arity+3 ||
        program.result_slot!=program.arity+2 || program.dependencies)
        throw Error("invalid verified native text map metadata");
    const auto outer=fn.body.front();
    const auto map=list(outer)[1];
    const auto decode=list(map)[2];
    return VerifiedTextMap{&fn,seal(program),outer,map,decode,program.arity};
}
struct LexicalPairLoopFrame final : laxis::native::Frame {
    const native_pair::LexicalPairLoop* plan;
};
unsigned require_lexical_pair_loop_site(void* opaque,unsigned site) noexcept {
    using namespace native_pair;
    auto& frame=*static_cast<LexicalPairLoopFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        const auto& root=NativePairTraceAccess::top_level(*frame.runtime);
        const auto guard=[&](const char* name,Primitive primitive) {
            (void)root.get(name); // Preserve the actual unbound-symbol condition.
            if (!bindings_match(root,mask(primitive)))
                throw Error(std::string("compiled loop requires canonical ")+name+" binding");
        };
        switch (site) {
        case LoopSyntax:
            require_unshadowed_managed_syntax(root,"loop","compiled loop requires unshadowed lexical syntax");
            break;
        case LoopTestGuard:
            if (frame.plan->stop_at_non_pair) guard("cons?",Primitive::IsCons);
            else guard("not",Primitive::LogicalNot);
            break;
        case LoopPredicateGuard:
            guard("null?",Primitive::IsNull);
            break;
        case LoopAdvanceGuard:
            if (frame.plan->take_cdr) guard("cdr",Primitive::Cdr);
            else guard("car",Primitive::Car);
            break;
        default: throw Error("invalid generated lexical loop guard");
        }
        return 0;
    } catch (...) {
        frame.failure_slot=site;
        frame.failure=std::current_exception();
        return 1;
    }
}
unsigned copy_lexical_pair_loop_cursor(void* opaque,unsigned out,unsigned input) noexcept {
    using namespace native_pair;
    auto& frame=*static_cast<LexicalPairLoopFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (out!=LoopCursor || (input!=LoopInput && input!=LoopNext))
            throw Error("invalid generated lexical loop assignment");
        if (symbol_transformer(frame.slots[input]))
            throw Error("compiled loop requires a non-transforming lexical local");
        return laxis_rt_copy_v1(opaque,out,input);
    } catch (...) {
        frame.failure_slot=out;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable lexical_pair_loop_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::TailGuard)]=
        reinterpret_cast<std::uintptr_t>(&require_lexical_pair_loop_site);
    table[static_cast<unsigned>(laxis::native::PairThunk::Copy)]=
        reinterpret_cast<std::uintptr_t>(&copy_lexical_pair_loop_cursor);
    return table;
}();

Function::Native prepare_lexical_pair_loop(const PairProgram& program,native_pair::LexicalPairLoop plan) {
    using namespace native_pair;
    if (program.arity!=1 || program.slots!=LoopSlots || program.result_slot!=LoopCursor ||
        program.dependencies)
        throw Error("invalid generated lexical loop metadata");
    return [mapping=seal(program),plan=std::move(plan)](
            Runtime& rt,Environment& env,const List& arguments)->Value {
        NativePairTraceAccess::require_native_context(rt);
        arity(arguments,1);
        auto& root=NativePairTraceAccess::top_level(rt);
        require_managed_let_syntax(root);
        std::array<Value,LoopSlots> slots;
        slots[LoopInput]=arguments.front();
        LexicalPairLoopFrame frame{laxis::native::Frame{slots,{},{},&rt},&plan};
        const auto status=reinterpret_cast<Entry>(mapping.get())(&frame,&lexical_pair_loop_thunks);
        if (frame.failure) {
            switch (frame.failure_slot.value_or(LoopSlots)) {
            case LoopSyntax: {
                const std::array path{plan.lexical,plan.loop};
                NativePairTraceAccess::raise_native_multicall(rt,env,path,frame.failure);
            }
            case LoopCursor: {
                const std::array path{plan.lexical,plan.loop,plan.assignment};
                NativePairTraceAccess::raise_native_multicall(rt,env,path,frame.failure);
            }
            case LoopTestGuard: {
                const std::array path{plan.lexical,plan.loop,plan.test,car(plan.test)};
                NativePairTraceAccess::raise_native_multicall(rt,env,path,frame.failure);
            }
            case LoopPredicateGuard: {
                const std::array path{plan.lexical,plan.loop,plan.test,plan.test_primitive,car(plan.test_primitive)};
                NativePairTraceAccess::raise_native_multicall(rt,env,path,frame.failure);
            }
            case LoopAdvanceGuard: {
                const std::array path{plan.lexical,plan.loop,plan.assignment,plan.advance,car(plan.advance)};
                NativePairTraceAccess::raise_native_multicall(rt,env,path,frame.failure);
            }
            case LoopNext: {
                const auto fn=std::get<std::shared_ptr<Function>>(root.get(
                    plan.take_cdr ? "cdr" : "car").data);
                const std::array path{&plan.lexical,&plan.loop,&plan.assignment,&plan.advance};
                NativePairTraceAccess::raise(rt,env,path,*fn,frame.failure);
            }
            default: std::rethrow_exception(frame.failure);
            }
        }
        if (status) throw Error("native lexical loop entry failed");
        return std::move(slots[LoopCursor]);
    };
}

struct PrivateForwardFrame final : laxis::native::MultiCallFrame {
    const std::string* name;
    const std::weak_ptr<Function>* member;
    bool predicate;
};

using ForwardLeaf=decltype(prepare_forward_guard(std::declval<const Function&>(),
    std::declval<const PairProgram&>(),std::declval<native_pair::ForwardGuardPlan>()));

using CondLeaf=decltype(prepare_native<false,false,false,false,false,false,false,false,
    false,false,false,false,false,native_pair::ObjectCall::Identity,false,true>(
    std::declval<const Function&>(),std::declval<const PairProgram&>()));

bool is_private_forward_leaf(const Function& fn,const Environment& root,bool predicate) {
    return (predicate ? fn.native.target<CondLeaf>()!=nullptr : fn.native.target<ForwardLeaf>()!=nullptr) &&
           is_verified_untyped_pair_rank_below(fn,root,1,1);
}

Value private_forward_binding(Runtime& rt,const std::string& name,const std::weak_ptr<Function>& linked,bool predicate=false) {
    auto& root=NativePairTraceAccess::top_level(rt);
    auto binding=root.get(name);
    const auto* live=std::get_if<std::shared_ptr<Function>>(&binding.data);
    const auto member=linked.lock();
    if (!live || !member || *live!=member || !is_private_forward_leaf(*member,root,predicate))
        throw Error("compiled private call requires original verified module member: "+name);
    return binding;
}

unsigned capture_private_forward_member(void* opaque,unsigned target,unsigned count) noexcept {
    using namespace native_pair;
    auto& frame=*static_cast<PrivateForwardFrame*>(opaque);
    if (frame.failure) return 1;
    const bool inner=target==PrivateForwardInner;
    const auto& path=frame.calls[inner || frame.predicate ? 0u : 1u].path;
    try {
        if ((target!=PrivateForwardInner && (target!=PrivateForwardOuter || frame.predicate)) || count!=1)
            throw Error("invalid generated private native call site");
        frame.slots[target]=private_forward_binding(*frame.runtime,*frame.name,*frame.member,frame.predicate);
        if (target==PrivateForwardInner && symbol_transformer(frame.slots[PrivateForwardArgument]))
            throw Error("compiled private call requires an ordinary argument");
        return 0;
    } catch (...) {
        try {
            const auto failure=std::current_exception();
            const auto head=car(path.back());
            if (inner) {
                const std::array scoped{path.front(),path.back(),head};
                NativePairTraceAccess::raise_native_multicall(*frame.runtime,*frame.diagnostic_env,scoped,failure);
            }
            const std::array scoped{path.front(),head};
            NativePairTraceAccess::raise_native_multicall(*frame.runtime,*frame.diagnostic_env,scoped,failure);
        } catch (...) {
            frame.failure_slot=target;
            frame.failure=std::current_exception();
            return 1;
        }
    }
}
const AddressTable private_forward_thunks=[] {
    auto table=multicall_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::CaptureVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&capture_private_forward_member);
    return table;
}();

struct VerifiedPrivateForwardImport {
    std::shared_ptr<void> mapping;
    const Function* owner;
    std::string name;
    std::array<laxis::native::CallSite,2> sites;
    std::weak_ptr<Function> member;
    unsigned slot_count;
    bool predicate;

    template<unsigned Capacity>
    Value invoke(Runtime& rt,Environment& env,const List& arguments) const {
        using namespace native_pair;
        std::array<Value,Capacity> slots;
        slots[PrivateForwardArgument]=arguments.front();
        const auto active_slots=std::span(slots).first(slot_count);
        const auto active_sites=std::span(sites).first(predicate ? 1u : 2u);
        PrivateForwardFrame frame{
            laxis::native::MultiCallFrame{laxis::native::CrossCallFrame{
                laxis::native::SelfTailFrame{laxis::native::Frame{
                    active_slots,{},laxis::native::verified_multicall_frame_marker,&rt},owner},
                nullptr,nullptr,&env,0,1},active_sites},&name,&member,predicate};
        const auto status=reinterpret_cast<Entry>(mapping.get())(&frame,&private_forward_thunks);
        if (frame.failure) std::rethrow_exception(frame.failure);
        if (status) throw Error("native private forward call entry failed");
        return std::move(slots[PrivateForwardOuter]);
    }
    Value operator()(Runtime& rt,Environment& env,const List& arguments) const {
        using namespace native_pair;
        NativePairTraceAccess::require_native_context(rt);
        arity(arguments,1);
        return predicate ? invoke<PrivateForwardSlots+2>(rt,env,arguments)
                         : invoke<PrivateForwardSlots>(rt,env,arguments);
    }
};

Function::Native prepare_private_forward_import(const Function& fn,const PairProgram& program,
                                                native_pair::PrivateForwardImport plan) {
    using namespace native_pair;
    auto slots=static_cast<unsigned>(PrivateForwardSlots);
    if (plan.predicate_branches) {
        slots+=!std::holds_alternative<Symbol>(plan.predicate_branches->first.data);
        slots+=!std::holds_alternative<Symbol>(plan.predicate_branches->second.data);
    }
    if (program.arity!=1 || program.slots!=slots ||
        program.result_slot!=PrivateForwardOuter || program.dependencies)
        throw Error("invalid generated private forward call metadata");
    return VerifiedPrivateForwardImport{seal(program),&fn,std::move(plan.name),
        {{{PrivateForwardInner,1,{plan.outer,plan.inner}},{PrivateForwardOuter,1,{plan.outer}}}},{},
        slots,bool(plan.predicate_branches)};
}

template<class Verify>
std::weak_ptr<Function> link_private_native_member(const std::string& name,const Environment& staged,
        std::span<const std::shared_ptr<Function>> members,Verify verify) {
    const auto bound=staged.bindings.find(name);
    const auto* target=bound==staged.bindings.end() ? nullptr
        : std::get_if<std::shared_ptr<Function>>(&bound->second.data);
    if (!target || !*target || (*target)->debug_name!=name ||
        std::find(members.begin(),members.end(),*target)==members.end() || !verify(**target))
        throw Error("compiled private call requires verified leaf in the same artifact: "+name);
    return *target;
}
std::weak_ptr<Function> link_private_forward_member(const std::string& name,const Environment& root,
        const Environment& staged,std::span<const std::shared_ptr<Function>> members,bool predicate=false) {
    return link_private_native_member(name,staged,members,[&](const Function& target) {
        return is_private_forward_leaf(target,root,predicate);
    });
}

bool is_scoped_pending_action(const Function& fn,const Environment& root) {
    if (is_verified_nullary_pair_leaf_callable(fn,root)) return true;
    if (!fn.params.empty() || !is_verified_pair_callable(fn,root)) return false;
    const auto* rank=import_rank(fn.native,fn);
    if (!rank || *rank!=1 || !is_list(fn.body.front())) return false;
    const auto body=list(fn.body.front());
    return body.size()==2 && body.front()==Value(Symbol{"make-promise"}) &&
           native_pair::literal_owned_nullary_action(body[1]);
}

struct BundledForceEntry {
    std::shared_ptr<Function> source;
    Pair body;
    Function::Native native;
};
struct BundledForceScope {
    Environment* library;
    std::array<BundledForceEntry,4> entries;

    const BundledForceEntry& entry(std::string_view name) const {
        for (const auto& member:entries)
            if (member.source && member.source->debug_name==name) return member;
        throw Error("not an original bundled Force dependency");
    }
    const BundledForceEntry& capture(const std::string& name,unsigned arity) const {
        const auto binding=library->get(name);
        const auto* live=std::get_if<std::shared_ptr<Function>>(&binding.data);
        const auto& member=entry(name);
        const auto& source=*member.source;
        if (!live || *live!=member.source || !member.native || source.closure!=library ||
            source.replacement || source.native || source.macro || source.operative || source.symbol_macro ||
            source.generic || source.evaluates_code || source.evaluates_in_closure || source.applies_function ||
            source.calls_function || !source.rest_parameter.empty() || source.params.size()!=arity ||
            source.body.size()!=1 || !std::holds_alternative<Pair>(source.body.front().data) ||
            std::get<Pair>(source.body.front().data)!=member.body)
            throw Error("bundled Force dependency lost its original binding identity: "+name);
        return member;
    }
};
using WikiRootMembers=std::array<std::weak_ptr<Function>,native_pair::wiki_root_members.size()>;
bool is_wiki_root_member(const Function&,const Environment&,std::size_t);
#ifdef LAXIS_PORT_AOT
bool is_scoped_wiki_lookup(const Function& function,const Environment& root,
                           std::string_view name,unsigned arity) {
    constexpr auto& members=native_pair::wiki_root_members;
    constexpr auto result=std::find_if(members.begin(),members.end(),[](const auto& member) {
        return member.first=="%wiki-result";
    });
    static_assert(result!=members.end());
    return name==result->first && arity==result->second &&
        is_wiki_root_member(function,root,static_cast<std::size_t>(result-members.begin()));
}
#endif

bool canonical_wiki_builtin(const Environment& root,std::string_view name) {
    using namespace native_pair;
    if (name=="for/list") return canonical_literal_sequence(root,LiteralSequenceCall::ForList);
    if (name=="map" || name=="sequence-map" || name=="sequence-partial-map") return canonical_map(root);
    if (name=="parallel-limit") {
        const auto value=root.get("parallel-limit");
        const auto* fn=std::get_if<std::shared_ptr<Function>>(&value.data);
        return fn && *fn && (*fn)->body.empty() && !(*fn)->replacement &&
            (*fn)->native.target<ParallelLimitEntry>();
    }
    if (name=="filter" || name=="sequence-filter") return canonical_filter(root);
    if (name=="sorted-set") return canonical_sorted_set(root,SortedSetOperation::Make);
    if (name=="funcall") return canonical_forwarding_call(root,ForwardingCall::Funcall);
    if (name=="eval") return canonical_eval(root);
    if (name=="apply") return canonical_forwarding_call(root,ForwardingCall::Apply);
    if (name=="reduce") return canonical_literal_sequence(root,LiteralSequenceCall::Reduce);
    if (name=="dictionary-from-pairs") return canonical_dictionary_call(root,DictionaryCall::FromPairs);
    if (name=="text->codepoints") return canonical_text_to_codepoints(root);
    if (name=="macroexpand-all") return canonical_macroexpand_all(root);
    if (name=="native-ir" || name=="native-emit-ir") return canonical_native_ir(root,name=="native-emit-ir");
    if (name=="ex-message") return canonical_condition_call(root,ConditionCall::Message);
    if (name=="text+") return canonical_text_plus(root);
    if (name=="text-prefix?") return canonical_text_search(root,TextSearch::Prefix);
    return false;
}

#ifdef LAXIS_PORT_AOT
bool original_alien_dispatch_member(const Function& owner, const Value& source) {
    const auto forms=list(source);
    if (owner.debug_name!=symbol(forms[1]) || owner.replacement) return false;
    const auto params=list(forms[2]);
    if (params.size()!=owner.params.size()) return false;
    for (std::size_t n=0;n<params.size();++n)
        if (symbol(params[n])!=owner.params[n]) return false;
    return std::equal(owner.body.begin(),owner.body.end(),forms.begin()+3,forms.end());
}
const Value& original_control_capture_definition() {
    static const auto source=read_one(R"LAXIS(
        (defn control-capture (continuation)
            (new ControlProcedure
                (fn (arguments ignored handlers)
                    (if (= (length arguments) 1) (funcall continuation (car arguments))
                        (error "Continuation requires one argument"))))))LAXIS");
    return source;
}
const Value& original_control_capture_lambda() {
    static const auto lambda=list(list(original_control_capture_definition())[3])[2];
    return lambda;
}
const Value& original_meta_coroutine_driver_definition() {
    static const auto source=read_one(R"LAXIS(
        (defn meta-coroutine-driver (step)
            (let ((state step) (done false))
                (fn ()
                    (if done (list 'done unit)
                        (let ((result (funcall state)))
                            (if (eq? (car result) 'yield)
                                (do (set state (at result 2)) (list 'yield (at result 1)))
                                (do (set done true) (list 'done (at result 1))))))))))LAXIS");
    return source;
}
const Value& original_meta_coroutine_driver_lambda() {
    static const auto lambda=list(list(original_meta_coroutine_driver_definition())[3])[2];
    return lambda;
}
const Value& original_meta_coroutine_transition_definition() {
    static const auto source=read_one(R"LAXIS(
(defn meta-coroutine (initial transition)
    (let ((state initial) (done false))
        (fn (input)
            (if done (list false unit)
                (let ((step (funcall transition state input)))
                    (do (set state (at step 1)) (set done (not (car step))) (list (car step) (at step 2)))))))))LAXIS");
    return source;
}
const Value& original_meta_coroutine_transition_lambda() {
    static const auto lambda=list(list(original_meta_coroutine_transition_definition())[3])[2];
    return lambda;
}
enum class MetaCoroutineCallback { None, Step, Transition };
MetaCoroutineCallback original_meta_coroutine_callback_owner(const Function& owner) {
    if (owner.debug_name=="meta-coroutine-driver" &&
        original_alien_dispatch_member(owner,original_meta_coroutine_driver_definition()))
        return MetaCoroutineCallback::Step;
    if (owner.debug_name=="meta-coroutine" &&
        original_alien_dispatch_member(owner,original_meta_coroutine_transition_definition()))
        return MetaCoroutineCallback::Transition;
    return MetaCoroutineCallback::None;
}
bool original_meta_coroutine_callback_site(MetaCoroutineCallback policy,const Value& call,unsigned count) {
    static const auto resume=read_one("(funcall state)");
    static const auto transition=read_one("(funcall transition state input)");
    return (policy==MetaCoroutineCallback::Step && count==0 && call==resume) ||
        (policy==MetaCoroutineCallback::Transition && count==2 && call==transition);
}
bool original_control_callback_owner(const Function& owner) {
    if (owner.debug_name!="control-call" && owner.debug_name!="control-perform") return false;
    static const auto call=read_one(R"LAXIS(
        (defn control-call (procedure arguments continuation handlers)
            (if (instance? procedure ControlProcedure)
                (funcall (slot procedure 'implementation) arguments continuation handlers)
                (funcall continuation (apply procedure arguments)))))LAXIS");
    static const auto perform=read_one(R"LAXIS(
        (defn control-perform (handlers name payload continuation)
            (let ((handler (meta-assoc name handlers)))
                (if (null? handler) (error (text+ "Unhandled control effect: " name))
                    (funcall (at handler 1) payload continuation)))))LAXIS");
    return original_alien_dispatch_member(owner,owner.debug_name=="control-call" ? call : perform);
}
bool original_control_callback_site(const Function& owner,const Value& call,bool capture) {
    static const auto dispatch=read_one("(funcall (slot procedure 'implementation) arguments continuation handlers)");
    static const auto continuation=read_one("(funcall continuation (apply procedure arguments))");
    static const auto apply=read_one("(apply procedure arguments)");
    static const auto effect=read_one("(funcall (at handler 1) payload continuation)");
    static const auto resume=read_one("(funcall continuation (car arguments))");
    if (owner.debug_name=="control-call")
        return original_control_callback_owner(owner) && (call==dispatch || call==continuation || call==apply);
    if (owner.debug_name=="control-perform")
        return original_control_callback_owner(owner) && call==effect;
    // Canonical outer owner, exact lambda, and native mapping were checked
    // when the owned captured continuation frame opted into this policy.
    return capture && call==resume;
}
bool original_studio_live_candidate_owner(const Function& owner) {
    static const auto declaration=read_one(R"LAXIS((defn ide-live-candidate ()
  (let ((paths (if (member? ide-live-modules (host-files)) (read (host-read ide-live-modules)) nil)))
    (if (if (list? paths) (sequence-all? ide-live-module? paths) false)
      (apply text+ (cons (host-read ide-live-entry) (map (fn (path) (text+ "\n" (host-read path) "\n")) paths)))
      (error "Live module manifest must list existing ide/modules/*.lisp paths")))))LAXIS");
    return original_alien_dispatch_member(owner,declaration);
}
bool original_studio_final_dispatch_owner(const Function& owner) {
    return original_alien_dispatch_member(owner,laxis::native::artifact::original_studio_final_dispatch());
}
bool original_assistant_optimized_owner(const Function& owner) {
    return original_alien_dispatch_member(owner,laxis::native::artifact::original_assistant_develop_optimized());
}
bool original_studio_live_activate_owner(const Function& owner) {
    return original_alien_dispatch_member(owner,laxis::native::artifact::original_studio_live_activate());
}
bool original_studio_ui_dispatch_owner(const Function& owner) {
    return original_alien_dispatch_member(owner,laxis::native::artifact::original_studio_dispatch_ui());
}
bool original_alien_session_result_owner(const Function& owner) {
    return original_alien_dispatch_member(owner,laxis::native::artifact::original_alien_session_result()) ||
        original_alien_dispatch_member(owner,laxis::native::artifact::scoped_alien_ordinary_result());
}
bool checked_alien_travel_call(const Function* owner,std::string_view name,unsigned arity) {
    return owner && name=="alien-travel-command" && arity==9 && original_alien_session_result_owner(*owner);
}
bool original_studio_bootstrap_compile(const Function& owner) {
    if (owner.debug_name!="bootstrap-compile" || owner.params.size()!=1 || owner.params.front()!="form") return false;
    static const auto body=list(read_one(R"LAXIS(((try
        (let ((ir (native-ir form)))
            (list true (at ir 3) (native-emit-ir ir)))
        (catch error condition (list false (ex-message condition) "")))))LAXIS"));
    return owner.body==body;
}
const Value& original_studio_source_list_append() {
    static const auto expression=read_one(R"LAXIS((apply append (cons nil (map (fn (name)
                    (let ((r (ps-read-in (text+ prefix (ps-module-relative-path name)) files)))
                      (if (car r) (map (fn (source) (text+ prefix source)) (ps-field (at r 1) 'sources nil)) nil)))
                    (ps-field doc 'modules nil)))))LAXIS");
    return expression;
}
const Value& original_studio_build_prelude_reduce() {
    static const auto expression=read_one(R"LAXIS((reduce append (map (fn (d) (at (car (filter (fn (s) (eq? (car s) (car d))) stamps)) 2)) (at record 3)) nil))LAXIS");
    return expression;
}
const Value& original_studio_test_host_call() {
    static const auto expression=read_one("(host-test (append prelude (ps-named-sources (list path))))");
    return expression;
}
bool original_studio_test_items(const Function& owner) {
    if (owner.debug_name!="agent-test-items" || owner.body.size()!=1) return false;
    static const auto declaration=list(read_one(R"LAXIS((defn agent-test-items (paths prelude done total results)
    (if (null? paths) (reverse results)
        (let ((path (car paths)))
            (host-progress (kit-line "LIVE PHASE" (text+ "TEST " path)))
            (let ((result (if (member? path (project-files)) (host-test (append prelude (ps-named-sources (list path)))) (list false "Missing test file" 0))))
                (host-progress (text+ (kit-line (if (car result) "PASS" "FAIL") path) (kit-progress (+ done 1) total)))
                (agent-test-items (cdr paths) prelude (+ done 1) total (cons result results)))))))LAXIS"));
    static const auto params=std::vector<std::string>{"paths","prelude","done","total","results"};
    return owner.params==params && owner.body.front()==declaration[3];
}
bool original_studio_task_core(const Function& owner) {
    if (owner.debug_name!="agent-task-core" || owner.body.size()!=1) return false;
    static const auto declaration=list(read_one(R"LAXIS((defn agent-task-core (name action target selected-profile)
    (if (not (member? selected-profile '("Debug" "Release"))) (list false "Invalid profile")
        (do (host-set-project name) (set project name) (set project-prefix (text+ "projects/" name "/"))
            (set profile (if (eq? selected-profile "Debug") 'Debug 'Release))
            (if (member? action '("build" "rebuild" "test" "test-file")) (agent-manifest-task action target)
                (if (member? action '("run" "run-mixed"))
                    (let ((path (project-path target)))
                        (if (member? path (project-files)) (let ((result (host-test (ps-named-sources (list path))))) (list (car result) (at result 1))) (list false "Source file not found")))
                    (list false "Unknown IDE task")))))))LAXIS"));
    static const auto params=std::vector<std::string>{"name","action","target","selected-profile"};
    return owner.params==params && owner.body.front()==declaration[3];
}
const Value& original_studio_task_host_call() {
    static const auto expression=read_one("(host-test (ps-named-sources (list path)))");
    return expression;
}
bool original_studio_run_one_test(const Function& owner) {
    if (owner.debug_name!="run-one-test" || owner.body.size()!=1) return false;
    static const auto declaration=list(read_one(R"LAXIS((defn run-one-test (path)
    (if (member? path (project-files))
        (let ((r (host-test (list (list path (host-read path))))))
            (set test-output (text+ (if (car r) "PASS " "FAIL ") path "\n" (at r 1))) (set panel "Tests") (set status (if (car r) "Test passed" "Test failed")))
        (set status "Test file not found"))))LAXIS"));
    static const auto params=std::vector<std::string>{"path"};
    return owner.params==params && owner.body.front()==declaration[3];
}
const Value& original_studio_run_one_test_host_call() {
    static const auto expression=read_one("(host-test (list (list path (host-read path))))");
    return expression;
}
const Value& original_studio_test_render_apply() {
    static const auto expression=read_one(R"LAXIS((apply text+ (map (fn (path result) (text+ (if (car result) "PASS " "FAIL ") path "\n" (at result 1) "\n")) paths results)))LAXIS");
    return expression;
}
bool original_studio_text_render_apply(const Value& expression) {
    if (expression==original_studio_test_render_apply()) return true;
    static const auto node=read_one(R"LAXIS((apply text+ (cons "" (map (fn (child) (text+ "\n" (ld-indent (+ depth 1)) (ld-format-node child (+ depth 1)))) (ld-children n)))))LAXIS");
    static const auto document=read_one(R"LAXIS((apply text+ (cons "" (map (fn (s) (text+ "\n  (" (car s) "\n    " (if (eq? (car s) 'styles) (text+ (at s 1)) (ld-format-node (at s 1) 2)) ")")) (cdr doc)))))LAXIS");
    static const auto project_bundle=read_one(R"LAXIS((apply text+ (cons "" (map (fn (p) (text+ (host-read p) "\n")) paths))))LAXIS");
    static const auto git_diff_lines=read_one(R"LAXIS((apply text+ (cons "" (map (fn (line) (text+ line "\n")) lines))))LAXIS");
    return expression==node || expression==document || expression==project_bundle || expression==git_diff_lines;
}
const Value& original_studio_fingerprint_body() {
    static const auto body=read_one(R"LAXIS((host-content-id (append (list "native-lisp-v20" (text+ profile) (host-read (car record))) (map host-read (at record 2)) previous)))LAXIS");
    return body;
}
bool original_studio_fingerprint(const Function& owner) {
    return owner.debug_name=="ps-fingerprint" && owner.params.size()==2 &&
           owner.params[0]=="record" && owner.params[1]=="previous" && owner.body.size()==1 && owner.body.front()==original_studio_fingerprint_body();
}
const Value& original_studio_fingerprint_map() {
    static const auto expression=read_one("(map host-read (at record 2))");
    return expression;
}
bool original_studio_assembly_form(const Function& owner) {
    if (owner.debug_name!="assembly-form" || owner.params!=std::vector<std::string>{"path","form","index"}) return false;
    static const auto body=list(read_one(R"LAXIS((    (host-progress (kit-line "LIVE PHASE" (text+ "ASSEMBLY " path " form " index)))
    (let ((r (bootstrap-compile (read form))))
        (if (at r 0)
            (list true (host-write-assembly path index (at r 2)))
            (list false (text+ "Native unsupported: form " index " — " (at r 1)))))))LAXIS"));
    return owner.body==body;
}
bool original_studio_debug_start(const Function& owner) {
    if (owner.debug_name!="debug-start" || !owner.params.empty() || owner.body.size()!=1) return false;
    static const auto declaration=list(read_one(R"LAXIS((defn debug-start ()
    (let ((parsed (host-forms buffer)))
        (set panel "Debug")
        (set debug-paused false)
        (if (at parsed 0)
            (do (host-debug-reset) (set debug-forms (at parsed 1)) (set debug-index 0) (set debug-active (not (null? debug-forms))) (set debug-log "New isolated debug session. No function-level stepping.") (set debug-timings nil))
            (do (set debug-active false) (set debug-log (at parsed 1)))))))LAXIS"));
    return owner.body.front()==declaration[3];
}
bool original_studio_parse_source(const Function& owner) {
    if (owner.debug_name!="ps-parse-source" || owner.params!=std::vector<std::string>{"p"}) return false;
    static const auto body=list(read_one(R"LAXIS(((host-clear-assembly p)
      (let ((r (host-forms (host-read p))))
        (if (car r) (list p true (list (list false "Interpreter only (profile)"))) (list p false (at r 1))))))LAXIS"));
    return owner.body==body;
}
bool original_studio_test_mode(const Function& owner) {
    return owner.debug_name=="run-tests-mode" && owner.params==std::vector<std::string>{"mixed"} &&
        owner.body.size()==1 && owner.body.front()==list(native_pair::original_studio_run_tests_definition()).at(3);
}
const Value& original_studio_test_mode_host_call() {
    static const auto expression=read_one("(host-test (list (list p (host-read p))) mixed)");
    return expression;
}
const Value& original_studio_test_mode_lambda() {
    static const auto expression=read_one("(fn (p) (list p (host-test (list (list p (host-read p))) mixed)))");
    return expression;
}
bool original_studio_test_mode_callback(const Function& owner) {
    static const auto forms=list(cdr(cdr(original_studio_test_mode_lambda())));
    return owner.params==std::vector<std::string>{"p"} && owner.body==forms;
}
bool original_studio_test_plan(const Function& owner) {
    if (owner.debug_name!="ps-test-plan" || owner.params!=std::vector<std::string>{"root"} || owner.body.size()!=1)
        return false;
    static const auto original=list(read_one(R"LAXIS((defn ps-test-plan (root)
  (let ((r (ps-plan root)))
    (if (car r)
      (let ((record (car (reverse (at r 1)))))
        (let ((paths (ps-test-paths root (at record 1))) (prelude (ps-test-prelude (at r 1))))
          (let ((results (map (fn (p) (if (member? p (host-files)) (host-test (append prelude (ps-named-sources (list p)))) (list false "Missing test" 0))) paths)))
            (set test-output (ps-test-result-lines paths results))
            (set status (text+ (length (filter car results)) "/" (length results) " configured tests passed")) (set panel "Tests") (set bottom-visible true))))
      (set status (at r 1))))))LAXIS"));
    return owner.body.front()==original[3];
}
const Value& original_studio_test_plan_lambda() {
    static const auto original=read_one(R"LAXIS((fn (p) (if (member? p (host-files)) (host-test (append prelude (ps-named-sources (list p)))) (list false "Missing test" 0))))LAXIS");
    return original;
}
bool original_studio_test_plan_callback(const Function& owner) {
    static const auto body=list(cdr(cdr(original_studio_test_plan_lambda())));
    return owner.params==std::vector<std::string>{"p"} && owner.body==body;
}
const Value& original_studio_test_plan_host_call() {
    static const auto original=read_one("(host-test (append prelude (ps-named-sources (list p))))");
    return original;
}
bool original_studio_clean(const Function& owner) {
    if (owner.debug_name!="ps-clean" || owner.params.size()!=1 ||
        owner.params.front()!="path" || owner.body.size()!=1) return false;
    static const auto body=read_one(R"LAXIS((let ((plan (ps-plan path))) (if (car plan)
    (do (map (fn (r) (map (fn (p) (host-clear-assembly p) (host-write (ps-cache-path p) "")) (at r 2))) (at plan 1)) (set status "Build artifacts cleaned")) (set status (at plan 1)))))LAXIS");
    return owner.body.front()==body;
}
const Value& original_studio_clean_lambda() {
    static const auto body=read_one("(fn (p) (host-clear-assembly p) (host-write (ps-cache-path p) \"\"))");
    return body;
}
bool original_studio_clean_callback(const Function& owner) {
    static const auto body=cdr(cdr(original_studio_clean_lambda()));
    static const auto forms=list(body);
    return owner.params.size()==1 && owner.params.front()=="p" && owner.body==forms;
}
// These exact Studio calls are nonfinal function-body items. The
// interpreter evaluates each in a fresh source trace, not as a tail call.
bool original_studio_save_body(const Function& owner) {
    if (!owner.params.empty() || owner.body.size()!=2) return false;
    if (owner.debug_name=="save-buffer") {
        static const auto body=list(read_one(R"LAXIS(((host-write active buffer)
            (set status (text+ "Saved " active))))LAXIS"));
        return owner.body==body;
    }
    if (owner.debug_name=="save-all") {
        static const auto body=list(read_one(R"LAXIS(((save-buffer)
            (set status (text+ "Saved all " (length tabs) " open tabs (other tabs autosaved)"))))LAXIS"));
        return owner.body==body;
    }
    return false;
}
bool original_studio_save_item(const Function* owner,const List& path) {
    return owner && path.size()==1 && original_studio_save_body(*owner) && path.front()==owner->body.front();
}

// The preserved encoder emits the original Assistant object's outer concat as
// a named call. Authenticate that exact source site, not arbitrary name calls.
// The callback's own concat already uses the normal checked builtin ABI.
bool original_assistant_object_concat(const List& path) {
    static const Value expression=read_one(R"LAXIS(
    (text+ "{" (assistant-join (map (fn (field) (text+ (assistant-json-string gateway (car field)) ":" (at field 1))) fields) ",") "}")
    )LAXIS");
    return !path.empty() && path.front()==expression &&
        (path.size()==1 || (path.size()==2 && path.back()==Value(Symbol{"text+"})));
}
#endif

#ifdef LAXIS_PORT_AOT
bool verified_studio_bootstrap_callable(const Function& function,const Environment& lexical);
#endif
struct VerifiedLexicalControl;
struct SequenceRecursionScope {
    Runtime* runtime;
    std::shared_ptr<Function> owner;
    const NativePairTraceAccess::IsolatedSequenceCallback* rebind;
#ifdef LAXIS_PORT_AOT
    std::shared_ptr<const void> prepared_leaves;
#endif
};
std::shared_ptr<Function> authenticate_sequence_clone(const VerifiedLexicalControl&,const Function&,
    Runtime&,const Value&);
Value invoke_sequence_worker(const VerifiedLexicalControl&,const SequenceRecursionScope&,
    Environment&,std::span<const Value>,const List&);
std::shared_ptr<Function> verified_sequence_member(Environment&,std::string_view);
Value invoke_sequence_partition(const SequenceRecursionScope&,Environment&,std::span<const Value>,
    const Function&,const List&);

struct OwnedClosureProgram {
    std::shared_ptr<void> mapping;
    std::vector<native_pair::LexicalControlSite> sites;
    std::vector<native_pair::LexicalControlPlan::Callback> closures;
    std::vector<std::pair<unsigned,Value>> literals;
    std::vector<Entry> entries;
    std::vector<std::vector<std::pair<std::string,unsigned>>> syntax_scopes;
#ifdef LAXIS_PORT_AOT
    bool studio_clean=false;
    bool studio_test_mode=false;
    bool studio_test_plan=false;
    bool control_capture=false;
    MetaCoroutineCallback meta_coroutine_callback=MetaCoroutineCallback::None;
#endif
};

struct ActiveLexicalCells {
    NativePairTraceAccess::LexicalScopes scopes;
    Environment* owned=nullptr;
    // The GC owns the environments and keeps them alive through active
    // scopes or the parent chain of a live closure. Slot IDs select stable
    // binding addresses; readers snapshot the Value before evaluating peers.
    std::vector<Value*> bindings;
    ActiveLexicalCells(Runtime& runtime,std::size_t count) : scopes(runtime),bindings(count) {}
};
struct LexicalControlFrame : laxis::native::Frame {
    std::span<const native_pair::LexicalControlSite> sites;
    const std::weak_ptr<Function>* member;
    Environment* env;
    const AddressTable* thunks;
    std::array<Entry,2> bodies,cleanups;
    std::span<const unsigned> protected_sites;
    unsigned active_region=0;
    const WikiRootMembers* wiki_members=nullptr;
    std::span<const native_pair::LexicalControlPlan::Callback> wiki_callback_plans;
    std::span<const Entry> outlined_entries;
    std::span<const native_pair::LexicalControlPlan::ParallelGroup> parallel_groups;
    std::span<const std::pair<unsigned,Value>> literals;
    bool isolated_outline=false;
    bool sequence_worker_scope=false;
    const SequenceRecursionScope* sequence_recursion=nullptr;
    bool wiki_can_publish=false;
    const Function* recursive_owner=nullptr;
    const VerifiedLexicalControl* recursive_code=nullptr;
    Environment* definition_scope=nullptr;
    const Function* checked_source_owner=nullptr;
    const std::shared_ptr<const OwnedClosureProgram>* owned_closures=nullptr;
    std::unique_ptr<ActiveLexicalCells> lexical_cells{};
    std::span<const std::vector<std::pair<std::string,unsigned>>> syntax_scopes{};
    const std::shared_ptr<int>* sequence_projection_lifetime=nullptr;
    std::array<const Value*,2> self_tail_sources{};
    std::uint64_t self_tail_history=0;
    std::size_t successful_self_edges=0;
    bool budget_closure=false;
#ifdef LAXIS_PORT_AOT
    bool segmented_tail_trace=false;
    bool checked_control_capture=false;
    MetaCoroutineCallback checked_meta_coroutine_callback=MetaCoroutineCallback::None;
#endif

};
struct BundledLexicalControlFrame final : LexicalControlFrame {
    const BundledForceScope* scope;
};
template<class Frame>
Environment& lexical_control_environment(Frame& frame) {
    if constexpr (std::is_same_v<Frame,BundledLexicalControlFrame>) return *frame.scope->library;
    else if (frame.recursive_owner) return *frame.recursive_owner->closure;
    else if (frame.definition_scope) return *frame.definition_scope;
    else return NativePairTraceAccess::top_level(*frame.runtime);
}


Function::Native link_original_collection_member(const Function&);
Function::Native link_original_budget_force(Runtime&,const std::shared_ptr<Function>&);
bool canonical_budget_force(Runtime&,const std::shared_ptr<Function>&);
#ifdef LAXIS_PORT_AOT
constexpr std::array<std::pair<std::string_view,std::string_view>,4> budget_force_captures{{
    {"try-acquire","semaphore-acquire!"},{"release","semaphore-release!"},
    {"canonical-force","force"},{"result-values","values"}
}};
#endif
#ifdef LAXIS_PORT_AOT
bool verified_assistant_goal_entry(const Function&,const Environment&,unsigned);
#endif
bool verified_fixed_signature(const Function& function,unsigned arity) {
    const auto valid=[](const auto& type){ return type.empty() || type==":i64" || type==":bool" || type==":f64"; };
    return arity<=laxis::native::self_tail_max_arguments &&
        function.params.size()==arity && function.types.size()==arity && valid(function.result_type) &&
        std::all_of(function.types.begin(),function.types.end(),valid);
}
bool verified_ordinary_entry_signature(const Function& function,unsigned arity) {
    if (arity<=laxis::native::self_tail_max_arguments)
        return verified_fixed_signature(function,arity);
    return arity<=native_pair::ordinary_entry_parameter_limit && function.params.size()==arity &&
        function.types.size()==arity && function.result_type.empty() &&
        std::all_of(function.types.begin(),function.types.end(),[](const auto& type){ return type.empty(); });
}

bool captured_native_replacement(const Function& function,unsigned arity) {
    return function.replacement && function.native && !function.operative && !function.macro &&
        !function.generic && !function.symbol_macro && !function.evaluates_code &&
        !function.evaluates_in_closure && verified_untyped_signature(function,arity);
}
#ifdef LAXIS_PORT_AOT
bool verified_compiled_subset_step(const Value& binding,const Environment& root) {
    const auto* function=std::get_if<std::shared_ptr<Function>>(&binding.data);
    static const Value body=read_one("(if (null? items) true "
        "(if (set-contains? other (car items)) (set-subset-step? (cdr items) other) false))");
    return function && *function && (*function)->debug_name=="set-subset-step?" &&
        (*function)->params==std::vector<std::string>{"items","other"} &&
        (*function)->body==List{body} && verified_untyped_signature(**function,2) &&
        is_verified_pair_callable(**function,root);
}
#endif
bool verified_native_generic(const Function& function,unsigned arity,std::string_view name) {
    return function.generic && function.generic_arity==arity && function.debug_name==name &&
        !function.replacement && !function.macro && !function.operative && !function.symbol_macro &&
        !function.evaluates_code && !function.evaluates_in_closure && !function.applies_function &&
        !function.calls_function;
}

template<class Frame>
unsigned require_lexical_control_site(void* opaque,unsigned index) noexcept {
    using namespace native_pair;
    auto& frame=*static_cast<Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (index>=frame.sites.size()) throw Error("invalid generated lexical loop site");
        const auto& site=frame.sites[index];
        auto& root=lexical_control_environment(frame);
        using Kind=LexicalControlSite::Kind;
        switch (site.kind) {
        case Kind::SequenceSelfCapture: {
            if (!frame.sequence_recursion || !frame.recursive_code)
                throw Error("missing verified recursive worker owner");
            auto binding=root.get(site.name);
            if (binding!=Value(frame.sequence_recursion->owner) ||
                NativePairTraceAccess::has_call_transformer(*frame.runtime,root,site.path.at(site.path.size()-2)))
                throw Error("compiled worker recursion lost its verified live binding");
            frame.slots[index]=std::move(binding);
            break;
        }
        case Kind::ScopedBuiltinCapture: {
#ifdef LAXIS_PORT_AOT
            if (site.name=="host-test") {
                if (!frame.checked_source_owner || site.path.size()<2)
                    throw Error("compiled Studio user tests require their exact original checked call");
                const auto& call=site.path[site.path.size()-2];
                const auto& owner=*frame.checked_source_owner;
                if (!(original_studio_test_items(owner) && call==original_studio_test_host_call()) &&
                    !(original_studio_task_core(owner) && call==original_studio_task_host_call()) &&
                    !(original_studio_run_one_test(owner) && call==original_studio_run_one_test_host_call()) &&
                    !(original_studio_test_mode_callback(owner) && call==original_studio_test_mode_host_call()) &&
                    !(original_studio_test_plan_callback(owner) && call==original_studio_test_plan_host_call()))
                    throw Error("compiled Studio user tests require their exact original checked call");
            }
            if (site.name=="host-compile-forms") {
                static const auto file=read_one("(host-compile-forms sources)");
                static const auto editor=read_one("(host-compile-forms (if (eq? selection \"\") buffer selection))");
                if (site.path.size()<2 || (site.path[site.path.size()-2]!=file && site.path[site.path.size()-2]!=editor))
                    throw Error("compiled source preview requires an original Studio preview operand");
            }
            if (site.name=="host-clear-assembly") {
                static const auto original=read_one("(host-clear-assembly path)");
                const bool parse_owner=frame.checked_source_owner &&
                    original_studio_parse_source(*frame.checked_source_owner);
                const bool clean_owner=frame.checked_source_owner &&
                    original_studio_clean_callback(*frame.checked_source_owner);
                if (site.path.size()<2 || (site.path[site.path.size()-2]!=original &&
                    (!parse_owner || site.path[site.path.size()-2]!=frame.checked_source_owner->body.front()) &&
                    (!clean_owner || site.path[site.path.size()-2]!=frame.checked_source_owner->body.front())))
                    throw Error("compiled assembly cleanup requires the original Studio path operand");
            }
            if (site.name=="host-content-id" &&
                (!frame.checked_source_owner || !original_studio_fingerprint(*frame.checked_source_owner) ||
                 site.path.size()<2 || site.path[site.path.size()-2]!=original_studio_fingerprint_body()))
                throw Error("compiled fingerprint requires the original Studio hash operand");
            if (site.name=="host-forms") {
                static const auto parse=read_one("(host-forms (host-read p))");
                static const auto debug=read_one("(host-forms buffer)");
                const auto* owner=frame.checked_source_owner;
                if (!owner || site.path.size()<2)
                    throw Error("compiled source reading requires the original Studio parse operand");
                const auto& call=site.path[site.path.size()-2];
                if (!(call==parse && original_studio_parse_source(*owner)) &&
                    !(call==debug && original_studio_debug_start(*owner)))
                    throw Error("compiled source reading requires the original Studio parse operand");
            }
            if (site.name=="host-write-assembly" &&
                (!frame.checked_source_owner || !original_studio_assembly_form(*frame.checked_source_owner)))
                throw Error("compiled assembly writes require the original Studio assembly form");
            if (frame.budget_closure) {
                const auto capture=std::find_if(budget_force_captures.begin(),budget_force_captures.end(),
                    [&](const auto& entry) {return entry.second==site.name;});
                if (capture==budget_force_captures.end())
                    throw Error("invalid generated budgeted Force capture");
                if (NativePairTraceAccess::has_call_transformer(*frame.runtime,root,site.path.at(site.path.size()-2)))
                    throw Error("compiled budgeted Force refuses a transformed capture");
                frame.slots[index]=root.get(std::string(capture->first));
                break;
            }
#endif
            auto binding=root.get(site.name);
            const bool canonical=site.name=="force" || site.name=="make-promise" || site.name=="%make-forward-promise" ?
                    (NativePairTraceAccess::canonical_bundled_promise_binding(*frame.runtime,root,site.name)
#ifdef LAXIS_PORT_AOT
                    || NativePairTraceAccess::is_prepared_promise_member(*frame.runtime,root,site.name,binding)
#endif
                    ) :
                site.name=="read" ? canonical_reader(root) :
                site.name=="error" ? canonical_literal_error(root)!=nullptr :
                site.name=="text+" ? canonical_text_plus(root) :
                site.name=="text-prefix?" ? canonical_text_search(root,TextSearch::Prefix) :
                site.name=="text-contains?" ? canonical_text_search(root,TextSearch::Contains) :
                site.name=="text-find" ? canonical_text_search(root,TextSearch::Find) :
                site.name=="text-contains?" ? canonical_text_search(root,TextSearch::Contains) :
                site.name=="text-slice" ? canonical_text_slice(root,TextSliceKind::Bytes) :
                site.name=="text-length" ? canonical_text_length(root) :
                site.name=="sqrt" ? bindings_match(root,mask(Primitive::Sqrt)) :
                site.name=="%" ? bindings_match(root,mask(Primitive::Remainder)) :
                site.name=="mapcar" || site.name=="remove-if-not" ?
                    NativePairTraceAccess::canonical_core_leaf(*frame.runtime,root,site.name) :
                site.name=="vector?" ? canonical_sequence_projection(root,ProjectedSequence::Vector,SequenceBinding::Predicate) :
                site.name=="vector->list" ? canonical_sequence_projection(root,ProjectedSequence::Vector,SequenceBinding::ToList) :
                site.name=="vector-ref" ? canonical_literal_indexed(root,LiteralIndexed::VectorRef) :
                site.name=="tuple-ref" ? canonical_literal_indexed(root,LiteralIndexed::TupleRef) :
                site.name=="lazy-vector" ? canonical_lazy_indexed_constructor(root,LazyIndexedKind::Vector) :
                site.name=="lazy-tuple" ? canonical_lazy_indexed_constructor(root,LazyIndexedKind::Tuple) :
                site.name=="array-ref" ? canonical_array_ref(root) :
                site.name=="sorted-dictionary" ? canonical_sorted_dictionary(root,SortedDictionary::Make) :
                site.name=="sorted-dictionary-get" ? canonical_sorted_dictionary(root,SortedDictionary::Get) :
                site.name=="sorted-dictionary-set" ? canonical_sorted_dictionary(root,SortedDictionary::Set) :
                site.name=="at" ? canonical_at(root) :
                site.name=="after-ms" ? canonical_local_timer(root,LocalTimerCall::After) :
                site.name=="every-ms" ? canonical_local_timer(root,LocalTimerCall::Every) :
                site.name=="run-for-ms" ? NativePairTraceAccess::canonical_core_leaf(*frame.runtime,root,site.name) :
                site.name=="on-event" ? canonical_local_event(root,LocalEventCall::On) :
                site.name=="off-event" ? canonical_local_event(root,LocalEventCall::Off) :
                site.name=="emit-event" ? canonical_local_event(root,LocalEventCall::Emit) :
                site.name=="semaphore" ? canonical_fresh_sync_call(root,FreshSyncCall::SemaphoreMake) :
                site.name=="semaphore-acquire!" ? canonical_fresh_sync_call(root,FreshSyncCall::SemaphoreAcquire) :
                site.name=="semaphore-release!" ? canonical_fresh_sync_call(root,FreshSyncCall::SemaphoreRelease) :
                site.name=="values" ? canonical_values(root) :
                site.name=="force-with-budget" ?
                    (std::holds_alternative<std::shared_ptr<Function>>(binding.data) &&
                     canonical_budget_force(*frame.runtime,std::get<std::shared_ptr<Function>>(binding.data))) :
                site.name=="canvas" ? canonical_headless_canvas(root,HeadlessCanvas::Make) :
                site.name=="socket?" ? canonical_layout_scalar(root,LayoutScalar::SocketPredicate) :
                site.name=="window?" ? canonical_layout_scalar(root,LayoutScalar::WindowPredicate) :
                site.name=="unit?" ? canonical_unit_predicate(root) :
                std::any_of(std::begin(checked_host_operations),std::end(checked_host_operations),
                    [&](const auto& candidate){ return candidate.first==site.name; }) ?
                    canonical_checked_host(root,site.name) :
#ifdef LAXIS_PORT_AOT
                frame.checked_source_owner && original_studio_ui_dispatch_owner(*frame.checked_source_owner) &&
                    (native_pair::checked_studio_ui_inspection(site.name,1) || native_pair::checked_studio_ui_inspection(site.name,3)) ?
                    canonical_checked_host(root,site.name) :
                site.name=="throw" && frame.checked_source_owner &&
                    (original_studio_final_dispatch_owner(*frame.checked_source_owner) ||
                     original_assistant_optimized_owner(*frame.checked_source_owner)) ?
                    native_pair::canonical_throw(root) :
                site.name=="host-stage-ide" && frame.checked_source_owner &&
                    original_studio_live_activate_owner(*frame.checked_source_owner) ?
                    canonical_checked_host(root,site.name) :
                site.name=="set-subset-step?" && verified_compiled_subset_step(binding,root) ? true :
#endif
                checked_closed_bundle(site.name) ? NativePairTraceAccess::canonical_bundled_source(
                    *frame.runtime,root,site.name,binding) :
                (closed_collection_primitive(site.name) ||
                 std::any_of(std::begin(closed_core_operations),std::end(closed_core_operations),
                    [&](const auto& candidate){ return candidate.first==site.name; })) ?
                    NativePairTraceAccess::canonical_core_leaf(*frame.runtime,root,site.name) :
                site.name=="reduce" ? canonical_literal_sequence(root,LiteralSequenceCall::Reduce) :
                site.name=="range" ? canonical_literal_sequence(root,LiteralSequenceCall::Range) :
                site.name=="eval" ? canonical_eval(root) :
                site.name=="new" ? canonical_object_call(root,ObjectCall::New) :
                site.name=="slot" ? canonical_object_call(root,ObjectCall::Slot) :
                site.name=="add-method" ? canonical_add_method_binding(root) :
                site.name=="instance?" ? canonical_object_call(root,ObjectCall::Instance) :
                site.name=="print" ? canonical_runtime_observation(root,RuntimeObservation::Print) :
                site.name=="set-slot" ? canonical_object_call(root,ObjectCall::SetSlot) :
                site.name=="gensym" ? canonical_context_call(root,ContextCall::Gensym) :
                site.name=="syntax-context" ? canonical_literal_meta(root,LiteralMeta::SyntaxContext) :
                site.name=="macro?" ? canonical_macro_predicate(root) :
                site.name=="macroexpand-1" ? canonical_active_macroexpand(root,true) :
                site.name=="macroexpand" ? canonical_active_macroexpand(root,false) :
                site.name=="syntax->datum" ? canonical_literal_meta(root,LiteralMeta::Datum) :
                site.name=="macroexpand-all" ? canonical_macroexpand_all(root) :
                site.name=="native-ir" || site.name=="native-emit-ir" ?
                    canonical_native_ir(root,site.name=="native-emit-ir") :
                site.name=="with-at" && canonical_literal_sequence(root,LiteralSequenceCall::WithAt);
            if (!canonical || NativePairTraceAccess::has_call_transformer(*frame.runtime,root,site.path.at(site.path.size()-2)))
                throw Error("compiled operation requires its original "+site.name+" binding");
            frame.slots[index]=std::move(binding);
            break;
        }
        case Kind::ScopedNamedCapture: {
#ifdef LAXIS_PORT_AOT
            if (site.name=="text+" && site.slot==3 && original_assistant_object_concat(site.path)) {
                if (!canonical_text_plus(root) || NativePairTraceAccess::has_call_transformer(
                        *frame.runtime,root,site.path.at(site.path.size()-2)))
                    throw Error("compiled Assistant object requires the original text+ binding");
                frame.slots[index]=root.get("text+");
                break;
            }
            if ((site.name=="bytecode-vm-compile" || site.name=="error") && frame.checked_source_owner &&
                original_console_bytecode_link(*frame.checked_source_owner)) {
                if (NativePairTraceAccess::has_call_transformer(
                        *frame.runtime,root,site.path.at(site.path.size()-2)))
                    throw Error("compiled console VM link refuses an active transformer");
                if (site.name=="error") {
                    if (!canonical_literal_error(root))
                        throw Error("compiled console VM link requires the original error binding");
                    frame.slots[index]=root.get("error");
                } else frame.slots[index]=checked_console_vm_service(*frame.runtime,*frame.env,false);
                break;
            }
#endif
            auto binding=root.get(site.name);
            const auto* fn=std::get_if<std::shared_ptr<Function>>(&binding.data);
            const auto& binding_root=frame.owned_closures ? NativePairTraceAccess::top_level(*frame.runtime) : root;
            if (!fn || !*fn || (*fn)->debug_name!=site.name ||
                (!(verified_fixed_signature(**fn,site.slot) && is_verified_pair_callable(**fn,binding_root)) &&
#ifdef LAXIS_PORT_AOT
                 !(frame.owned_closures && site.slot>laxis::native::self_tail_max_arguments &&
                   site.name!="alien-travel-command" && !(*fn)->generic &&
                   verified_ordinary_entry_signature(**fn,site.slot) && is_verified_pair_callable(**fn,binding_root)) &&
#endif
#ifdef LAXIS_PORT_AOT
                 !(checked_alien_travel_call(frame.checked_source_owner,site.name,site.slot) &&
                   original_alien_dispatch_member(**fn,laxis::native::artifact::original_alien_travel_command()) &&
                   verified_ordinary_entry_signature(**fn,site.slot) && is_verified_pair_callable(**fn,binding_root)) &&
#endif
                 !verified_native_generic(**fn,site.slot,site.name) &&
#ifdef LAXIS_PORT_AOT
                 !((site.name=="agent-goal-open" || site.name=="agent-goal-summary" || site.name=="agent-goal-find") && verified_assistant_goal_entry(**fn,binding_root,site.slot)) &&
                 !is_scoped_wiki_lookup(**fn,binding_root,site.name,site.slot) &&
                 !(site.name=="%wiki-load!" && site.slot==2 && site.path.size()>=2 &&
                   native_pair::literal_wiki_startup_call(site.path[site.path.size()-2]) &&
                   is_verified_wiki_loader(**fn,binding_root)) &&
                 !(site.name=="bootstrap-compile" && site.slot==1 &&
                   verified_studio_bootstrap_callable(**fn,binding_root)) &&
#endif
                 !captured_native_replacement(**fn,site.slot)) ||
                NativePairTraceAccess::has_call_transformer(*frame.runtime,root,site.path.at(site.path.size()-2)))
                throw Error("compiled expression requires a verified native target: "+site.name);
            frame.slots[index]=std::move(binding);
            break;
        }
        case Kind::SequenceEntryCapture: {
            auto binding=root.get(site.name);
            const auto* fn=std::get_if<std::shared_ptr<Function>>(&binding.data);
            if (!fn || !*fn || (*fn)->debug_name!=site.name ||
                !verified_untyped_signature(**fn,site.slot) || !is_verified_pair_callable(**fn,root) ||
                NativePairTraceAccess::has_call_transformer(*frame.runtime,root,site.path.at(site.path.size()-2)))
                throw Error("compiled parallel-map requires a verified native recursive function");
            frame.slots[index]=std::move(binding);
            break;
        }
        case Kind::SequencePartitionCapture:
            if (!frame.sequence_recursion || NativePairTraceAccess::has_call_transformer(
                    *frame.runtime,root,site.path.at(site.path.size()-2)))
                throw Error("compiled worker partition cannot use a transformed binding");
            frame.slots[index]=verified_sequence_member(root,site.name);
            break;
        case Kind::ScopedPrimitive:
        case Kind::Primitive:
            (void)root.get(site.name);
            if ((!bindings_match(root,mask(site.primitive)) ||
                ((site.kind==Kind::ScopedPrimitive || frame.recursive_owner || frame.isolated_outline) && NativePairTraceAccess::has_call_transformer(
                    *frame.runtime,root,site.path.at(site.path.size()-2)))))
                throw Error("compiled loop requires canonical "+site.name+" binding");
            break;
        case Kind::RawReadGuard:
        case Kind::RawWriteGuard:
            (void)root.get(site.name);
            if (!canonical_object_call(root,site.kind==Kind::RawReadGuard ? ObjectCall::RawSlot : ObjectCall::RawSetSlot))
                throw Error("compiled loop requires canonical "+site.name+" binding");
            break;
        case Kind::WikiBuiltinGuard: {
            const auto& call=site.path.at(site.path.size()-2);
            if (!canonical_wiki_builtin(root,site.name) ||
                NativePairTraceAccess::has_call_transformer(*frame.runtime,root,call))
                throw Error("compiled code requires ordinary canonical "+site.name+" binding");
            break;
        }
        case Kind::WikiInputGuard: {
            const auto& call=site.path.at(site.path.size()-2);
            if (!canonical_wiki_input(root,site.name) ||
                NativePairTraceAccess::has_call_transformer(*frame.runtime,root,call))
                throw Error("compiled Wiki requires ordinary canonical "+site.name+" binding");
            break;
        }
        case Kind::WikiDictionaryGuard:
        case Kind::WikiTableAtGuard:
        case Kind::WikiTextLengthGuard: {
            (void)root.get(site.name);
            const auto operation=site.name=="dictionary-contains?" ? DictionaryCall::Contains : DictionaryCall::Get;
            const auto canonical=site.kind==Kind::WikiTextLengthGuard ? canonical_text_length(root) :
                site.kind==Kind::WikiTableAtGuard ? canonical_at(root) : canonical_dictionary_call(root,operation);
            const auto& call=site.path.at(site.path.size()-2);
            if (!canonical || NativePairTraceAccess::has_call_transformer(*frame.runtime,root,call))
                throw Error("compiled Wiki requires ordinary canonical "+site.name+" binding");
            break;
        }
        case Kind::ErrorGuard:
            (void)root.get(site.name);
            if (!canonical_literal_error(root) || ((frame.recursive_owner || frame.owned_closures) &&
                NativePairTraceAccess::has_call_transformer(*frame.runtime,root,site.path.at(site.path.size()-2))))
                throw Error("compiled loop requires canonical "+site.name+" binding");
            break;
        case Kind::PendingGuard:
            if (const auto* object=std::get_if<ObjectRef>(&frame.slots[site.slot].data); object && *object) {
                const auto found=(*object)->slots.find("thunk");
                if (found!=(*object)->slots.end())
                    if (const auto* fn=std::get_if<std::shared_ptr<Function>>(&found->second.data);
                        fn && *fn && !is_scoped_pending_action(**fn,NativePairTraceAccess::top_level(*frame.runtime)) &&
                        !(!(*fn)->params.empty() &&
                          is_verified_pair_callable(**fn,NativePairTraceAccess::top_level(*frame.runtime))))
                        throw Error("compiled pending arm requires a verified native callback before mutation");
            }
            break;
        case Kind::SharedLazyGuard:
            (void)root.get(site.name);
            if (!canonical_shared_lazy_array_predicate(root))
                throw Error("compiled force requires canonical "+site.name+" binding");
            break;
        case Kind::ObjectGuard:
            (void)root.get(site.name);
            if (!canonical_object_call(root,site.name=="object?" ? ObjectCall::ObjectPredicate : ObjectCall::Of))
                throw Error("compiled loop requires canonical "+site.name+" binding");
            break;
        case Kind::GlobalAssignmentGuard:
            require_unshadowed_managed_syntax(root,"set","compiled assignment requires unshadowed set syntax");
            if (NativePairTraceAccess::has_call_transformer(*frame.runtime,root,site.path.back()))
                throw Error("compiled assignment refuses an active transformer");
            break;
        case Kind::Syntax:
            require_unshadowed_managed_syntax(root,site.name.c_str(),"compiled loop requires unshadowed lexical syntax");
            break;
        case Kind::LocalRead:
            if (symbol_transformer(frame.slots[site.slot]))
                throw Error("compiled loop requires a non-transforming lexical local");
            break;
        default: throw Error("invalid generated lexical loop guard");
        }
        return 0;
    } catch (...) {
        frame.failure_slot=index;
        frame.failure=std::current_exception();
        return 1;
    }
}
template<class Frame>
unsigned run_lexical_control_try(void*,unsigned,unsigned) noexcept;
const AddressTable lexical_control_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::TailGuard)]=
        reinterpret_cast<std::uintptr_t>(&require_lexical_control_site<LexicalControlFrame>);
    table[static_cast<unsigned>(laxis::native::PairThunk::TailRebind)]=
        reinterpret_cast<std::uintptr_t>(&run_lexical_control_try<LexicalControlFrame>);
    return table;
}();

bool is_private_cycle_callable(const Function&,const Environment&) noexcept;
bool is_private_force_callable(const Function&,const Environment&) noexcept;

template<class Frame>
unsigned capture_lexical_control_member(void* opaque,unsigned target,unsigned count) noexcept {
    using Kind=native_pair::LexicalControlSite::Kind;
    auto& frame=*static_cast<Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (target<frame.sites.size() && frame.sites[target].kind==Kind::SelfCapture) {
            const auto& site=frame.sites[target];
            auto& root=lexical_control_environment(frame);
            const auto binding=root.get(site.name);
            const auto* fn=std::get_if<std::shared_ptr<Function>>(&binding.data);
            if (count!=site.slot || !count || count>laxis::native::self_tail_max_arguments || !frame.recursive_owner || !fn || fn->get()!=frame.recursive_owner ||
                frame.recursive_owner->replacement ||
                NativePairTraceAccess::has_call_transformer(*frame.runtime,root,site.path.at(site.path.size()-2)))
                throw Error(count==1 ? "compiled cond requires its original recursive binding"
                                     : "compiled recursion requires its original binding: "+site.name);
            frame.slots[target]=binding;
            return 0;
        }
        if (target>=frame.sites.size() || !frame.member ||
            frame.sites[target].kind!=Kind::PrivateCapture || count!=frame.sites[target].slot)
            throw Error("invalid generated lexical loop private capture");
        const auto& name=frame.sites[target].name;
        if (frame.wiki_members) {
            auto& root=lexical_control_environment(frame);
            const auto& site=frame.sites[target];
            const auto& original=site.path.at(site.path.size()-2);
            const auto& specs=native_pair::wiki_root_members;
            const auto found=std::find_if(specs.begin(),specs.end(),[&](const auto& pair) {
                return pair.first==name && pair.second==count;
            });
            if (found==specs.end()) throw Error("invalid generated Wiki dependency");
            const auto offset=static_cast<std::size_t>(found-specs.begin());
            auto member=(*frame.wiki_members)[offset].lock();
            auto live=root.get(name);
            if (!member || live!=Value(member) || !is_wiki_root_member(*member,root,offset) ||
                NativePairTraceAccess::has_call_transformer(*frame.runtime,root,original))
                throw Error("compiled Wiki requires original module member: "+name);
            frame.slots[target]=std::move(live);
            return 0;
        }
        if constexpr (std::is_same_v<Frame,BundledLexicalControlFrame>) {
            frame.slots[target]=frame.scope->capture(name,count).source;
        } else if (count==1 && name!="%force-promise") {
            frame.slots[target]=private_forward_binding(*frame.runtime,name,*frame.member);
        } else {
            const auto& root=NativePairTraceAccess::top_level(*frame.runtime);
            auto value=root.get(name);
            const auto* live=std::get_if<std::shared_ptr<Function>>(&value.data);
            const auto member=frame.member->lock();
            if (!live || !member || *live!=member ||
                !(count==2 && name=="%forward-cycle?" && is_private_cycle_callable(*member,root)) &&
                !(count==1 && name=="%force-promise" && is_private_force_callable(*member,root)))
                throw Error("compiled private call requires original verified module member: "+name);
            frame.slots[target]=std::move(value);
        }
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
Value invoke_recursive_control(const VerifiedLexicalControl&,Runtime&,Environment&,
                               std::span<const Value>,const Function&,const List&);
template<class Frame>
unsigned invoke_lexical_control_member(void* opaque,unsigned target,unsigned source,unsigned site,
                                       unsigned second) noexcept {
    using Kind=native_pair::LexicalControlSite::Kind;
    auto& frame=*static_cast<Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (site>=frame.sites.size() || target>=frame.sites.size() || target>=frame.slots.size() ||
            source>=frame.slots.size() || frame.sites[site].slot!=target)
            throw Error("invalid generated lexical loop call");
        const auto kind=frame.sites[site].kind;
        if (kind!=Kind::PrivateInvoke && kind!=Kind::SelfTailInvoke)
            throw Error("invalid generated lexical loop call kind");
        const auto fn=std::get<std::shared_ptr<Function>>(frame.slots[target].data);
        const auto arity=frame.sites[target].slot;
        const auto self=frame.sites[target].kind==Kind::SelfCapture;
        if (arity!=1 && arity!=2) throw Error("invalid generated lexical loop arity");
        if (arity==2 && second>=frame.slots.size())
            throw Error("invalid generated lexical loop second argument");
        if (self && (!frame.recursive_code || fn.get()!=frame.recursive_owner || fn->replacement))
            throw Error("invalid generated recursive call target");
        if (kind==Kind::SelfTailInvoke) {
            if (!self || arity!=2) throw Error("invalid generated recursive backedge");
            // Snapshot both operands before replacing the current activation's parameters.
            auto first=frame.slots[source];
            auto next=frame.slots[second];
            frame.slots[0]=std::move(first);
            frame.slots[1]=std::move(next);
            return 0;
        }
        List arguments{frame.slots[source]};
        if (arity==2) arguments.push_back(frame.slots[second]);
        if (self) {
            frame.slots[target]=invoke_recursive_control(*frame.recursive_code,*frame.runtime,*frame.env,
                frame.sites[site].path,*fn,arguments);
            return 0;
        }
        if constexpr (std::is_same_v<Frame,BundledLexicalControlFrame>) {
            const auto& compiled=frame.scope->entry(frame.sites[site].name);
            if (compiled.source!=fn) throw Error("invalid captured bundled Force member");
            frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(*frame.runtime,*frame.env,
                frame.sites[site].path,*fn,compiled.native,arguments);
        } else frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(*frame.runtime,*frame.env,
            frame.sites[site].path,*fn,arguments);
        return 0;
    } catch (...) {
        frame.failure_slot=site;
        frame.failure=std::current_exception();
        return 1;
    }
}
template<class Frame> [[noreturn]] void raise_lexical_control_failure(Frame&);

struct VerifiedNullaryLiteral {
    Runtime* owner_runtime;
    const Function* owner;
    Value literal;
    std::shared_ptr<void> entry;

    Value operator()(Runtime& runtime,Environment&,const List& arguments) const {
        NativePairTraceAccess::require_native_context(runtime);
        arity(arguments,0);
        if (&runtime!=owner_runtime ||
            NativePairTraceAccess::has_call_transformer(runtime,*owner->closure,owner->body.front()))
            throw Error("compiled literal callback lost its original runtime or quote binding");
        std::array<Value,1> slots{literal};
        laxis::native::Frame frame{slots,{},{},&runtime};
        const auto status=reinterpret_cast<Entry>(entry.get())(&frame,&thunks);
        if (frame.failure) std::rethrow_exception(frame.failure);
        if (status) throw Error("compiled literal callback failed");
        return std::move(slots.front());
    }
};

struct ScopedSequenceProjection {
    LexicalControlFrame* parent;
    std::weak_ptr<int> lease;
    Entry entry;
    unsigned parameter, capture, result;
    Value predicate;

    Value operator()(Runtime& runtime,Environment& env,const List& arguments) const {
        if (lease.expired() || parent->runtime!=&runtime)
            throw Error("compiled sequence callback is outside its owning call");
        arity(arguments,1);
        std::vector<Value> slots(parent->slots.size());
        slots[parameter]=arguments.front();
        slots[capture]=predicate;
        LexicalControlFrame frame{laxis::native::Frame{slots,{},{},&runtime},parent->sites,nullptr,
            &env,parent->thunks,{},{},{}};
        frame.definition_scope=parent->definition_scope;
        const auto status=entry(&frame,frame.thunks);
        if (frame.failure) raise_lexical_control_failure(frame);
        if (status) throw Error("compiled sequence closure entry failed");
        return std::move(slots[result]);
    }
};


Value execute_outlined_parallel(LexicalControlFrame& parent,unsigned group_index) {
    if (group_index>=parent.parallel_groups.size())
        throw Error("invalid generated parallel group");
    const auto& group=parent.parallel_groups[group_index];
    if (group.first_branch>=parent.outlined_entries.size() ||
        parent.outlined_entries.size()-group.first_branch<2 ||
        parent.wiki_callback_plans.size()!=parent.outlined_entries.size())
        throw Error("invalid generated parallel branch entries");
    NativePairTraceAccess::IsolatedSequenceCallback first_rebind;
    const NativePairTraceAccess::IsolatedSequenceCallback* rebind=nullptr;
    Value recursive_binding;
    if (parent.sequence_worker_scope) {
        if (group.captures.empty() || group.captures.front()!=0 ||
            !parent.recursive_owner || !parent.recursive_code)
            throw Error("compiled sequence group omitted its owner or callback operand");
        recursive_binding=lexical_control_environment(parent).get("parallel-map-part");
        const auto* binding=std::get_if<std::shared_ptr<Function>>(&recursive_binding.data);
        if (!binding || binding->get()!=parent.recursive_owner)
            throw Error("compiled parallel group lost its live recursive owner");
        if (parent.sequence_recursion) rebind=parent.sequence_recursion->rebind;
        else {
            first_rebind=NativePairTraceAccess::prepare_isolated_sequence_callback(*parent.runtime,parent.slots.front());
            rebind=&first_rebind;
        }
    }
    List captured;
    captured.reserve(group.captures.size()+(rebind ? 1 : 0));
    for (const auto slot:group.captures) captured.push_back(parent.slots[slot]);
    if (rebind) captured.push_back(recursive_binding);
    return NativePairTraceAccess::run_outlined_parallel(*parent.runtime,
        lexical_control_environment(parent),2,Value(std::move(captured)),
        [&](std::size_t n,Runtime& worker,Environment& env,const Value& cloned) -> Value {
            const auto idx=group.first_branch+n;
            const auto& code=parent.wiki_callback_plans[idx];
            const auto inputs=list(cloned);
            if (inputs.size()!=group.captures.size()+(rebind ? 1 : 0))
                throw Error("invalid compiled worker argument frame");
            SequenceRecursionScope scope{};
            if (rebind) {
                scope={&worker,authenticate_sequence_clone(*parent.recursive_code,*parent.recursive_owner,
                    worker,inputs.back()),rebind};
#ifdef LAXIS_PORT_AOT
                scope.prepared_leaves=parent.sequence_recursion ? parent.sequence_recursion->prepared_leaves :
                    NativePairTraceAccess::prepared_sequence_leaves(*parent.runtime);
                if (!scope.prepared_leaves) throw Error("prepared isolated worker code is missing");
#endif
                (*rebind)(worker,inputs.front());
            }
            std::vector<Value> slots(parent.slots.size());
            for (const auto& [slot,literal]:parent.literals) slots[slot]=literal;
            for (std::size_t i=0;i<group.captures.size();++i) slots[group.captures[i]]=inputs[i];
            LexicalControlFrame child{laxis::native::Frame{slots,{},{},&worker},parent.sites,
                nullptr,&env,parent.thunks,{},{},{}};
            child.isolated_outline=true;
            if (rebind) {
                child.sequence_recursion=&scope;
                child.recursive_owner=scope.owner.get();
                child.recursive_code=parent.recursive_code;
            }
            const auto status=parent.outlined_entries[idx](&child,child.thunks);
            if (child.failure) raise_lexical_control_failure(child);
            if (status) throw Error("compiled parallel branch failed");
            return std::move(slots[code.result]);
        },parent.sequence_recursion ? parent.sequence_recursion->runtime : nullptr);
}


unsigned invoke_wiki_builtin(LexicalControlFrame& frame,unsigned target,const unsigned char* slots,
                             unsigned count,unsigned site) {
    auto& rt=*frame.runtime;
    auto& root=NativePairTraceAccess::top_level(rt);
    const auto& info=frame.sites[site];
    // A comprehension has already checked its special-form binding before
    // evaluating its generator. Rebinding during that evaluation affects
    // subsequent forms, not this in-flight comprehension.
    const auto operand_limit=info.name=="sequence-partial-map" ? 9u : 3u;
    if ((!slots && count) || count>operand_limit ||
        (info.name!="for/list" && !canonical_wiki_builtin(root,info.name)))
        throw Error("compiled Wiki builtin lost its original binding");
    List arguments;
    arguments.reserve(count);
    for (unsigned i=0;i<count;++i) {
        if (slots[i]>=frame.slots.size()) throw Error("invalid generated Wiki builtin argument");
        arguments.push_back(frame.slots[slots[i]]);
    }
    if (info.name=="for/list") {
        const auto& callbacks=frame.wiki_callback_plans;
        const auto& entries=frame.outlined_entries;
        const auto start=static_cast<std::size_t>(info.slot);
        if (count!=1 || start>=callbacks.size() || callbacks.size()-start<2 ||
            start>=entries.size() || entries.size()-start<2)
            throw Error("invalid generated native comprehension");
        const auto eval_section=[&](std::size_t index,const Value& item) -> Value {
            const auto& child=callbacks[index];
            if (child.parameters.size()!=1 || child.parameters.front()>=frame.slots.size() ||
                child.result>=frame.slots.size())
                throw Error("invalid generated comprehension slots");
            frame.slots[child.parameters.front()]=item;
            const auto status=entries[index](&frame,frame.thunks);
            if (frame.failure) raise_lexical_control_failure(frame);
            if (status) throw Error("native comprehension entry failed");
            return frame.slots[child.result];
        };
        List out;
        for (const auto& item:list(arguments.front())) {
            if (!truth(eval_section(start,item))) continue;
            if (out.size()>=1000000) throw Error("comprehension size limit exceeded");
            out.push_back(eval_section(start+1,item));
        }
        frame.slots[target]=std::move(out);
        return 0;
    }
    if (info.name=="apply") {
        // The lowering captures the canonical append function before the list
        // operand, matching the runtime's two-operand apply dispatch.
        if (count!=2 || info.slot!=~0u) throw Error("invalid generated Wiki apply arguments");
        const auto append=std::get<std::shared_ptr<Function>>(arguments[0].data);
        frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(
            rt,*frame.env,info.path,*append,list(arguments[1]));
        return 0;
    }
    if (info.name=="parallel-limit") {
        if (count) throw Error("invalid generated parallel limit invocation");
        const auto limit=std::get<std::shared_ptr<Function>>(root.get("parallel-limit").data);
        frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(rt,*frame.env,info.path,*limit,{});
        return 0;
    }
#ifdef LAXIS_PORT_AOT
    if (info.name=="sequence-partial-map") {
        if (count<2 || count>9 || info.slot>=count-1)
            throw Error("invalid generated native partial map operands");
        const auto* callback=std::get_if<std::shared_ptr<Function>>(&arguments.front().data);
        if (!callback || !*callback) throw TypedError(":type-error","expected function");
        const auto arity=count-1;
        if (!native_pair::is_canonical_collection_callback(**callback,arity) &&
            !is_verified_untyped_pair_callable(**callback,root,arity))
            throw Error("compiled partial map requires a verified native callback");

        const auto& source=arguments.back();
        if (source==Value(Symbol{"_"})) throw Error("map placeholder must precede the final sequence");
        List values(arguments.begin()+1,arguments.end()-1);
        if (std::find(values.begin(),values.end(),Value(Symbol{"_"}))!=values.end())
            throw Error("map requires exactly one placeholder");
        values.insert(values.begin()+info.slot,Nil{});
        using P=native_pair::ProjectedSequence;
        using S=native_pair::SequenceBinding;
        auto& lexical=lexical_control_environment(frame);
        const auto array=truth(native_pair::ProjectedSequenceEntry<P::Array,S::Predicate>{}(rt,lexical,{source}));
        if (!array && !is_list(source)) throw Error("map placeholder expects a final list or array");
        const auto items=array
            ? native_pair::ProjectedSequenceEntry<P::Array,S::ToList>{}(rt,lexical,{source}) : source;
        const auto map=std::get<std::shared_ptr<Function>>(root.get("map").data);
        NativePairTraceAccess::enter_native_call(rt,*map,info.path.back());
        List output;
        const Value* next=&items;
        while (const auto* pair=std::get_if<Pair>(&next->data)) {
            values[info.slot]=(*pair)->head;
            List expression{arguments.front()};
            for (const auto& value:values)
                expression.emplace_back(List{Symbol{"quote"},value});
            Value invocation(std::move(expression));
            invocation.origin=info.path.back().origin;
            output.push_back(NativePairTraceAccess::invoke_native_multicall(rt,lexical,
                std::array{info.path.back(),invocation},**callback,values));
            next=&(*pair)->tail;
        }
        Value result(std::move(output));
        frame.slots[target]=array
            ? native_pair::ProjectedSequenceEntry<P::Array,S::FromList>{}(rt,lexical,{result}) : result;
        return 0;
    }
#endif
    if (info.name=="sequence-map" && count==3 && info.slot==~0u) {
        const auto* callback=std::get_if<std::shared_ptr<Function>>(&arguments[0].data);
        if (!callback || !*callback) throw TypedError(":type-error","expected function");
        if (!native_pair::is_canonical_collection_callback(**callback,2) &&
            !is_verified_untyped_pair_callable(**callback,root,2))
            throw Error("compiled map requires a verified native binary callback");
        const auto map=std::get<std::shared_ptr<Function>>(root.get("map").data);
        NativePairTraceAccess::enter_native_call(rt,*map,info.path.back());
        frame.slots[target]=native_pair::map_using(arguments,[&](const List& values)->Value {
            List expression{arguments[0]};
            for (const auto& value:values) {
                if (std::holds_alternative<std::int64_t>(value.data) || std::holds_alternative<bool>(value.data))
                    expression.push_back(value);
                else expression.emplace_back(List{Symbol{"quote"},value});
            }
            Value invocation(std::move(expression));
            invocation.origin=info.path.back().origin;
            return NativePairTraceAccess::invoke_native_multicall(rt,*frame.env,
                std::array{info.path.back(),invocation},**callback,values);
        });
        return 0;
    }
    if ((info.name=="sequence-map" || info.name=="sequence-filter") && info.slot==~0u) {
        if (count!=2) throw Error("invalid generated native collection arguments");
        const auto* callback=std::get_if<std::shared_ptr<Function>>(&arguments[0].data);
        if (!callback || !*callback) throw TypedError(":type-error","expected function");
        const bool pair_callback=native_pair::is_canonical_collection_callback(**callback,1);
        bool fingerprint_reader=false;
#ifdef LAXIS_PORT_AOT
        if (info.name=="sequence-map" && frame.checked_source_owner &&
            original_studio_fingerprint(*frame.checked_source_owner) &&
            info.path.back()==original_studio_fingerprint_map()) {
            auto& lexical=lexical_control_environment(frame);
            fingerprint_reader=native_pair::canonical_checked_host(lexical,"host-read") &&
                               arguments.front()==lexical.get("host-read");
            if (!fingerprint_reader) throw Error("compiled fingerprint lost canonical host-read");
        }
#endif
        if (!pair_callback && !fingerprint_reader && !(*callback)->native.target<ScopedSequenceProjection>() &&
            !is_verified_untyped_unary_pair_callable(**callback,root))
            throw Error("compiled collection requires a verified native unary callback");
        if (info.name=="sequence-filter") {
            frame.slots[target]=NativePairTraceAccess::filter_native_unary(rt,*frame.env,info.path,arguments[0],arguments[1]);
        } else {
            const auto map=std::get<std::shared_ptr<Function>>(root.get("map").data);
            frame.slots[target]=NativePairTraceAccess::map_native_unary(rt,*frame.env,info.path,*map,arguments[0],arguments[1],true);
        }
        return 0;
    }
    const auto lifetime=std::make_shared<int>(0);
    if (info.slot!=~0u) {
        // An escaping lexical closure carries the same sealed callback region
        // as its defining frame, but does not allocate a per-call entry table.
        const auto* owned=frame.wiki_callback_plans.empty() &&
            frame.outlined_entries.empty() && frame.owned_closures ? frame.owned_closures->get() : nullptr;
        const auto callbacks=owned ? std::span<const native_pair::LexicalControlPlan::Callback>(owned->closures) :
            frame.wiki_callback_plans;
        if (info.slot>=callbacks.size() ||
            info.slot>=(owned ? owned->entries.size() : frame.outlined_entries.size()) ||
            (info.name!="map" && info.name!="sequence-map" && info.name!="reduce" && info.name!="filter" && info.name!="sequence-filter"))
            throw Error("invalid generated Wiki callback metadata");
        const auto& callback=callbacks[info.slot];
        const auto entry=owned ? owned->entries[info.slot] : frame.outlined_entries[info.slot];
        auto callable=NativePairTraceAccess::make_captured_function(rt,root,callback.source,
            std::span<const NativePairTraceAccess::CapturedBinding>{});
        auto function=std::get<std::shared_ptr<Function>>(callable.data);
        function->native=[owner=&frame,lease=std::weak_ptr<int>(lifetime),&callback,entry]
            (Runtime& active,Environment&,const List& values)->Value {
            if (lease.expired() || owner->runtime!=&active)
                throw Error("compiled Wiki callback cannot escape its current collection call");
            arity(values,callback.parameters.size());
            for (std::size_t i=0;i<values.size();++i)
                owner->slots[callback.parameters[i]]=values[i];
            const auto status=entry(owner,owner->thunks);
            if (owner->failure) raise_lexical_control_failure(*owner);
            if (status) throw Error("compiled Wiki callback entry failed");
            return owner->slots[callback.result];
        };
        arguments[0]=std::move(callable);
    }
    if (info.name=="sequence-map") {
        if (arguments.size()!=2) throw Error("invalid generated inline map arguments");
        const auto map=std::get<std::shared_ptr<Function>>(root.get("map").data);
        frame.slots[target]=NativePairTraceAccess::map_native_unary(rt,*frame.env,info.path,*map,arguments[0],arguments[1],true);
        return 0;
    }
    if (info.name=="sequence-filter") {
        if (arguments.size()!=2) throw Error("invalid generated inline filter arguments");
        frame.slots[target]=NativePairTraceAccess::filter_native_unary(rt,*frame.env,info.path,arguments[0],arguments[1]);
        return 0;
    }
    const auto function=std::get<std::shared_ptr<Function>>(root.get(info.name).data);
#ifdef LAXIS_PORT_AOT
    if (info.name=="map" || info.name=="filter" || info.name=="reduce") {
        const auto reduce=info.name=="reduce";
        if (arguments.size()!=(reduce ? 3u : 2u)) throw Error("invalid generated Wiki collection operands");
        const auto* callback=std::get_if<std::shared_ptr<Function>>(&arguments.front().data);
        const bool wiki_entry_callback=[&] {
            if (info.name!="map" || info.slot!=~0u || !frame.wiki_members ||
                !callback || !*callback || (*callback)->debug_name!="%wiki-check-entry")
                return false;
            const auto call=list(info.path.back());
            if (call.size()!=3 || call[1]!=Value(Symbol{"%wiki-check-entry"})) return false;
            constexpr auto& members=native_pair::wiki_root_members;
            constexpr auto entry=std::find_if(members.begin(),members.end(),[](const auto& member) {
                return member.first=="%wiki-check-entry";
            });
            static_assert(entry!=members.end());
            constexpr auto index=static_cast<std::size_t>(entry-members.begin());
            // A linked private Wiki entry is not a generally callable native
            // leaf. Admit only the original member already captured by this
            // module's map call, still bound to that exact function.
            return (*frame.wiki_members)[index].lock()==*callback &&
                root.get("%wiki-check-entry")==Value(*callback) &&
                is_wiki_root_member(**callback,root,index);
        }();
        if (!callback || !*callback || !(*callback)->native ||
            (info.slot==~0u && !wiki_entry_callback && !is_verified_pair_callable(**callback,root) &&
             !native_pair::is_canonical_collection_callback(**callback,reduce ? 2 : 1)))
            throw Error("compiled Wiki requires its prepared collection callback");
        if (info.name=="map")
            frame.slots[target]=NativePairTraceAccess::map_native_unary(
                rt,*frame.env,info.path,*function,arguments[0],arguments[1],true);
        else if (info.name=="filter")
            frame.slots[target]=NativePairTraceAccess::filter_native_unary(
                rt,*frame.env,info.path,*function,arguments[0],arguments[1]);
        else {
            const auto fold=[&](Runtime& active,Environment& env,const List& input)->Value {
                return native_pair::reduce_using(input,[&](const List& values) {
                    List invocation{input.front()};
                    for (const auto& value:values)
                        invocation.push_back(std::holds_alternative<std::int64_t>(value.data) ||
                            std::holds_alternative<bool>(value.data) ? value : Value(List{Symbol{"quote"},value}));
                    Value expression(std::move(invocation));
                    expression.origin=info.path.back().origin;
                    return NativePairTraceAccess::invoke_native_multicall(
                        active,env,std::array{info.path.back(),expression},**callback,values);
                });
            };
            frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                rt,*frame.env,info.path,*function,fold,arguments);
        }
        return 0;
    }
#endif
    frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(rt,*frame.env,info.path,*function,arguments);
    return 0;
}
struct OwnedLexicalClosure {
    std::weak_ptr<Function> owner;
    Environment* root;
    std::shared_ptr<const OwnedClosureProgram> program;
    unsigned section;
    Environment* capture_parent;
    std::vector<Value*> cells;

    bool valid(const Function& function,const Environment& lexical) const noexcept {
        return owner.lock().get()==&function && root==&lexical && lexical.active &&
            function.closure && function.closure->captured && function.closure->parent==capture_parent &&
            !function.replacement && !function.macro && !function.operative && !function.symbol_macro &&
            !function.generic && !function.evaluates_code && !function.evaluates_in_closure &&
            !function.applies_function && !function.calls_function && function.rest_parameter.empty() &&
            function.caller_parameter.empty() && program && section<program->closures.size() &&
            function.body.size()==program->closures[section].body_count &&
            (program->closures[section].parameters.empty()
                ? function.params.empty() && function.types.empty() && function.result_type.empty()
                : verified_untyped_signature(function,program->closures[section].parameters.size()));
    }

    Value operator()(Runtime& rt,Environment& env,const List& arguments) const;
};

Value make_owned_lexical_closure(LexicalControlFrame& frame,unsigned section) {
    auto& rt=*frame.runtime;
    auto& root=NativePairTraceAccess::top_level(rt);
    const auto& program=*frame.owned_closures;
    const auto& closure=program->closures.at(section);
    if (NativePairTraceAccess::has_call_transformer(rt,lexical_control_environment(frame),closure.source))
        throw Error("compiled closure requires canonical fn syntax");
    std::vector<NativePairTraceAccess::CapturedBinding> bindings;
    bindings.reserve(closure.captures.size());
    for (const auto& [name,index]:closure.captures)
        bindings.emplace_back(&name,&frame.slots[index]);
    auto* parent=&lexical_control_environment(frame);
    std::vector<Value*> captured_cells;
    if (!closure.cell_captures.empty()) {
        if (!frame.lexical_cells) throw Error("missing generated lexical binding storage");
        for (const auto index:closure.cell_captures) {
            auto* cell=frame.lexical_cells->bindings.at(index);
            if (!cell) throw Error("missing generated lexical capture");
            captured_cells.push_back(cell);
        }
        parent=frame.lexical_cells->owned ? frame.lexical_cells->owned : &lexical_control_environment(frame);
    }
    auto value=NativePairTraceAccess::make_captured_function(rt,*parent,closure.source,bindings);
    const auto& function=std::get<std::shared_ptr<Function>>(value.data);
    function->native=OwnedLexicalClosure{function,&root,program,section,parent,std::move(captured_cells)};
    return value;
}

void restore_scoped_tail(LexicalControlFrame& frame) {
    if (!frame.successful_self_edges) return;
    if (frame.self_tail_sources[1])
        NativePairTraceAccess::replay_binary_native_tail(*frame.runtime,*frame.recursive_owner,
            *frame.self_tail_sources[0],*frame.self_tail_sources[1],frame.self_tail_history,frame.successful_self_edges);
    else NativePairTraceAccess::repeat_native_tail(*frame.runtime,*frame.recursive_owner,*frame.self_tail_sources[0],
                                                 frame.successful_self_edges);
    frame.successful_self_edges=0;
}


Value run_checked_expression(Runtime&,Environment&,const Value&,const std::string&);

bool control_generated_eval(const Value& source) {
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return false;
    const auto parts=list(source);
    if (parts.size()!=2 || parts[0]!=Value(Symbol{"eval"}) ||
        !std::holds_alternative<Pair>(parts[1].data) || !is_list(parts[1])) return false;
    const auto op=car(parts[1]);
    const auto* name=std::get_if<Symbol>(&op.data);
    if (!name || name->lexical_context) return false;
    constexpr std::string_view generators[]{"control-bind","control-values","control-sequence","control-lambda",
        "control-let","control-loop","control-application","control-callcc","control-effect","control-set","control-compile"};
    return std::find(std::begin(generators),std::end(generators),name->name())!=std::end(generators);
}

Value compile_control_eval(LexicalControlFrame& frame,const native_pair::LexicalControlSite& site,
                           const Function& evaluator,const Value& code) {
    auto& rt=*frame.runtime;
    NativePairTraceAccess::LexicalScopes scopes(rt);
    auto& scope=scopes.push(&lexical_control_environment(frame));
    const auto& bindings=frame.syntax_scopes[site.width];
    struct Visible { const std::string* name; Value* slot; Value initial; };
    std::vector<Visible> visible;
    std::set<std::string_view> names;
    for (auto it=bindings.rbegin();it!=bindings.rend();++it) {
        const auto& [name,index]=*it;
        if (!names.insert(name).second) continue;
        if (index>=frame.slots.size()) throw Error("invalid generated eval binding");
        auto* slot=&frame.slots[index];
        if (frame.lexical_cells && frame.lexical_cells->bindings[index])
            slot=frame.lexical_cells->bindings[index];
        scope.define(name,*slot);
        visible.push_back({&name,slot,*slot});
    }
    const auto copy_assigned=[&] {
        for (auto& binding:visible) {
            auto current=scope.get(*binding.name);
            if (!native_pair::identity_equal(current,binding.initial)) *binding.slot=std::move(current);
        }
    };
    Value result;
    NativePairTraceAccess::run_native_section_path(rt,site.path,[&] {
        NativePairTraceAccess::enter_native_call(rt,evaluator,site.path.back());
        try { result=run_checked_expression(rt,scope,code,"control eval"); }
        catch (...) { copy_assigned(); throw; }
        copy_assigned();
    });
    return result;
}

// A lambda explicitly produced by eval may cross the checked native call
// boundary. Seal its original body onto that fresh lexical function, without
// publishing a temporary definition or changing the function's captured scope.
void compile_fresh_lexical_lambda(Runtime& rt,Environment& activation,const Value& source,Value& value) {
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return;
    const auto form=list(source);
    if (form.size()!=3 || form.front()!=Value(Symbol{"fn"}) || !is_list(form[1]) ||
        NativePairTraceAccess::has_call_transformer(rt,activation,source)) return;
    const auto* binding=std::get_if<std::shared_ptr<Function>>(&value.data);
    if (!binding || !*binding || (*binding)->native) return;
    const auto& fn=*binding;
    const auto params=list(form[1]);
    if (params.size()>8 || !verified_untyped_signature(*fn,params.size()) || fn->closure!=&activation ||
        !fn->debug_name.empty() || !fn->closure->captured || fn->body.size()!=1 || fn->body.front()!=form[2]) return;
    for (std::size_t n=0;n<params.size();++n)
        if (params[n]!=Value(Symbol{fn->params[n]})) return;
    auto& root=NativePairTraceAccess::top_level(rt);
    std::set<std::string> names;
    auto* lexical=fn->closure;
    for (;lexical && lexical!=&root;lexical=lexical->parent)
        for (const auto& entry:lexical->bindings) names.insert(entry.first);
    if (lexical!=&root || names.size()>8) return;
    List signature;
    for (const auto& name:names) signature.emplace_back(Symbol{name});
    laxis::native::PairMachineSink sink;
    native_pair::LexicalControlSections sections;
    auto plan=native_pair::ordered_body_control_plan(Value(signature),std::span(&source,1),&sink,&sections);
    if (!plan || !plan->owned_closures || plan->callbacks.size()!=1 ||
        sections.callbacks.size()!=1 || !plan->callbacks[0].cell_captures.empty()) return;
    PairProgram code;
    code.words=std::move(sections.callbacks.front());
    auto mapping=seal(code);
    const auto entry=reinterpret_cast<Entry>(mapping.get());
    auto program=std::make_shared<const OwnedClosureProgram>(OwnedClosureProgram{
        std::move(mapping),std::move(plan->sites),std::move(plan->callbacks),std::move(plan->literals),{entry},
        std::move(plan->syntax_scopes)});
    fn->native=OwnedLexicalClosure{fn,&root,std::move(program),0,fn->closure->parent,{}};
}

#ifdef LAXIS_PORT_AOT
std::string_view original_meta_selector(std::span<const Value> path) {
    if (path.empty()) return {};
    static const auto attribute=list(read_one(R"LAXIS((defn meta-apply-attribute (definition attribute)
    (let ((transform (eval (read (text+ "meta-attribute-" (car attribute))))))
        (apply transform (cons definition (cdr attribute))))))LAXIS"))[3];
    if (path.back()==list(car(list(attribute)[1]))[1]) return "meta-attribute-";
    static const auto derive=list(read_one(R"LAXIS((defn meta-apply-derive (definition derivation)
    (let ((transform (eval (read (text+ "meta-derive-" derivation)))))
        (funcall transform definition))))LAXIS"))[3];
    if (path.back()==list(car(list(derive)[1]))[1]) return "meta-derive-";
    static const auto typed=list(read_one(R"LAXIS((defn meta-typed-expand (form bindings resolvers)
    (let ((transformer (eval (read (text+ "meta-typed-" (car form))))))
        (funcall transformer (cdr form)
            (map (fn (argument) (native-infer argument bindings resolvers)) (cdr form))))))LAXIS"))[3];
    if (path.back()==list(car(list(typed)[1]))[1]) return "meta-typed-";
    return {};
}

Value prepared_inert_stage_source(Runtime& active,Environment& lexical,const Value& input) {
    std::size_t visited=0;
    const auto inert=[&](auto&& scan,const Value& value,unsigned depth) -> bool {
        if (++visited>4096 || depth>64 || NativePairTraceAccess::has_call_transformer(active,lexical,value))
            return false;
        if (!std::holds_alternative<Pair>(value.data)) return true;
        if (!is_list(value)) return false;
        const auto f=list(value);
        if (f.front()==Value(Symbol{"quote"})) return true;
        return std::all_of(f.begin(),f.end(),[&](const auto& item) { return scan(scan,item,depth+1); });
    };
    if (!inert(inert,input,0)) throw Error("compiled staging requires an authenticated macro expansion");
    return input;
}

Value resolve_native_meta_symbol(LexicalControlFrame& frame,const Value& source,std::string_view prefix,
                                 std::span<const std::pair<std::string,unsigned>> bindings) {
    const auto* name=std::get_if<Symbol>(&source.data);
    if (!name || name->lexical_context || !name->name().starts_with(prefix) || name->name().size()<=prefix.size())
        throw Error("compiled meta selector requires an ordinary prefixed symbol");
    const auto lookup=[&]() -> Value {
        for (auto it=bindings.rbegin();it!=bindings.rend();++it) {
            if (it->first!=name->name()) continue;
            if (it->second>=frame.slots.size()) throw Error("invalid generated meta selector binding");
            return frame.slots[it->second];
        }
        return lexical_control_environment(frame).get(std::string(name->name()));
    };
    auto target=lookup();
    if (symbol_transformer(target)) throw Error("compiled meta selector cannot expand a symbol macro");
    return target;
}
#endif

unsigned invoke_wiki_root_member(void* opaque,unsigned target,const unsigned char* slots,
                                 unsigned count,unsigned site) noexcept {
    auto& frame=*static_cast<LexicalControlFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        using Kind=native_pair::LexicalControlSite::Kind;
        if (site>=frame.sites.size() || target>=frame.slots.size())
            throw Error("invalid generated lexical invocation");
        const auto& call=frame.sites[site];
        if (call.kind==Kind::ScopedBuiltinInvoke) {
            if (target!=call.slot || (!slots && count) ||
                (count>8 && !native_pair::checked_wide_text_arity(call.name,count)
#ifdef LAXIS_PORT_AOT
                 && !(call.name=="text+" && call.path.size()==1 &&
                      native_pair::checked_assistant_diagnostic_text(call.path.front(),count))
#endif
                ))
                throw Error("invalid generated checked builtin call");
            const auto operation=std::get<std::shared_ptr<Function>>(frame.slots[target].data);
            List inputs;
            inputs.reserve(count);
            for (unsigned n=0;n<count;++n) {
                if (slots[n]>=frame.slots.size()) throw Error("invalid generated checked builtin operand");
                inputs.push_back(frame.slots[slots[n]]);
            }
            auto& rt=*frame.runtime;
            auto& env=*frame.env;
            if (call.name=="read" || call.name=="macro?" || call.name=="macroexpand-1" ||
                call.name=="macroexpand-all" || call.name=="macroexpand" || call.name=="eval") {
                if (count!=1 || call.width>=frame.syntax_scopes.size())
                    throw Error("invalid generated lexical syntax scope");
                restore_scoped_tail(frame);
                auto& definition=lexical_control_environment(frame);
                const auto& bindings=frame.syntax_scopes[call.width];
#ifdef LAXIS_PORT_AOT
                static const auto macro_trace_site=read_one("(macroexpand-1 form)");
                static const auto syntax_guard_site=read_one("(eval (at rule 2))");
                static const auto stage_expand_site=read_one("(macroexpand-all definition)");
                if (call.name=="macroexpand-all" && call.path.back()==stage_expand_site) {
                    NativePairTraceAccess::LexicalScopes scopes(rt);
                    auto& lexical=scopes.push(&definition);
                    for (const auto& [name,index]:bindings) {
                        if (index>=frame.slots.size()) throw Error("invalid generated expansion binding");
                        lexical.define(name,frame.slots[index]);
                    }
                    auto expand=[&](Runtime& active,Environment&,const List& arguments) -> Value {
                        return prepared_inert_stage_source(active,lexical,arguments.front());
                    };
                    frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                        rt,env,call.path,*operation,expand,inputs);
                } else if (call.name=="macroexpand-1" && call.path.back()==macro_trace_site) {
                    NativePairTraceAccess::LexicalScopes scopes(rt);
                    auto& lexical=scopes.push(&definition);
                    for (const auto& [name,index]:bindings) {
                        if (index>=frame.slots.size()) throw Error("invalid generated macro trace binding");
                        lexical.define(name,frame.slots[index]);
                    }
                    auto expand=[&](Runtime& active,Environment&,const List& arguments) -> Value {
                        if (!NativePairTraceAccess::checked_native_expander(active,lexical,arguments.front()))
                            throw Error("compiled macro trace requires a native transformer");
                        return NativePairTraceAccess::macroexpand_once(active,lexical,arguments.front());
                    };
                    frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                        rt,env,call.path,*operation,expand,inputs);
                } else if (call.name=="eval" && call.path.back()==syntax_guard_site) {
                    auto resolve=[&](Runtime& active,Environment&,const List& arguments) -> Value {
                        Value value=arguments.front();
                        if (const auto* name=std::get_if<Symbol>(&value.data)) {
                            if (name->lexical_context) throw Error("compiled syntax guard requires an ordinary name");
                            const auto local=std::find_if(bindings.rbegin(),bindings.rend(),
                                [&](const auto& entry){return entry.first==name->name();});
                            if (local!=bindings.rend() && local->second>=frame.slots.size())
                                throw Error("invalid compiled syntax guard binding");
                            value=local==bindings.rend() ? definition.get(std::string(name->name())) :
                                frame.slots[local->second];
                        }
                        const auto* fn=std::get_if<std::shared_ptr<Function>>(&value.data);
                        if (!fn || !*fn || !is_verified_untyped_unary_pair_callable(
                                **fn,NativePairTraceAccess::top_level(active)))
                            throw Error("compiled syntax guard needs a prepared native unary binding");
                        return value;
                    };
                    frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                        rt,env,call.path,*operation,resolve,inputs);
                } else if (const auto prefix=original_meta_selector(call.path); call.name=="eval" && !prefix.empty()) {
                    auto resolve=[&](Runtime&,Environment&,const List& arguments) -> Value {
                        return resolve_native_meta_symbol(frame,arguments.front(),prefix,bindings);
                    };
                    frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                        rt,env,call.path,*operation,resolve,inputs);
                } else
#endif
#ifdef LAXIS_PORT_AOT
                if (call.name=="eval" && frame.checked_source_owner &&
                    original_console_bytecode_link(*frame.checked_source_owner)) {
                    const auto prepare=[](Runtime& active,Environment& console,const List& values) {
                        if (values.size()!=1) throw Error("invalid generated console VM link");
                        return prepare_checked_console_vm_closure(active,console,values.front());
                    };
                    frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                        rt,env,call.path,*operation,prepare,inputs);
                } else
#endif
                if (call.name=="eval" && control_generated_eval(call.path.back())) {
                    frame.slots[target]=compile_control_eval(frame,call,*operation,inputs.front());
                } else if (call.name=="eval") {
                    frame.slots[target]=NativePairTraceAccess::invoke_lexical_primitive(rt,env,
                        definition,call.path,*operation,inputs,bindings,frame.slots,
                        [&](Environment& activation,Value& result) {
                            compile_fresh_lexical_lambda(rt,activation,inputs.front(),result);
                        });
                } else frame.slots[target]=NativePairTraceAccess::invoke_lexical_primitive(rt,env,
                    definition,call.path,*operation,inputs,bindings,frame.slots);
#ifdef LAXIS_PORT_AOT
            } else if (call.name=="native-ir" || call.name=="native-emit-ir") {
                if (count!=1) throw Error("invalid generated compiler operation arity");
                const auto prepared=[&](Runtime& active,Environment&,const List& values) {
                    return NativePairTraceAccess::prepared_stage(active,call.name,values.front());
                };
                frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                    rt,env,call.path,*operation,prepared,inputs);
#endif
            } else if (call.name=="force" || call.name=="make-promise" || call.name=="%make-forward-promise") {
                if (count!=1) throw Error("invalid generated Promise call");
#ifdef LAXIS_PORT_AOT
                // The binding was resolved before evaluating operands. Use that
                // captured function, not a second lookup after their effects.
                auto& verification_scope=frame.budget_closure ? NativePairTraceAccess::top_level(rt) :
                    lexical_control_environment(frame);
                if (NativePairTraceAccess::is_prepared_promise_member(rt,
                        verification_scope,call.name,Value(operation))) {
                    frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(
                        rt,env,call.path,*operation,inputs);
                } else {
                    if (frame.budget_closure)
                        throw Error("compiled budgeted Force lost its verified captured Force");
#endif
                    const auto linked=call.name=="force" ? NativePairTraceAccess::link_bundled_force(rt) :
                        NativePairTraceAccess::link_bundled_promise_constructor(rt,call.name=="%make-forward-promise");
                    frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                        rt,env,call.path,*operation,linked,inputs);
#ifdef LAXIS_PORT_AOT
                }
#endif
            } else if (call.name=="emit-event") {
                const auto dispatch=[&](Runtime& active,Environment& env,const List& args)->Value {
                    arity(args,2);
                    NativePairTraceAccess::require_native_context(active);
                    const auto name=symbol(args[0]);
                    native_pair::NativeEventEntry::validate(active,name);
                    return native_pair::EventEmitEntry::dispatch(active,env,name,args[1],true);
                };
                frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                    rt,env,call.path,*operation,dispatch,inputs);
            } else if (call.name=="advance-time-ms" || call.name=="run-for-ms") {
                const auto advance=[&](Runtime& active,Environment&,const List& args)->Value {
                    arity(args,1);
                    return native_pair::AdvanceTimeEntry::advance_checked(active,integer(args[0]),call.name=="run-for-ms");
                };
                frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                    rt,env,call.path,*operation,advance,inputs);
            } else if (call.name=="force-with-budget") {
#ifdef LAXIS_PORT_AOT
                if (is_verified_pair_callable(*operation,NativePairTraceAccess::top_level(rt))) {
                    frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(
                        rt,env,call.path,*operation,inputs);
                    return 0;
                }
#endif
                const auto linked=link_original_budget_force(rt,operation);
                frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                    rt,env,call.path,*operation,linked,inputs);
#ifdef LAXIS_PORT_AOT
            } else if (call.name=="set-subset-step?" &&
                       verified_compiled_subset_step(Value(operation),lexical_control_environment(frame))) {
                frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(rt,env,call.path,*operation,inputs);
#endif
            } else if (native_pair::checked_closed_bundle(call.name)) {
                const auto linked=link_original_collection_member(*operation);
                frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                    rt,env,call.path,*operation,linked,inputs);
            } else if (call.name=="slot") {
                const auto read=[&](Runtime& active,Environment& diagnostic,const List& arguments) {
                    return NativePairTraceAccess::read_slot_using(active,arguments,
                        [&](const Value& value,const List& forwarded)->Value {
                            const auto& root=NativePairTraceAccess::top_level(active);
                            const auto* binding=std::get_if<std::shared_ptr<Function>>(&value.data);
                            if (!binding || !*binding) throw TypedError(":type-error","expected function");
                            if (NativePairTraceAccess::is_original_bundled_force(active,value))
                                return NativePairTraceAccess::link_bundled_force(active)(active,diagnostic,forwarded);
                            if (!is_verified_pair_callable(**binding,root))
                                throw Error("compiled slot requires an authenticated native callback");
                            return (*binding)->native(active,diagnostic,forwarded);
                        });
                };
                frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                    rt,env,call.path,*operation,read,inputs);
            } else if (call.name=="lazy-vector" || call.name=="lazy-tuple") {
                const auto construct=[&](Runtime& active,Environment& diagnostic,const List& arguments) {
                    return native_pair::construct_lazy_indexed(active,diagnostic,arguments,
                        call.name=="lazy-vector" ? native_pair::LazyIndexedKind::Vector : native_pair::LazyIndexedKind::Tuple,
                        [&](const Value& value,const List& forwarded)->Value {
                            const auto& root=NativePairTraceAccess::top_level(active);
                            if (value!=root.get("new") || !native_pair::canonical_object_call(root,native_pair::ObjectCall::New))
                                throw Error("compiled lazy constructor requires the original new binding");
                            return native_pair::ObjectNewEntry{}(active,diagnostic,forwarded);
                        });
                };
                frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                    rt,env,call.path,*operation,construct,inputs);
            } else if ((call.name=="array-ref" || call.name=="vector-ref" || call.name=="tuple-ref")) {
                const auto read=[&](Runtime& active,Environment& diagnostic,const List& arguments) {
                    const auto force=[&](const Value& value,const List& forwarded)->Value {
                            const auto& root=NativePairTraceAccess::top_level(active);
                            const auto* binding=std::get_if<std::shared_ptr<Function>>(&value.data);
                            if (!binding || !*binding) throw TypedError(":type-error","expected function");
                            const auto& fn=*binding;
                            if (NativePairTraceAccess::is_original_bundled_force(active,value))
                                return NativePairTraceAccess::link_bundled_force(active)(active,diagnostic,forwarded);
                            if (!fn || !is_verified_pair_callable(*fn,root))
                                throw Error("compiled array-ref requires an authenticated native callback");
                            return fn->native(active,diagnostic,forwarded);
                        };
                    if (call.name=="array-ref")
                        return native_pair::ArrayRefEntry{}.read(active,diagnostic,arguments,force);
                    return native_pair::read_lazy_indexed(diagnostic,arguments,
                        call.name=="vector-ref" ? native_pair::LazyIndexedKind::Vector : native_pair::LazyIndexedKind::Tuple,
                        force);
                };
                frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                    rt,env,call.path,*operation,read,inputs);
            } else if (call.name=="mapcar" || call.name=="remove-if-not") {
                if (count!=2) throw Error("invalid generated collection alias call");
                const auto* callback=std::get_if<std::shared_ptr<Function>>(&inputs.front().data);
                const auto& root=NativePairTraceAccess::top_level(rt);
                if (!callback || !*callback ||
                    (!is_verified_pair_callable(**callback,root) &&
                     !native_pair::is_canonical_collection_callback(**callback,1)))
                    throw Error("compiled collection alias requires an authenticated native callback");
                frame.slots[target]=call.name=="mapcar" ?
                    NativePairTraceAccess::map_native_unary(rt,env,call.path,*operation,inputs[0],inputs[1]) :
                    NativePairTraceAccess::filter_native_unary(rt,env,call.path,*operation,inputs[0],inputs[1]);
            } else if (call.name=="reduce") {
#ifdef LAXIS_PORT_AOT
                // A checked callback can create its own condition before it
                // returns. Commit the scanner's pending caller frames first.
                if (frame.segmented_tail_trace) restore_scoped_tail(frame);
#endif
                const auto* callback=std::get_if<std::shared_ptr<Function>>(&inputs.at(0).data);
                if (callback && *callback && native_pair::is_canonical_collection_callback(**callback,2))
                    frame.slots[target]=NativePairTraceAccess::reduce_native_primitive(rt,env,call.path,*operation,inputs);
                else
                    frame.slots[target]=NativePairTraceAccess::reduce_native_verified(rt,env,call.path,*operation,inputs);
            }
#ifdef LAXIS_PORT_AOT
            else if (frame.segmented_tail_trace && (call.name=="text-length" || call.name=="text-find" ||
                                                     call.name=="text-slice" || call.name=="text+")) {
                // These authenticated text entries cannot evaluate or call
                // other Lisp code. Construct their diagnostic scopes only
                // after a failed operation, with pending tail frames restored.
                try { frame.slots[target]=operation->native(rt,env,inputs); }
                catch (...) {
                    const auto failure=std::current_exception();
                    restore_scoped_tail(frame);
                    std::vector<const Value*> ancestors;
                    ancestors.reserve(call.path.size());
                    for (const auto& source:call.path) ancestors.push_back(&source);
                    NativePairTraceAccess::raise(rt,env,ancestors,*operation,failure);
                }
            }
#endif
#ifdef LAXIS_PORT_AOT
            else if (call.name=="host-progress" && frame.checked_source_owner && call.path.size()==1 &&
                     original_studio_assembly_form(*frame.checked_source_owner) &&
                     call.path.front()==frame.checked_source_owner->body.front())
                frame.slots[target]=NativePairTraceAccess::invoke_native_body_item(rt,env,call.path.back(),*operation,inputs);
            else if (call.name=="host-clear-assembly" && frame.checked_source_owner && call.path.size()==1 &&
                     original_studio_parse_source(*frame.checked_source_owner) &&
                     call.path.front()==frame.checked_source_owner->body.front())
                frame.slots[target]=NativePairTraceAccess::invoke_native_body_item(rt,env,call.path.back(),*operation,inputs);
            else if (call.name=="host-clear-assembly" && frame.checked_source_owner && call.path.size()==1 &&
                     original_studio_clean_callback(*frame.checked_source_owner) &&
                     call.path.front()==frame.checked_source_owner->body.front())
                frame.slots[target]=NativePairTraceAccess::invoke_native_body_item(rt,env,call.path.back(),*operation,inputs);
            else if (call.name=="host-write" && original_studio_save_item(frame.checked_source_owner,call.path))
                frame.slots[target]=NativePairTraceAccess::invoke_native_body_item(rt,env,call.path.back(),*operation,inputs);
#endif
            else frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(rt,env,call.path,*operation,inputs);
            return 0;
        }
        if (call.kind==Kind::ScopedForwardInvoke || call.kind==Kind::ScopedNumericForwardInvoke ||
            call.kind==Kind::ScopedApplyInvoke) {
            const bool apply=call.kind==Kind::ScopedApplyInvoke;
            if (site!=target || call.slot>=frame.slots.size() || (!slots && count) ||
                (apply && !count) || count>laxis::native::self_tail_max_arguments)
                throw Error("invalid generated forwarding operation");
            auto& rt=*frame.runtime;
            auto& env=*frame.env;
            restore_scoped_tail(frame);
            auto& lexical=lexical_control_environment(frame);
            const auto* fn=std::get_if<std::shared_ptr<Function>>(&frame.slots[call.slot].data);
            List arguments;
            bool interpreted_callback=false;
            try {
                arguments.reserve(count);
                for (unsigned i=0;i<count;++i) {
                    if (slots[i]>=frame.slots.size()) throw Error("invalid generated forwarding argument");
                    if (apply && i+1==count) {
                        auto tail=list(frame.slots[slots[i]]);
                        arguments.insert(arguments.end(),std::make_move_iterator(tail.begin()),
                                         std::make_move_iterator(tail.end()));
                    } else arguments.push_back(frame.slots[slots[i]]);
                }
                if (!fn || !*fn) throw TypedError(":type-error","expected function");
                const auto canonical_integer_call=[&] {
                    if (arguments.size()!=2 || !(*fn)->body.empty()) return false;
                    const auto& allowed=native_pair::symbolic_integer_operators;
                    const auto op=std::find_if(allowed.begin(),allowed.end(),[&](const auto& item) {
                        return item.first==(*fn)->debug_name;
                    });
                    return op!=allowed.end() && native_pair::bindings_match(lexical,native_pair::mask(op->second)) &&
                        lexical.get((*fn)->debug_name)==frame.slots[call.slot];
                }();
                if (call.kind==Kind::ScopedNumericForwardInvoke && !canonical_integer_call)
                    throw Error("compiled integer funcall requires an original arithmetic binding");
                const auto canonical_pair_accessor=arguments.size()==1 &&
                    native_pair::is_canonical_collection_callback(**fn,1);
                bool canonical_platform_gateway=false;
                bool canonical_source_list_append=false;
                bool canonical_test_render=false;
#ifdef LAXIS_PORT_AOT
                canonical_test_render=apply && !call.path.empty() &&
                    (original_studio_text_render_apply(call.path.back()) ||
                     (frame.checked_source_owner && original_studio_live_candidate_owner(*frame.checked_source_owner))) &&
                    native_pair::canonical_text_plus(lexical) &&
                    lexical.get("text+")==frame.slots[call.slot];
                canonical_source_list_append=apply && !call.path.empty() &&
                    call.path.back()==original_studio_source_list_append() &&
                    native_pair::is_canonical_append(**fn) &&
                    lexical.get("append")==frame.slots[call.slot];

                // The assistant receives this specific host capability as an
                // argument. It cannot turn an ordinary user callback into a
                // trusted host operation or forward a replacement binding.
                const auto* gateway=(*fn)->native.target<native_pair::CheckedHostPrimitive>();
                if (gateway && gateway->name=="platform-call" && !arguments.empty()) {
                    auto& root=NativePairTraceAccess::top_level(rt);
                    canonical_platform_gateway=root.get("platform-call")==frame.slots[call.slot] &&
                        native_pair::canonical_checked_host(root,"platform-call");
                }
#endif
                if (!canonical_integer_call && !canonical_pair_accessor && !canonical_platform_gateway && !canonical_source_list_append && !canonical_test_render) {
                    const auto& callable_root=frame.owned_closures ? NativePairTraceAccess::top_level(rt) : lexical;
#ifdef LAXIS_PORT_AOT
                    // A Console-generated continuation is already interpreted;
                    // a compiled target never falls back to interpretation.
                    interpreted_callback=call.kind!=Kind::ScopedNumericForwardInvoke &&
                        frame.checked_source_owner && !call.path.empty() &&
                        NativePairTraceAccess::is_runtime_interpreted_function(rt,**fn) &&
                        (original_control_callback_site(*frame.checked_source_owner,call.path.back(),
                                                        frame.checked_control_capture) ||
                         (call.kind==Kind::ScopedForwardInvoke &&
                          original_meta_coroutine_callback_site(frame.checked_meta_coroutine_callback,
                                                                call.path.back(),count)));
#endif
                    if (!interpreted_callback) {
                        if (!(*fn)->result_type.empty() || !is_verified_pair_callable(**fn,callable_root) ||
                            !std::all_of((*fn)->types.begin(),(*fn)->types.end(),[](const auto& type) {return type.empty();}))
                            throw Error("compiled forwarding requires an ordinary verified native callable");
                        if ((*fn)->params.size()!=arguments.size())
                            NativePairTraceAccess::raise_native_callback_arity(rt,env,call.path,**fn,arguments.size());
                    }
                }
            } catch (...) {
                NativePairTraceAccess::raise_native_multicall(rt,env,call.path,std::current_exception());
            }
            frame.slots[target]=NativePairTraceAccess::with_native_recursion_depth(rt,[&] {
                if (interpreted_callback)
                    return NativePairTraceAccess::invoke_evaluated_control_callback(
                        rt,env,call.path,frame.slots[call.slot],std::move(arguments));
                return NativePairTraceAccess::invoke_native_multicall(rt,env,call.path,**fn,arguments);
            });
            return 0;
        }
        if (call.kind==Kind::ScopedNamedInvoke || call.kind==Kind::ScopedSelfInvoke || call.kind==Kind::ScopedTailInvoke) {
            if ((!slots && count) || call.slot!=target || target>=frame.sites.size() ||
                count!=frame.sites[target].slot || (!count && call.kind!=Kind::ScopedNamedInvoke) ||
                (count>laxis::native::self_tail_max_arguments
#ifdef LAXIS_PORT_AOT
                 && !(call.kind==Kind::ScopedNamedInvoke &&
                      (checked_alien_travel_call(frame.checked_source_owner,call.name,count) ||
                       (frame.owned_closures && call.name!="alien-travel-command" &&
                        count<=native_pair::ordinary_entry_parameter_limit)))
#endif
                ))
                throw Error("invalid generated native call");
            const auto& binding=frame.slots[target];
            auto fn=std::get<std::shared_ptr<Function>>(binding.data);
            const bool named=call.kind==Kind::ScopedNamedInvoke;
            auto& lexical=lexical_control_environment(frame);
            const auto& binding_root=frame.owned_closures ? NativePairTraceAccess::top_level(*frame.runtime) : lexical;
            if (named && fn->replacement) fn=resolve_replacement(fn);
#ifdef LAXIS_PORT_AOT
            if (named && count>laxis::native::self_tail_max_arguments &&
                call.name!="alien-travel-command" &&
                (fn->generic || !verified_ordinary_entry_signature(*fn,count) ||
                 !is_verified_pair_callable(*fn,binding_root)))
                throw Error("compiled wide call lost its verified ordinary entry");
#endif
            bool checked_named_primitive=false;
#ifdef LAXIS_PORT_AOT
            if (named && call.name=="text+" && count==3 && original_assistant_object_concat(call.path))
                checked_named_primitive=fn->body.empty() && !fn->replacement &&
                    fn->native.target<native_pair::TextPlusEntry>();
            if (named && (call.name=="bytecode-vm-compile" || call.name=="error") &&
                frame.checked_source_owner && original_console_bytecode_link(*frame.checked_source_owner)) {
                checked_named_primitive=call.name=="error" ? canonical_literal_error(lexical)==fn.get() :
                    binding==checked_console_vm_service(*frame.runtime,*frame.env,false);
            }
#endif
            if (named ? (!checked_named_primitive && !is_verified_pair_callable(*fn,binding_root) &&
#ifdef LAXIS_PORT_AOT
                         !((call.name=="agent-goal-open" || call.name=="agent-goal-summary" || call.name=="agent-goal-find") && verified_assistant_goal_entry(*fn,binding_root,count)) &&
                         !is_scoped_wiki_lookup(*fn,binding_root,call.name,count) &&
                         !(call.name=="%wiki-load!" && count==2 && !call.path.empty() &&
                           native_pair::literal_wiki_startup_call(call.path.back()) &&
                           is_verified_wiki_loader(*fn,binding_root)) &&
                         !(call.name=="bootstrap-compile" && count==1 &&
                           verified_studio_bootstrap_callable(*fn,binding_root)) &&
#endif
                         !verified_native_generic(*fn,count,call.name)) :
                (!frame.recursive_code || fn.get()!=frame.recursive_owner || fn->replacement))
                throw Error("compiled expression lost its verified native target: "+call.name);
            // Stage every argument before mutating the parameter slots on a tail edge.
            std::array<Value,native_pair::ordinary_entry_parameter_limit> arguments;
            for (unsigned i=0;i<count;++i) {
                if (slots[i]>=frame.slots.size()) throw Error("invalid generated native call argument");
                arguments[i]=frame.slots[slots[i]];
            }
            if (call.kind==Kind::ScopedTailInvoke) {
                std::move(arguments.begin(),arguments.begin()+count,frame.slots.begin());
                const auto* source=&call.path.back();
#ifdef LAXIS_PORT_AOT
                // The exact four-branch Assistant scanner may switch among
                // more call sites than one two-site trace segment can hold.
                // Keep the compact binary history; materialize once on a
                // third site and begin a fresh segment in source order.
                if (frame.segmented_tail_trace && frame.self_tail_sources[1] &&
                    source!=frame.self_tail_sources[0] && source!=frame.self_tail_sources[1]) {
                    restore_scoped_tail(frame);
                    frame.self_tail_sources={};
                    frame.self_tail_history=0;
                }
#endif
                if (!frame.self_tail_sources[0]) frame.self_tail_sources[0]=source;
                const auto second=source!=frame.self_tail_sources[0];
                if (second) {
                    if (frame.self_tail_sources[1] && frame.self_tail_sources[1]!=source)
                        throw Error("invalid generated arithmetic tail edge");
                    frame.self_tail_sources[1]=source;
                }
                frame.self_tail_history=(frame.self_tail_history<<1)|second;
                ++frame.successful_self_edges;
            } else {
                // A callee can materialize its own condition before returning.
                restore_scoped_tail(frame);
                const List values(std::make_move_iterator(arguments.begin()),std::make_move_iterator(arguments.begin()+count));
                auto& rt=*frame.runtime;
                if (named)
                    frame.slots[target]=NativePairTraceAccess::with_native_recursion_depth(rt,[&] {
                        if (!fn->generic) {
#ifdef LAXIS_PORT_AOT
                            if (call.name=="save-buffer" && original_studio_save_item(frame.checked_source_owner,call.path))
                                return NativePairTraceAccess::invoke_native_body_item(rt,*frame.env,call.path.back(),*fn,values);
#endif
                            return NativePairTraceAccess::invoke_native_multicall(rt,*frame.env,call.path,*fn,values);
                        }
                        std::shared_ptr<Function> method;
                        try {
                            method=resolve_replacement(NativePairTraceAccess::dispatch_generic_using(rt,fn,values,
                                [&](const Value& policy,const List& args)->Value {
                                    const auto* binding=std::get_if<std::shared_ptr<Function>>(&policy.data);
                                    if (!binding || !*binding || !is_verified_pair_callable(**binding,binding_root))
                                        throw Error("compiled generic requires a verified native dispatch policy");
                                    return (*binding)->native(rt,*frame.env,args);
                                }));
                            if (!is_verified_pair_callable(*method,binding_root))
                                throw Error("compiled generic requires an authenticated native method");
                        } catch (...) {
                            NativePairTraceAccess::raise_native_multicall(rt,*frame.env,call.path,std::current_exception());
                        }
                        return NativePairTraceAccess::invoke_native_multicall(rt,*frame.env,call.path,*method,values);
                    });
                else frame.slots[target]=invoke_recursive_control(*frame.recursive_code,rt,*frame.env,call.path,*fn,values);
            }
            return 0;
        }
        if (frame.sites[site].kind==Kind::SequencePartitionInvoke) {
            if (!frame.sequence_recursion || !slots || count!=2 || frame.sites[site].slot!=target ||
                slots[0]>=frame.slots.size() || slots[1]>=frame.slots.size())
                throw Error("invalid generated worker partition");
            const auto operation=std::get<std::shared_ptr<Function>>(frame.slots[target].data);
            frame.slots[target]=invoke_sequence_partition(*frame.sequence_recursion,*frame.env,
                frame.sites[site].path,*operation,List{frame.slots[slots[0]],frame.slots[slots[1]]});
            return 0;
        }
        if (frame.sites[site].kind==Kind::SequenceCallbackInvoke) {
            const auto capture=frame.sites[site].slot;
            if (!slots || count!=1 || slots[0]>=frame.slots.size() || capture>=frame.slots.size())
                throw Error("invalid generated sequence callback call");
            const auto* predicate=std::get_if<std::shared_ptr<Function>>(&frame.slots[capture].data);
            auto& lexical=lexical_control_environment(frame);
            if (!predicate || !*predicate || !is_verified_untyped_unary_pair_callable(**predicate,lexical))
                throw Error("compiled sequence closure requires a verified captured predicate");
            frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(*frame.runtime,*frame.env,
                frame.sites[site].path,**predicate,List{frame.slots[slots[0]]});
            return 0;
        }
        if (frame.sites[site].kind==Kind::SequenceEntryInvoke) {
            if (!slots || count!=frame.sites[target].slot || frame.sites[site].slot!=target)
                throw Error("invalid generated parallel-map recursive entry");
            List operands;
            operands.reserve(count);
            for (unsigned n=0;n<count;++n) {
                if (slots[n]>=frame.slots.size()) throw Error("invalid generated parallel-map argument");
                operands.push_back(frame.slots[slots[n]]);
            }
            const auto fn=std::get<std::shared_ptr<Function>>(frame.slots[target].data);
            frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(
                *frame.runtime,*frame.env,frame.sites[site].path,*fn,operands);
            return 0;
        }
        if (frame.sites[site].kind==Kind::SequenceSelfInvoke) {
            if (!frame.sequence_recursion || !frame.recursive_code || !slots || count!=4 ||
                frame.sites[site].slot!=target || frame.slots[target]!=Value(frame.sequence_recursion->owner))
                throw Error("invalid generated recursive worker call");
            List operands;
            operands.reserve(count);
            for (unsigned n=0;n<count;++n) {
                if (slots[n]>=frame.slots.size()) throw Error("invalid generated recursive worker argument");
                operands.push_back(frame.slots[slots[n]]);
            }
            frame.slots[target]=invoke_sequence_worker(*frame.recursive_code,*frame.sequence_recursion,
                *frame.env,frame.sites[site].path,operands);
            return 0;
        }
        if (frame.sites[site].kind==Kind::WikiBuiltinInvoke) {
            if (target!=site) throw Error("invalid generated Wiki builtin destination");
            return invoke_wiki_builtin(frame,target,slots,count,site);
        }
        if (!frame.wiki_members || frame.sites[site].kind!=Kind::PrivateInvoke || frame.sites[site].slot!=target ||
            frame.sites[target].kind!=Kind::PrivateCapture || count!=frame.sites[target].slot ||
            !slots || count<1 || count>4)
            throw Error("invalid generated Wiki private invocation");
        List arguments;
        for (unsigned i=0;i<count;++i) {
            if (slots[i]>=frame.slots.size()) throw Error("invalid generated Wiki argument slot");
            arguments.push_back(frame.slots[slots[i]]);
        }
        const auto fn=std::get<std::shared_ptr<Function>>(frame.slots[target].data);
        frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(*frame.runtime,*frame.env,
            frame.sites[site].path,*fn,arguments);
        return 0;
    } catch (...) {
        frame.failure_slot=site;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable private_lexical_control_thunks=[] {
    auto table=lexical_control_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::CaptureVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&capture_lexical_control_member<LexicalControlFrame>);
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerified)]=
        reinterpret_cast<std::uintptr_t>(&invoke_lexical_control_member<LexicalControlFrame>);
    return table;
}();

const AddressTable wiki_root_thunks=[] {
    auto table=private_lexical_control_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&invoke_wiki_root_member);
    return table;
}();

template<class Frame>
[[noreturn]] void raise_lexical_control_failure(Frame& frame) {
    auto& rt=*frame.runtime;
    auto& env=*frame.env;
    restore_scoped_tail(frame);
    if (!frame.failure_slot || *frame.failure_slot>=frame.sites.size())
        std::rethrow_exception(frame.failure);
    const auto& site=frame.sites[*frame.failure_slot];
    if (site.kind==native_pair::LexicalControlSite::Kind::Invoke ||
        site.kind==native_pair::LexicalControlSite::Kind::WikiInputInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::RawReadInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::RawWriteInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::ObjectInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::ScopedTextInvoke) {
        const auto& root=lexical_control_environment(frame);
        const auto fn=std::get<std::shared_ptr<Function>>(root.get(site.name).data);
        std::vector<const Value*> path;
        path.reserve(site.path.size());
        for(const auto& part:site.path) path.push_back(&part);
        NativePairTraceAccess::raise(rt,env,path,*fn,frame.failure);
    }
    if (site.kind==native_pair::LexicalControlSite::Kind::ErrorInvoke) {
        std::vector<const Value*> path;
        path.reserve(site.path.size());
        for(const auto& part:site.path) path.push_back(&part);
        NativePairTraceAccess::raise_literal_error(rt,env,path,
            canonical_literal_error(lexical_control_environment(frame)),frame.failure);
    }
    if (site.kind==native_pair::LexicalControlSite::Kind::PrivateInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::ScopedStageInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::ScopedCatchInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::ScopedEvalInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::WikiBuiltinInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::SequenceSelfInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::ScopedNumericForwardInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::ScopedBuiltinInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::ScopedApplyInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::ScopedForwardInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::ScopedSelfInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::ScopedNamedInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::SequenceEntryInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::SequenceCallbackInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::SequencePartitionInvoke ||
        site.kind==native_pair::LexicalControlSite::Kind::Protected ||
        site.kind==native_pair::LexicalControlSite::Kind::NullaryAction)
        std::rethrow_exception(frame.failure);
    NativePairTraceAccess::raise_native_multicall(rt,env,site.path,frame.failure);
}

Value OwnedLexicalClosure::operator()(Runtime& rt,Environment& env,const List& arguments) const {
    NativePairTraceAccess::require_native_context(rt);
    const auto function=owner.lock();
    if (!function || root!=&NativePairTraceAccess::top_level(rt) || !valid(*function,*root))
        throw Error("compiled closure belongs to a different runtime");
    const auto& closure=program->closures[section];
    arity(arguments,closure.parameters.size());
    std::vector<Value> slots(program->sites.size());
    for (const auto& [slot,literal]:program->literals) slots[slot]=literal;
    for (const auto& [name,slot]:closure.captures) slots[slot]=function->closure->get(name);
    for (std::size_t n=0;n<arguments.size();++n) slots[closure.parameters[n]]=arguments[n];
    LexicalControlFrame frame{laxis::native::Frame{slots,{},{},&rt},program->sites,
        nullptr,&env,&wiki_root_thunks,{},{},{}};
    frame.definition_scope=function->closure;
    frame.owned_closures=&program;
#ifdef LAXIS_PORT_AOT
    if (program->control_capture && closure.source==original_control_capture_lambda()) {
        // Keep this separate from other checked owned closures.
        frame.checked_control_capture=true;
        frame.checked_source_owner=function.get();
    }
    if ((program->meta_coroutine_callback==MetaCoroutineCallback::Step &&
         closure.source==original_meta_coroutine_driver_lambda()) ||
        (program->meta_coroutine_callback==MetaCoroutineCallback::Transition &&
         closure.source==original_meta_coroutine_transition_lambda())) {
        // Only these verified owned closures can invoke same-runtime Console callbacks.
        frame.checked_meta_coroutine_callback=program->meta_coroutine_callback;
        frame.checked_source_owner=function.get();
    }
    if ((program->studio_clean && closure.source==original_studio_clean_lambda()) ||
        (program->studio_test_mode && closure.source==original_studio_test_mode_lambda()) ||
        (program->studio_test_plan && closure.source==original_studio_test_plan_lambda()))
        frame.checked_source_owner=function.get();
#endif
    frame.syntax_scopes=program->syntax_scopes;
    // An owned closure can contain inline collection callbacks. They use the
    // same sealed section table and shared site IDs as the enclosing call.
    frame.wiki_callback_plans=program->closures;
    frame.outlined_entries=program->entries;
    if (!cells.empty()) {
        frame.lexical_cells=std::make_unique<ActiveLexicalCells>(rt,slots.size());
        for (std::size_t n=0;n<cells.size();++n)
            frame.lexical_cells->bindings.at(closure.cell_captures[n])=cells[n];
    }
    const auto entry=program->entries[section];
    const auto status=entry(&frame,frame.thunks);
    if (frame.failure) raise_lexical_control_failure(frame);
    if (status) throw Error("native closure entry failed");
    return std::move(slots[closure.result]);
}

template<class Frame,bool Cleanup>
unsigned run_lexical_control_section(void* opaque) {
    auto& frame=*static_cast<Frame*>(opaque);
    const auto section=Cleanup ? frame.cleanups[frame.active_region] : frame.bodies[frame.active_region];
    const auto status=section(&frame,frame.thunks);
    if (frame.failure) raise_lexical_control_failure(frame);
    return status;
}
template<class Frame>
unsigned run_lexical_control_try(void* opaque,unsigned target,unsigned source) noexcept {
    using Kind=native_pair::LexicalControlSite::Kind;
    auto& frame=*static_cast<Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (target>=frame.sites.size() || !frame.runtime || !frame.env)
            throw Error("invalid generated lexical loop source");
        const auto& site=frame.sites[target];
        if (site.kind==Kind::GlobalAssignment) {
            if (source>=frame.slots.size()) throw Error("invalid generated assignment operand");
            frame.slots[target]=lexical_control_environment(frame).assign(site.name,frame.slots[source]);
            return 0;
        }
#ifdef LAXIS_PORT_AOT
        if (site.kind==Kind::StudioGitTabRead || site.kind==Kind::StudioGitTabWrite) {
            if (source>=frame.slots.size()) throw Error("invalid generated Git tab state operand");
            const auto& operand=frame.slots[source];
            auto& lexical=lexical_control_environment(frame);
            static constexpr std::array<std::string_view,14> keys={
                "git-file","git-files","git-files-visible","git-change-view","git-diff-mode","git-diff-style",
                "git-patch","git-output","git-compare-kind","git-compare-left","git-compare-right",
                "git-compare-options","git-file-filter","git-operation-notice"};
            static constexpr std::string_view live_keys[]={
                "dark","active","project","project-prefix","tabs",
                "buffer","panel","sidebar","bottom-visible","execution-mode",
                "compile-selection","output","problems","test-output","query",
                "package-suffix","build-entry","build-report","debug-forms","debug-index",
                "debug-active","debug-breaks","debug-watches","debug-log","debug-timings",
                "debug-paused","runtime-identity","layout-mode-override","ide-initialized","layout-preview",
                "layout-source-origin","window-width","window-height","adaptive-destination","adaptive-prefer",
                "adaptive-chat-pinned","layout-accessory-enabled","layout-panel-sizes","layout-style-edit-key","profile",
                "expanded-folders","selected-module","property-owner","property-key","storage-state",
                "chat-state","chat-models","chat-model","chat-answer","chat-opened",
                "chat-shell","chat-working","chat-focused","chat-history","chat-draft",
                "chat-token-budget","chat-optimization-profile","chat-usage","chat-attachment-label","chat-agents",
                "chat-agent","chat-agent-edit","chat-agent-new","chat-agent-command-name","chat-agent-proposal",
                "observer-dirty","terminal-output","git-output","git-target","git-ready",
                "git-pending","git-deferred","git-file","git-files","git-files-visible",
                "git-change-view","git-diff-mode","git-diff-style","git-patch","git-compare-kind",
                "git-compare-left","git-compare-right","git-compare-options","git-diff-focused","git-diff-tabs",
                "git-diff-tab","git-diff-next","git-file-filter","git-partial-op","git-partial-path",
                "git-partial-root","git-partial-tab","git-partial-hash","git-partial-header","git-partial-hunks",
                "git-partial-hunk","git-partial-selected","git-partial-whole-command","git-auto-refresh","git-watch-notice",
                "git-operation-notice","git-admin-kind","git-admin-source","git-admin-root","git-admin-command",
                "git-admin-description","git-admin-choices","git-admin-target","git-report-kind","git-report-items",
                "git-history-ref","git-history-filter","git-history-filter-value","git-history-mode","git-history-page",
                "git-history-more","git-rebase-base","git-rebase-head","git-rebase-branch","git-rebase-rows",
                "git-rebase-selected","git-bisect-head","git-bisect-branch","git-bisect-fingerprint","git-bisect-good",
                "git-stash-entries","git-stash-selected-ref","git-stash-selected-sha","github-repository","github-mode",
                "github-page","github-request","github-entries","github-selected","github-head",
                "github-draft","github-confirmation","github-request-sequence","github-active-request","git-conflict-path",
                "git-conflict-hash","git-conflict-base","git-conflict-ours","git-conflict-theirs","git-conflict-worktree",
                "git-conflict-view-mode","git-conflict-active","git-conflict-stages","git-editor-enabled","git-editor-blame-enabled",
                "git-editor-prefix","git-editor-mapped","git-editor-status","git-editor-active","git-editor-buffer",
                "git-editor-markers","git-editor-blame","git-editor-notice","changes-output","editor-undo-list",
                "editor-redo-list","editor-last-find","editor-find-offset","editor-find-path","editor-replace-needle"};
            const bool live_state=site.slot==1;
            const auto allowed=live_state ? std::span<const std::string_view>(live_keys) :
                std::span<const std::string_view>(keys);
            const auto named_key=[&](const Value& value)->std::string {
                const auto* key=std::get_if<Symbol>(&value.data);
                if (!key || key->lexical_context || std::find(allowed.begin(),allowed.end(),key->name())==allowed.end())
                    throw Error(live_state ? (site.kind==Kind::StudioGitTabRead ?
                        "unsupported native Studio snapshot key" : "unsupported native Studio restoration key") :
                        "unsupported native Git tab state key");
                return key->name();
            };
            if (site.kind==Kind::StudioGitTabRead) {
                auto value=lexical.get(named_key(operand));
                if (symbol_transformer(value))
                    throw Error("native Git tab state requires a non-transforming binding");
                frame.slots[target]=std::move(value);
            } else {
                if (!is_list(operand)) throw Error("invalid native Git tab assignment");
                const auto entry=list(operand);
                if (entry.size()!=3 || entry[0]!=Value(Symbol{"set"}) || !is_list(entry[2]))
                    throw Error("invalid native Git tab assignment");
                const auto quoted=list(entry[2]);
                if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"}))
                    throw Error("invalid native Git tab state value");
                native_pair::require_unshadowed_managed_syntax(lexical,"set","native Git tab assignment requires original set");
                native_pair::require_unshadowed_managed_syntax(lexical,"quote","native Git tab assignment requires original quote");
                if (NativePairTraceAccess::has_call_transformer(*frame.runtime,lexical,operand) ||
                    NativePairTraceAccess::has_call_transformer(*frame.runtime,lexical,entry[2]))
                    throw Error("native Git tab assignment refuses an active transformer");
                frame.slots[target]=lexical.assign(named_key(entry[1]),quoted[1]);
            }
            return 0;
        }
#endif
        if (site.kind==Kind::TemplateForm) {
            if (source>=frame.slots.size() || site.path.size()!=1)
                throw Error("invalid generated syntax wrapper");
            frame.slots[target]=List{site.path.front(),frame.slots[source]};
            return 0;
        }
        if (site.kind==Kind::TemplateSpliceHead) {
            if (source>=frame.slots.size()) throw Error("invalid generated splice head");
            const auto& value=frame.slots[source];
            if (!is_list(value)) throw Error("expected proper list");
            // Pair spines are immutable, so holding this Value keeps exactly
            // the validated elements without allocating a second temporary list.
            frame.slots[target]=value;
            return 0;
        }
        if (site.kind==Kind::TemplateSplice) {
            if (source>=frame.slots.size() || site.slot>=frame.slots.size())
                throw Error("invalid generated syntax splice");
            const auto values=list(frame.slots[source]);
            auto result=frame.slots[site.slot];
            for (auto item=values.rbegin();item!=values.rend();++item) result=cons(*item,result);
            frame.slots[target]=std::move(result);
            return 0;
        }
        if (site.kind==Kind::TemplatePair) {
            if (site.width>3 || (!(site.width&1u) && source>=frame.slots.size()) ||
                (!(site.width&2u) && site.slot>=frame.slots.size()) || site.path.empty())
                throw Error("invalid generated syntax pair");
            const auto& pattern=*std::get<Pair>(site.path.back().data);
            const auto& left=(site.width&1u) ? pattern.head : frame.slots[source];
            const auto& right=(site.width&2u) ? pattern.tail : frame.slots[site.slot];
            auto pair=cons(left,right);
            pair.origin=site.path.back().origin;
            frame.slots[target]=std::move(pair);
            return 0;
        }
        if (site.kind==Kind::BindLexicalCell) {
            if (!frame.owned_closures || source>=frame.slots.size())
                throw Error("invalid generated lexical binding");
            if (!frame.lexical_cells)
                frame.lexical_cells=std::make_unique<ActiveLexicalCells>(*frame.runtime,frame.slots.size());
            auto& cells=*frame.lexical_cells;
            if (!cells.owned) cells.owned=&cells.scopes.push(&lexical_control_environment(frame));
            // An internal ID, never the source-level symbol. Distinct slots
            // also distinguish shadowed bindings in the same activation.
            auto key=std::string(1,'\0')+std::to_string(target);
            const auto [it,inserted]=cells.owned->bindings.emplace(std::move(key),frame.slots[source]);
            if (!inserted) throw Error("duplicate generated lexical binding");
            cells.bindings[target]=&it->second;
            return 0;
        }
        if (site.kind==Kind::ReadLexicalCell || site.kind==Kind::WriteLexicalCell) {
            if (!frame.lexical_cells || site.slot>=frame.slots.size() || source>=frame.slots.size())
                throw Error("invalid generated lexical binding access");
            auto* cell=frame.lexical_cells->bindings[site.slot];
            if (!cell) throw Error("missing generated lexical binding");
            if (site.kind==Kind::WriteLexicalCell) *cell=frame.slots[source];
            else if (symbol_transformer(*cell))
                throw Error("compiled loop requires a non-transforming lexical local");
            frame.slots[target]=*cell;
            return 0;
        }
        if (site.kind==Kind::OwnedClosure) {
            if (!frame.owned_closures) throw Error("missing generated closure program");
            frame.slots[target]=make_owned_lexical_closure(frame,site.slot);
            return 0;
        }
        if (site.kind==Kind::ScopedStageInvoke) {
            auto& rt=*frame.runtime;
            auto& env=*frame.env;
            auto& lexical=lexical_control_environment(frame);
            if (source>=frame.slots.size() || (site.width!=1 && site.width!=2) ||
                (site.width==2 && site.slot>=frame.slots.size()) || !canonical_wiki_builtin(lexical,site.name))
                throw Error("invalid generated compiler operation");
            const auto fn=std::get<std::shared_ptr<Function>>(lexical.get(site.name).data);
            List args{frame.slots[source]};
            if (site.width==2) args.push_back(frame.slots[site.slot]);
#ifdef LAXIS_PORT_AOT
            if (site.name=="native-ir" || site.name=="native-emit-ir" || site.name=="macroexpand-all") {
                auto let_prepared=[&](Runtime& active,Environment&,const List& values) -> Value {
                    if (site.name=="macroexpand-all")
                        return prepared_inert_stage_source(active,lexical,values.front());
                    if (frame.checked_source_owner && original_studio_bootstrap_compile(*frame.checked_source_owner))
                        return laxis::aot::detail::StudioStageScope::call(active,site.name=="native-emit-ir",values.front());
                    return NativePairTraceAccess::prepared_stage(active,site.name,values.front());
                };
                frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                    rt,env,site.path,*fn,let_prepared,args);
            } else
#endif
            if (site.name=="macroexpand-all") {
                const auto* owner=frame.checked_source_owner;
                if (!owner || owner->params.size()>frame.slots.size())
                    throw Error("invalid generated expansion activation");
                frame.slots[target]=NativePairTraceAccess::invoke_scoped_expander(rt,env,site.path,*owner,*fn,args,
                    frame.slots.first(owner->params.size()));
            } else frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(rt,env,site.path,*fn,args);
            return 0;
        }
        if (site.kind==Kind::ScopedCatchInvoke) {
#ifdef LAXIS_PORT_AOT
            if (const auto* owner=frame.checked_source_owner; owner &&
                (owner->debug_name=="hybrid-form" || owner->debug_name=="bytecode-compile-via-ir")) {
                const auto& lexical=lexical_control_environment(frame);
                native_pair::require_unshadowed_managed_syntax(lexical,"if",
                    "compiled console staging requires unshadowed if syntax");
                native_pair::require_unshadowed_managed_syntax(lexical,"quote",
                    "compiled console staging requires unshadowed quote syntax");
            }
#endif
            if (site.width>=frame.slots.size() || site.slot+1>=frame.outlined_entries.size() ||
                site.slot+1>=frame.wiki_callback_plans.size())
                throw Error("invalid generated catch activation");
            const auto execute=[&](unsigned index) -> Value {
                const auto& section=frame.wiki_callback_plans[index];
                const std::array path{site.path.back(),section.source};
                return NativePairTraceAccess::run_scoped_catch_section(*frame.runtime,path,[&]() -> Value {
                    const auto status=frame.outlined_entries[index](&frame,frame.thunks);
                    if (frame.failure) raise_lexical_control_failure(frame);
                    if (status) throw Error("compiled catch section failed");
                    return frame.slots[section.result];
                });
            };
            try { frame.slots[target]=execute(site.slot); }
            catch (const ConditionError& failure) {
                if (!NativePairTraceAccess::matches_compiled_condition(site.name,failure.condition())) throw;
                frame.failure={}; frame.failure_slot={};
                frame.slots[site.width]=failure.condition();
                frame.slots[target]=execute(site.slot+1);
            }
            return 0;
        }
        if (site.kind==Kind::ScopedEvalInvoke) {
            const auto* owner=frame.checked_source_owner;
            if (!owner || source>=frame.slots.size() || owner->params.size()>frame.slots.size())
                throw Error("invalid generated explicit eval activation");
            auto& lexical=lexical_control_environment(frame);
            const auto evaluator=std::get<std::shared_ptr<Function>>(lexical.get("eval").data);
#ifdef LAXIS_PORT_AOT
            if (owner->debug_name=="meta-stage-run") {
                const auto& expression=frame.slots[source];
                if (!std::holds_alternative<Pair>(expression.data) || !is_list(expression) ||
                    !NativePairTraceAccess::has_inert_expansion(*frame.runtime,lexical,expression))
                    throw Error("compiled stage run requires a supported native expression");
                const auto input=list(expression);
                if (input.size()!=3 || input[0]!=Value(Symbol{"+"}) ||
                    !std::holds_alternative<std::int64_t>(input[1].data) ||
                    !std::holds_alternative<std::int64_t>(input[2].data) ||
                    !native_pair::bindings_match(lexical,native_pair::mask(native_pair::Primitive::Add)))
                    throw Error("compiled stage run supports canonical i64 addition");
                const auto add=std::get<std::shared_ptr<Function>>(lexical.get("+").data);
                const std::array path{site.path.back(),expression};
                frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(
                    *frame.runtime,*frame.env,path,*add,List{input[1],input[2]});
            } else
#endif
            frame.slots[target]=NativePairTraceAccess::evaluate_explicit_native_tail(*frame.runtime,*owner,*evaluator,
                site.path.back(),frame.slots[source],frame.slots.first(owner->params.size()));
            return 0;
        }
        if (site.kind==Kind::ScopedNumericLookup) {
            if (source>=frame.slots.size()) throw Error("invalid generated arithmetic selector");
            const auto* id=std::get_if<Symbol>(&frame.slots[source].data);
            auto& lexical=lexical_control_environment(frame);
            const auto& allowed=native_pair::symbolic_integer_operators;
            const auto op=std::find_if(allowed.begin(),allowed.end(),[&](const auto& item) {
                return id && !id->lexical_context && id->name()==item.first;
            });
            if (op==allowed.end() || !native_pair::bindings_match(lexical,native_pair::mask(op->second)))
                throw Error("compiled arithmetic selector requires an original integer operator");
            frame.slots[target]=lexical.get(std::string(op->first));
            return 0;
        }
        if (site.kind==Kind::ScopedTextInvoke) {
            using namespace native_pair;
            if (source>=frame.slots.size()) throw Error("invalid generated text operand");
            const auto& left=frame.slots[source];
            if (site.name=="text+") {
                frame.slots[target]=text_plus_values(std::span<const Value>(&left,1));
            } else {
                if (site.slot>=frame.slots.size() || site.name!="text-prefix?")
                    throw Error("invalid generated text prefix operand");
                const auto* haystack=std::get_if<Text>(&left.data);
                const auto* needle=std::get_if<Text>(&frame.slots[site.slot].data);
                if (!haystack || !needle) throw Error("expected text");
                frame.slots[target]=text_search_result(TextSearch::Prefix,*haystack->storage,*needle->storage)!=0;
            }
            return 0;
        }
        if (site.kind==Kind::GlobalRead) {
#ifdef LAXIS_PORT_AOT
            if (site.name=="bytecode-vm-run" && frame.checked_source_owner &&
                original_console_bytecode_link(*frame.checked_source_owner)) {
                frame.slots[target]=checked_console_vm_service(*frame.runtime,*frame.env,true);
                return 0;
            }
#endif
            auto value=lexical_control_environment(frame).get(site.name);
#ifdef LAXIS_PORT_AOT
            if (site.name=="host-read" && frame.checked_source_owner &&
                original_studio_fingerprint(*frame.checked_source_owner) && site.path.size()>1 &&
                site.path[site.path.size()-2]==original_studio_fingerprint_map() &&
                !native_pair::canonical_checked_host(lexical_control_environment(frame),"host-read"))
                throw Error("compiled fingerprint requires canonical host-read before reading sources");
            if (site.name=="append" && site.path.size()>1 &&
                site.path[site.path.size()-2]==original_studio_build_prelude_reduce()) {
                const auto* function=std::get_if<std::shared_ptr<Function>>(&value.data);
                if (!function || !*function || !native_pair::is_canonical_append(**function))
                    throw Error("compiled Studio prelude requires canonical append before reading dependency stamps");
            }
            if (site.name=="text+" && site.path.size()>1 &&
                original_studio_text_render_apply(site.path[site.path.size()-2]) &&
                !native_pair::canonical_text_plus(lexical_control_environment(frame)))
                throw Error("compiled Studio formatting requires canonical text+ before formatting results");
            if (site.name=="append" && site.path.size()>1 &&
                site.path[site.path.size()-2]==original_studio_source_list_append()) {
                const auto* function=std::get_if<std::shared_ptr<Function>>(&value.data);
                if (!function || !*function || !native_pair::is_canonical_append(**function))
                    throw Error("compiled source listing requires canonical append before reading manifests");
            }
#endif
            if (symbol_transformer(value)) throw Error("compiled loop requires ordinary global data");
            frame.slots[target]=std::move(value);
            return 0;
        }
        if (site.kind==Kind::WikiPublish) {
            if (!frame.wiki_can_publish || source>=frame.slots.size())
                throw Error("invalid generated Wiki table publication");
            const auto snapshot=frame.slots[source];
            const auto fields=list(snapshot);
            if (fields.size()!=3 || !std::all_of(fields.begin(),fields.end(),[](const auto& field) {
                    return std::holds_alternative<HashMapRef>(field.data);
                })) throw Error("invalid native Wiki snapshot");
            frame.slots[target]=lexical_control_environment(frame).assign("%wiki-tables",snapshot);
            return 0;
        }
        if (site.kind==Kind::WikiInputInvoke) {
            auto& lexical=lexical_control_environment(frame);
            if (source>=frame.slots.size() || !native_pair::canonical_wiki_input(lexical,site.name))
                throw Error("compiled Wiki input lost its original binding");
            List args{frame.slots[source]};
            frame.slots[target]=site.name=="read-text-file"
                ? native_pair::call_runtime_observation(*frame.runtime,*frame.env,
                    native_pair::RuntimeObservation::ReadTextFile,args)
                : native_pair::WikiReadDataEntry{}(*frame.runtime,*frame.env,args);
            return 0;
        }
        if (site.kind==Kind::SequenceClosure) {
            if (!frame.sequence_projection_lifetime || source>=frame.slots.size() ||
                site.slot>=frame.outlined_entries.size() || site.slot>=frame.wiki_callback_plans.size())
                throw Error("invalid generated sequence closure");
            const auto& callback=frame.wiki_callback_plans[site.slot];
            if (callback.parameters.size()!=1) throw Error("invalid sequence closure signature");
            const auto capture_site=std::find_if(frame.sites.begin(),frame.sites.end(),[](const auto& entry) {
                return entry.kind==Kind::SequenceCallbackInvoke;
            });
            if (capture_site==frame.sites.end() || capture_site->slot!=source)
                throw Error("invalid sequence closure capture");
            const auto value=NativePairTraceAccess::make_captured_function(*frame.runtime,
                lexical_control_environment(frame),callback.source,{});
            const auto owner=std::get<std::shared_ptr<Function>>(value.data);
            owner->native=ScopedSequenceProjection{&frame,*frame.sequence_projection_lifetime,
                frame.outlined_entries[site.slot],callback.parameters.front(),source,callback.result,frame.slots[source]};
            frame.slots[target]=value;
            return 0;
        }
        if (site.kind==Kind::ParallelInvoke) {
            if constexpr (!std::is_same_v<Frame,LexicalControlFrame>)
                throw Error("invalid compiled parallel execution context");
            else frame.slots[target]=execute_outlined_parallel(frame,site.slot);
            return 0;
        }
        if (site.kind==Kind::BindValues) {
            if (source>=frame.slots.size() || site.slot>target || site.width>target-site.slot)
                throw Error("invalid generated multiple-value binding");
            const auto values=list(frame.slots[source]);
            if (values.size()!=site.width) throw Error("multiple value count mismatch");
            std::copy(values.begin(),values.end(),frame.slots.begin()+site.slot);
            return 0;
        }
        if (site.kind==Kind::SharedLazyInvoke) {
            if (source>=frame.slots.size()) throw Error("invalid generated shared lazy array source");
            frame.slots[target]=native_pair::is_shared_lazy_array(frame.slots[source]);
            return 0;
        }
        if (site.kind==Kind::ObjectInvoke) {
            if (source>=frame.slots.size()) throw Error("invalid generated lexical loop object source");
            const auto operation=site.name=="object?" ?
                native_pair::ObjectCall::ObjectPredicate : native_pair::ObjectCall::Of;
            frame.slots[target]=native_pair::native_object_call(*frame.runtime,*frame.env,operation,
                List{frame.slots[source]});
            return 0;
        }
        if (site.kind==Kind::NullaryAction) {
            if (source>=frame.slots.size() || !frame.runtime || !frame.env)
                throw Error("invalid generated lexical loop nullary site");
            auto& rt=*frame.runtime;
            auto& env=*frame.env;
            const auto& path=frame.sites[target].path;
            const auto& root=NativePairTraceAccess::top_level(rt);
            const auto* binding=std::get_if<std::shared_ptr<Function>>(&frame.slots[source].data);
            std::shared_ptr<Function> fn;
            try {
                if (!binding || !*binding) throw TypedError(":type-error","expected function");
                fn=*binding;
                if (!fn->params.empty() && is_verified_pair_callable(*fn,root))
                    NativePairTraceAccess::raise_native_callback_arity(rt,env,path,*fn,0);
                if (!is_scoped_pending_action(*fn,root))
                    throw Error("compiled pending arm requires a verified native nullary action");
            } catch (...) {
                NativePairTraceAccess::raise_native_multicall(rt,env,path,std::current_exception());
            }
            frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(rt,env,path,*fn,{});
            return 0;
        }
        const auto found=std::find(frame.protected_sites.begin(),frame.protected_sites.end(),target);
        if (site.kind!=Kind::Protected || found==frame.protected_sites.end() || !frame.thunks)
            throw Error("invalid generated lexical loop protected region");
        const auto region=static_cast<unsigned>(found-frame.protected_sites.begin());
        if (region>=frame.bodies.size() || !frame.bodies[region] || !frame.cleanups[region])
            throw Error("missing generated lexical loop protected entries");
        frame.active_region=region;
        const auto status=laxis_rt_protected_region_v1(opaque,target,
            &run_lexical_control_section<Frame,false>,&run_lexical_control_section<Frame,true>,site.name!="unwind-protect");
        if (frame.failure) frame.failure_slot=target;
        return status;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}

template<bool Write>
unsigned bundled_lexical_raw_slot(void* opaque,unsigned target,unsigned object,unsigned key,
                                  unsigned assigned=0) noexcept {
    auto& frame=*static_cast<BundledLexicalControlFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        using namespace native_pair;
        if (target>=frame.slots.size() || object>=frame.slots.size() || key>=frame.slots.size() ||
            (Write && assigned>=frame.slots.size()))
            throw Error("invalid bundled raw slot source");
        auto& root=*frame.scope->library;
        const auto operation=Write ? ObjectCall::RawSetSlot : ObjectCall::RawSlot;
        if (!canonical_object_call(root,operation))
            throw Error("bundled Force requires canonical raw slot operation");
        List arguments{frame.slots[object],frame.slots[key]};
        if constexpr (Write) arguments.push_back(frame.slots[assigned]);
        frame.slots[target]=native_object_call(*frame.runtime,root,operation,arguments);
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
unsigned bundled_lexical_raw_read(void* frame,unsigned target,unsigned object,unsigned key) noexcept {
    return bundled_lexical_raw_slot<false>(frame,target,object,key);
}
const AddressTable bundled_lexical_control_thunks=[] {
    auto table=private_lexical_control_thunks;
    using laxis::native::PairThunk;
    const auto set=[&](PairThunk slot,auto handler) {
        table[static_cast<unsigned>(slot)]=reinterpret_cast<std::uintptr_t>(handler);
    };
    set(PairThunk::TailGuard,&require_lexical_control_site<BundledLexicalControlFrame>);
    set(PairThunk::TailRebind,&run_lexical_control_try<BundledLexicalControlFrame>);
    set(PairThunk::CaptureVerifiedArgs,&capture_lexical_control_member<BundledLexicalControlFrame>);
    set(PairThunk::InvokeVerified,&invoke_lexical_control_member<BundledLexicalControlFrame>);
    set(PairThunk::GuardedRawSlot,&bundled_lexical_raw_read);
    set(PairThunk::GuardedRawSetSlot,&bundled_lexical_raw_slot<true>);
    return table;
}();

struct VerifiedLexicalControl {
    std::shared_ptr<void> mapping;
    const Function* owner;
    native_pair::LexicalControlPlan plan;
    std::weak_ptr<Function> member;
    std::optional<laxis::native::SharedFinallyCode> protected_code;
    unsigned public_rank;
    WikiRootMembers wiki_members{};
    std::vector<unsigned> outlined_offsets;
    std::shared_ptr<const OwnedClosureProgram> owned_closures{};
    bool budget_closure=false;

    template<bool Bundled>
    Value invoke(Runtime& rt,Environment& env,const List& arguments,const BundledForceScope* scope=nullptr,
                 const SequenceRecursionScope* recursion=nullptr) const {
#ifdef LAXIS_PORT_AOT
        if (!Bundled && owner && plan.scoped_catch && original_studio_bootstrap_compile(*owner)) {
            NativePairTraceAccess::require_native_context(rt);
            laxis::aot::detail::StudioStageScope stage(rt);
            return invoke_plan<Bundled>(rt,env,arguments,scope,recursion);
        }
#endif
        return invoke_plan<Bundled>(rt,env,arguments,scope,recursion);
    }

    template<bool Bundled>
    Value invoke_plan(Runtime& rt,Environment& env,const List& arguments,const BundledForceScope* scope,
                      const SequenceRecursionScope* recursion) const {
        if (recursion) {
            if (!plan.sequence_part || Bundled || !recursion->owner)
                throw Error("invalid isolated native recursive plan");
            NativePairTraceAccess::require_isolated_native_leaf(rt,recursion->runtime);
        } else NativePairTraceAccess::require_native_context(rt);
        arity(arguments,plan.arity);
        std::vector<Value> slots(plan.sites.size());
        std::copy(arguments.begin(),arguments.end(),slots.begin());
        for (const auto& [slot,literal]:plan.literals) slots[slot]=literal;
        const auto* table=Bundled ? &bundled_lexical_control_thunks :
            (plan.wiki_root || plan.sequence_part || plan.sequence_entry || plan.indirect_collection || plan.scoped_recursion ||
             plan.scoped_forward || plan.scoped_catch) ? &wiki_root_thunks :
            (plan.private_member.empty() && plan.recursive_name.empty()) ?
                &lexical_control_thunks : &private_lexical_control_thunks;
        auto* words=static_cast<std::uint32_t*>(mapping.get());
        const auto entry_at=[&](unsigned offset) {
            return offset ? reinterpret_cast<Entry>(words+offset) : nullptr;
        };
        std::array<Entry,2> bodies{},cleanups{};
        if (protected_code) {
            bodies={entry_at(protected_code->body_offset),entry_at(protected_code->second_body_offset)};
            cleanups={entry_at(protected_code->cleanup_offset),entry_at(protected_code->second_cleanup_offset)};
        }
        LexicalControlFrame base{laxis::native::Frame{slots,{},{},&rt},plan.sites,&member,&env,table,
            bodies,cleanups,plan.protected_sites};
        if (plan.ordered_body && owner) base.definition_scope=owner->closure;
        base.budget_closure=budget_closure;
#ifdef LAXIS_PORT_AOT
        base.segmented_tail_trace=plan.segmented_tail_trace;
#endif
        if (owned_closures) base.owned_closures=&owned_closures;
        base.syntax_scopes=plan.syntax_scopes;
        if (plan.scoped_eval || plan.scoped_catch) base.checked_source_owner=owner;
#ifdef LAXIS_PORT_AOT
        if (owner && (original_control_callback_owner(*owner) || original_console_bytecode_link(*owner) || original_studio_save_body(*owner) || original_studio_assembly_form(*owner) ||
                      original_studio_parse_source(*owner) || original_studio_debug_start(*owner) || original_studio_fingerprint(*owner) ||
                      original_studio_test_items(*owner) || original_studio_task_core(*owner) ||
                      original_studio_run_one_test(*owner) || original_alien_session_result_owner(*owner) || original_studio_ui_dispatch_owner(*owner) ||
                      original_studio_live_activate_owner(*owner) || original_studio_live_candidate_owner(*owner) ||
                      original_studio_final_dispatch_owner(*owner) || original_assistant_optimized_owner(*owner)))
            base.checked_source_owner=owner;
#endif
        if (!plan.recursive_name.empty() || plan.sequence_part) {
            base.recursive_owner=recursion ? recursion->owner.get() : owner;
            base.recursive_code=this;
            base.sequence_recursion=recursion;
        }
        std::vector<Entry> callback_entries;
        if (!plan.callbacks.empty()) {
            for (const auto offset:outlined_offsets) callback_entries.push_back(entry_at(offset));
            base.wiki_callback_plans=plan.callbacks;
            base.outlined_entries=callback_entries;
        }
        if (!plan.parallel_groups.empty()) {
            base.parallel_groups=plan.parallel_groups;
            base.literals=plan.literals;
            base.sequence_worker_scope=plan.sequence_part;
        }
        if (plan.wiki_root) {
            base.wiki_members=&wiki_members;
            base.wiki_can_publish=plan.wiki_publish;
        }
        std::shared_ptr<int> sequence_lifetime;
        if (plan.sequence_filter) {
            sequence_lifetime=std::make_shared<int>(0);
            base.sequence_projection_lifetime=&sequence_lifetime;
        }
        auto frame=[&] {
            if constexpr (Bundled) return BundledLexicalControlFrame{std::move(base),scope};
            else return std::move(base);
        }();
        const auto status=reinterpret_cast<Entry>(mapping.get())(&frame,table);
        if (frame.failure) raise_lexical_control_failure(frame);
        if (status) throw Error("native lexical loop entry failed");
        return std::move(slots[plan.result]);
    }
    Value operator()(Runtime& rt,Environment& env,const List& arguments) const {
        if (!plan.recursive_name.empty() || plan.sequence_part)
            return NativePairTraceAccess::with_native_recursion_depth(rt,[&] { return invoke<false>(rt,env,arguments); });
        return invoke<false>(rt,env,arguments);
    }
};
#ifdef LAXIS_PORT_AOT
bool verified_studio_bootstrap_callable(const Function& function,const Environment& lexical) {
    const auto* code=function.native.target<VerifiedLexicalControl>();
    return code && code->owner==&function && code->mapping && code->plan.scoped_catch &&
        function.closure==&lexical && lexical.active && !lexical.parent &&
        !function.replacement && !function.macro && !function.operative && !function.generic &&
        !function.symbol_macro && !function.evaluates_code && !function.evaluates_in_closure &&
        !function.applies_function && !function.calls_function &&
        function.rest_parameter.empty() && function.caller_parameter.empty() &&
        verified_untyped_signature(function,1) && original_studio_bootstrap_compile(function);
}
#endif

std::shared_ptr<Function> authenticate_sequence_clone(const VerifiedLexicalControl& code,const Function& parent,
        Runtime& worker,const Value& candidate) {
    auto& lexical=NativePairTraceAccess::top_level(worker);
    const auto* clone=std::get_if<std::shared_ptr<Function>>(&candidate.data);
    if (!code.plan.sequence_part || parent.debug_name!="parallel-map-part" ||
        !clone || !*clone || clone->get()==&parent || (*clone)->closure!=&lexical ||
        (*clone)->debug_name!=parent.debug_name || (*clone)->params!=parent.params ||
        (*clone)->body!=parent.body || !verified_untyped_signature(**clone,4) ||
        lexical.get("parallel-map-part")!=candidate)
        throw Error("compiled worker lost its authenticated recursive clone");
    const auto* payload=(*clone)->native.target<VerifiedLexicalControl>();
    if (!payload || payload->mapping!=code.mapping || !payload->plan.sequence_part)
        throw Error("compiled worker recursive mapping does not match the live owner");
    return *clone;
}

Value invoke_sequence_worker(const VerifiedLexicalControl& code,const SequenceRecursionScope& scope,
        Environment& env,std::span<const Value> path,const List& operands) {
    auto& rt=*scope.runtime;
    return NativePairTraceAccess::invoke_scoped_native_multicall(rt,env,path,*scope.owner,
        [&](Runtime& runtime,Environment& caller,const List& values) {
            return NativePairTraceAccess::with_native_recursion_depth(runtime,[&] {
                return code.invoke<false>(runtime,caller,values,nullptr,&scope);
            });
        },operands);
}

const Value& sequence_partition_definition(std::string_view name) {
    static const auto definitions=[] {
        std::unordered_map<std::string,Value> members;
        Reader reader(sequence_bootstrap,"lib/sequence.lxs");
        while (auto entry=reader.next()) {
            if (!is_list(*entry)) continue;
            const auto form=list(*entry);
            if (form.size()!=4 || form.front()!=Value(Symbol{"defn"})) continue;
            const auto key=symbol(form[1]);
            if (key=="take" || key=="take-step" || key=="lazy-list?" || key=="drop")
                members.emplace(key,std::move(*entry));
        }
        return members;
    }();
    const auto found=definitions.find(std::string(name));
    if (found==definitions.end()) throw Error("missing original sequence partition definition");
    return found->second;
}

std::shared_ptr<Function> verified_sequence_member(Environment& lexical,std::string_view name) {
    const auto live=lexical.get(std::string(name));
    const auto* binding=std::get_if<std::shared_ptr<Function>>(&live.data);
    const auto definition=list(sequence_partition_definition(name));
    const auto parameters=list(definition[2]);
    const auto valid=[&] {
        if (!binding || !*binding || (*binding)->debug_name!=name ||
            !verified_untyped_signature(**binding,parameters.size()) || (*binding)->body.size()!=1 ||
            (*binding)->body.front()!=definition[3]) return false;
        const auto& fn=**binding;
        if (is_verified_pair_callable(fn,lexical)) return true;
        if (fn.closure!=&lexical || fn.replacement ||
            fn.macro || fn.operative || fn.symbol_macro || fn.generic || fn.evaluates_code ||
            fn.evaluates_in_closure || fn.applies_function || fn.calls_function ||
            !fn.rest_parameter.empty() || !fn.caller_parameter.empty()) return false;
        // Clone metadata may still name the parent as owner. Never invoke
        // that entry here: the eager leaf is re-linked to the worker below.
        if (name=="take-step" || name=="drop") {
            const auto* code=fn.native.target<VerifiedLexicalControl>();
            return code && code->mapping && code->plan.arity==parameters.size() &&
                   (code->plan.scoped_forward || code->plan.recursive_name==name);
        }
        if (name!="take") return false;
        // The scheduler copied a linked imported tree. Its original owner
        // is not callable here; we use only the authenticated source and rank
        // to enter the worker-owned native eager arm.
        using ImportedTake=decltype(prepare_native<false,false,false,false,false,false,false,false,false,true>(
            fn,std::declval<const PairProgram&>()));
        const auto* code=fn.native.target<ImportedTake>();
        return code && code->rank && code->calls.size()==3;
    };
    if (!valid()) throw Error("compiled worker partition requires original verified "+std::string(name)+" binding");
    for (std::size_t n=0;n<parameters.size();++n)
        if ((*binding)->params[n]!=symbol(parameters[n]))
            throw Error("compiled worker partition parameters do not match original source");
    return *binding;
}

struct SequenceLeafCode {
    PairProgram program;
    std::shared_ptr<void> mapping;
#ifdef LAXIS_PORT_AOT
    explicit SequenceLeafCode(const PairProgram& prepared)
        :program(prepared),mapping(seal(program)) {}
#else
    explicit SequenceLeafCode(std::string_view name)
        :program(laxis::native::compile_isolated_self_tail(sequence_partition_definition(name))),mapping(seal(program)) {}
#endif
};
#ifdef LAXIS_PORT_AOT
using SequenceLeafPair=std::array<SequenceLeafCode,2>;
#endif

Value run_sequence_leaf(const SequenceRecursionScope& worker,Environment& env,
        std::span<const Value> path,const Function& leaf,const List& arguments,const SequenceLeafCode& code) {
    auto& rt=*worker.runtime;
    auto& lexical=NativePairTraceAccess::top_level(rt);
    const auto untransformed=[&](auto&& scan,const Value& form)->bool {
        if (NativePairTraceAccess::has_call_transformer(rt,lexical,form)) return false;
        if (!std::holds_alternative<Pair>(form.data)) return true;
        const auto parts=list(form);
        return std::all_of(parts.begin()+1,parts.end(),[&](const auto& value) {
            return scan(scan,value);
        });
    };
    if (!untransformed(untransformed,leaf.body.front()))
        throw Error("compiled worker partition refuses an active transformer");
    const auto entry=prepare_native<false,false,false,false,true>(leaf,code.program,{},code.mapping,worker.runtime);
    return NativePairTraceAccess::invoke_scoped_native_multicall(rt,env,path,leaf,entry,arguments);
}

Value invoke_sequence_partition(const SequenceRecursionScope& worker,Environment& env,
        std::span<const Value> path,const Function& partition,const List& args) {
    if (partition.debug_name=="drop") {
#ifdef LAXIS_PORT_AOT
        const auto leaves=std::static_pointer_cast<const SequenceLeafPair>(worker.prepared_leaves);
        if (!leaves) throw Error("missing prepared drop worker leaf");
        const auto& drop_code=(*leaves)[0];
#else
        static const SequenceLeafCode drop_code("drop");
#endif
        return run_sequence_leaf(worker,env,path,partition,args,drop_code);
    }
    auto& runtime=*worker.runtime;
    auto& lexical=NativePairTraceAccess::top_level(runtime);
    if (partition.debug_name!="take" || !is_list(args[1]))
        throw Error("compiled native worker take requires an eager list");
    // A verified original lazy-list? is false for an eager list. Invoke the
    // original take-step arm, rather than copying the list traversal here.
    const auto predicate=verified_sequence_member(lexical,"lazy-list?");
    const auto parts=list(partition.body.front());
    const auto test=list(predicate->body.front());
    if (!native_pair::canonical_object_call(lexical,native_pair::ObjectCall::ObjectPredicate) ||
        NativePairTraceAccess::has_call_transformer(runtime,lexical,partition.body.front()) ||
        NativePairTraceAccess::has_call_transformer(runtime,lexical,parts[1]) ||
        NativePairTraceAccess::has_call_transformer(runtime,lexical,predicate->body.front()) ||
        NativePairTraceAccess::has_call_transformer(runtime,lexical,test[1]) ||
        NativePairTraceAccess::has_call_transformer(runtime,lexical,parts[3]))
        throw Error("compiled eager take requires original untransformed dispatch");
#ifdef LAXIS_PORT_AOT
    const auto leaves=std::static_pointer_cast<const SequenceLeafPair>(worker.prepared_leaves);
    if (!leaves) throw Error("missing prepared take worker leaf");
    const auto& take_step_code=(*leaves)[1];
#else
    static const SequenceLeafCode take_step_code("take-step");
#endif
    return NativePairTraceAccess::invoke_scoped_native_multicall(runtime,env,path,partition,
        [&](Runtime&,Environment& context,const List& input) {
            const auto take_step=verified_sequence_member(lexical,"take-step");
            return run_sequence_leaf(worker,context,{&parts[3],1},*take_step,
                List{input[0],input[1],Nil{}},take_step_code);
        },args);
}

Value invoke_recursive_control(const VerifiedLexicalControl& code,Runtime& rt,Environment& env,
                               std::span<const Value> path,const Function& owner,const List& arguments) {
    return NativePairTraceAccess::invoke_scoped_native_multicall(rt,env,path,owner,code,arguments);
}

Function::Native prepare_lexical_control(const Function& fn,const PairProgram& program,
                                         native_pair::LexicalControlPlan plan) {
    if (program.arity!=plan.arity || program.slots!=plan.sites.size() ||
        program.result_slot!=plan.result || program.dependencies)
        throw Error("invalid generated lexical loop plan");
    if ((!plan.protected_sites.empty())!=program.shared_finally.has_value())
        throw Error("invalid generated lexical loop protected section metadata");
    if (const auto& code=program.shared_finally) {
        const auto second=plan.protected_sites.size()==2;
        if (!code->body_offset || code->body_offset>=code->cleanup_offset ||
            code->cleanup_offset>=program.words.size() ||
            (second && (code->cleanup_offset>=code->second_body_offset ||
                        code->second_body_offset>=code->second_cleanup_offset ||
                        code->second_cleanup_offset>=program.words.size())) ||
            (!second && (code->second_body_offset || code->second_cleanup_offset)))
            throw Error("invalid generated lexical loop protected section offsets");
    }
    const auto rank=plan.public_force ? 3u : 0u; // force -> %force-promise -> %forward-cycle? -> %forward-next.
    const auto& callbacks=program.outlined_offsets;
    if (callbacks.size()!=plan.callbacks.size() || !std::is_sorted(callbacks.begin(),callbacks.end()) ||
        std::adjacent_find(callbacks.begin(),callbacks.end())!=callbacks.end() ||
        (!callbacks.empty() && (!callbacks.front() || callbacks.back()>=program.words.size())))
        throw Error("invalid generated Wiki callback offsets");
    auto mapping=seal(program);
    std::shared_ptr<const OwnedClosureProgram> owned;
    if (plan.owned_closures) {
        std::vector<Entry> entries;
        entries.reserve(callbacks.size());
        for (const auto offset:callbacks)
            entries.push_back(reinterpret_cast<Entry>(static_cast<std::uint32_t*>(mapping.get())+offset));
        owned=std::make_shared<const OwnedClosureProgram>(OwnedClosureProgram{
            mapping,plan.sites,plan.callbacks,plan.literals,std::move(entries),plan.syntax_scopes
#ifdef LAXIS_PORT_AOT
            ,original_studio_clean(fn),original_studio_test_mode(fn),original_studio_test_plan(fn),
             original_alien_dispatch_member(fn,original_control_capture_definition()),
             original_meta_coroutine_callback_owner(fn)
#endif
        });
    }
    return VerifiedLexicalControl{std::move(mapping),&fn,std::move(plan),{},program.shared_finally,rank,{},callbacks,owned};
}

bool is_private_cycle_callable(const Function& fn,const Environment& root) noexcept {
    const auto* code=fn.native.target<VerifiedLexicalControl>();
    return code && code->owner==&fn && code->mapping && !code->protected_code &&
           fn.debug_name=="%forward-cycle?" && fn.closure==&root &&
           !root.parent && root.active && fn.params.size()==2 && fn.types.size()==2 &&
           fn.types[0].empty() && fn.types[1].empty() && fn.result_type.empty() &&
           !fn.replacement && !fn.macro && !fn.operative && !fn.generic &&
           fn.rest_parameter.empty() && code->plan.private_member=="%forward-next";
}

bool is_private_force_callable(const Function& fn,const Environment& root) noexcept {
    const auto* code=fn.native.target<VerifiedLexicalControl>();
    return code && code->owner==&fn && code->mapping && code->protected_code &&
           code->protected_code->second_cleanup_offset && fn.debug_name=="%force-promise" &&
           fn.closure==&root && !root.parent && root.active &&
           fn.params.size()==1 && fn.types.size()==1 && fn.types[0].empty() && fn.result_type.empty() &&
           !fn.replacement && !fn.macro && !fn.operative && !fn.generic &&
           fn.rest_parameter.empty() && code->plan.private_member=="%forward-cycle?";
}
unsigned* public_force_rank(Function::Native& native,const Function& owner) noexcept {
    auto* entry=native.target<VerifiedLexicalControl>();
    return entry && entry->owner==&owner && entry->plan.public_force ? &entry->public_rank : nullptr;
}
const unsigned* public_force_rank(const Function::Native& native,const Function& owner) noexcept {
    auto* entry=native.target<VerifiedLexicalControl>();
    return entry && entry->owner==&owner && entry->plan.public_force ? &entry->public_rank : nullptr;
}

bool is_live_dictionary_key_set(const Function& fn,const Environment& root);
bool is_original_dictionary_key_set(const Function& fn,const Environment& root);
struct PrivateTailCallFrame : laxis::native::TwoSiteTailFrame {
    std::span<const laxis::native::CallSite> calls;
    std::span<const std::weak_ptr<Function>> members;
    std::span<const Site> sites;
    Environment* diagnostic;
    Function::Native* bundled_force=nullptr;
};
void replay_private_tail(PrivateTailCallFrame& frame) {
    if (!frame.successful_edges) return;
    NativePairTraceAccess::replay_binary_native_tail(*frame.runtime,*frame.owner,frame.sites[frame.first].form,
        frame.sites[frame.second].form,frame.history,frame.successful_edges);
    frame.successful_edges=0;
    frame.history=0;
}
const laxis::native::CallSite* private_tail_call_site(const PrivateTailCallFrame& frame,
                                                        unsigned target,unsigned arity) {
    const auto it=std::find_if(frame.calls.begin(),frame.calls.end(),[&](const auto& site) {
        return site.slot==target && site.arity==arity;
    });
    return it==frame.calls.end() ? nullptr : &*it;
}
unsigned capture_private_tail_member(void* opaque,unsigned target,unsigned arity) noexcept {
    auto& frame=*static_cast<PrivateTailCallFrame*>(opaque);
    if (frame.failure) return 1;
    const auto* site=private_tail_call_site(frame,target,arity);
    try {
        if (!site || !frame.runtime || !frame.diagnostic || !frame.owner || target>=frame.slots.size() ||
            frame.failure_slot!=laxis::native::verified_two_site_tail_marker)
            throw Error("invalid generated private lexical tail capture");
        auto& root=NativePairTraceAccess::top_level(*frame.runtime);
        const auto name=symbol(car(site->path.back()));
        const auto binding=root.get(name);
        if (frame.bundled_force && name=="force" && arity==1) {
            if (!NativePairTraceAccess::is_original_bundled_force(*frame.runtime,binding))
                throw Error("compiled lazy take requires the original bundled force binding");
            if (!*frame.bundled_force)
                *frame.bundled_force=NativePairTraceAccess::link_bundled_force(*frame.runtime);
            frame.slots[target]=binding;
            return 0;
        }
        const auto* live=std::get_if<std::shared_ptr<Function>>(&binding.data);
        const auto member=frame.members[site-frame.calls.data()].lock();
        const bool dictionary=frame.calls.size()==1 && arity==1 && name=="%wiki-key-set";
        if (!live || !member || *live!=member || (dictionary ? !is_live_dictionary_key_set(*member,root) :
            !is_verified_untyped_pair_rank_below(*member,root,arity,1)))
            throw Error("compiled private call requires original verified module member: "+name);
        frame.slots[target]=binding;
        return 0;
    } catch (...) {
        const auto failure=std::current_exception();
        try {
            replay_private_tail(frame);
            if (site) {
                auto path=site->path;
                path.push_back(car(path.back()));
                NativePairTraceAccess::raise_native_multicall(*frame.runtime,*frame.diagnostic,path,failure);
            }
            std::rethrow_exception(failure);
        } catch (...) {
            frame.failure_slot=target;
            frame.failure=std::current_exception();
            return 1;
        }
    }
}
unsigned invoke_private_tail_member(void* opaque,unsigned target,const unsigned char* slots,unsigned arity) noexcept {
    using namespace laxis::native;
    auto& frame=*static_cast<PrivateTailCallFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        // The helper may signal or inspect its enclosing trace. Restore successful
        // tail sites before entering that ordinary native call scope.
        replay_private_tail(frame);
        if (frame.calls.size()==1) {
            const auto* site=private_tail_call_site(frame,target,arity);
            if (!site || arity!=1 || !slots || *slots>=frame.slots.size() ||
                car(site->path.back())!=Value(Symbol{"%wiki-key-set"}))
                throw Error("invalid generated private dictionary tail-call site");
            const auto fn=std::get<std::shared_ptr<Function>>(frame.slots[target].data);
            frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(*frame.runtime,*frame.diagnostic,
                site->path,*fn,List{frame.slots[*slots]});
            return 0;
        }
        if (frame.bundled_force) {
            const auto* site=private_tail_call_site(frame,target,arity);
            if (!site || !slots) throw Error("invalid generated lazy take call site");
            if (car(site->path.back())==Value(Symbol{"force"})) {
                if (arity!=1 || *slots>=frame.slots.size() || !*frame.bundled_force)
                    throw Error("invalid generated lazy take force operands");
                const auto fn=std::get<std::shared_ptr<Function>>(frame.slots[target].data);
                frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                    *frame.runtime,*frame.diagnostic,site->path,*fn,*frame.bundled_force,List{frame.slots[*slots]});
                return 0;
            }
        }
        MultiCallFrame call{CrossCallFrame{
            SelfTailFrame{Frame{frame.slots,{},verified_multicall_frame_marker,frame.runtime},frame.owner},
            nullptr,nullptr,frame.diagnostic,0,1},frame.calls};
        const auto status=laxis_rt_invoke_verified_multicall_v1(&call,target,slots,arity);
        if (!status) return 0;
        frame.failure_slot=call.failure_slot;
        frame.failure=call.failure;
        return status;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable private_tail_thunks=[] {
    auto table=two_site_let_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::CaptureVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&capture_private_tail_member);
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&invoke_private_tail_member);
    return table;
}();
unsigned require_private_nested_let(void* opaque,unsigned target) noexcept {
    const auto offset=laxis::native::tail_let_guard_site-target;
    if (offset>=2) return laxis::native::require_two_site_tail(opaque,target);
    auto& frame=*static_cast<PrivateTailCallFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (!frame.bundled_force || frame.failure_slot!=laxis::native::verified_two_site_tail_marker ||
            !frame.runtime || frame.sites.size()!=frame.slots.size()+2)
            throw Error("invalid generated lazy take lexical guard");
        native_pair::require_managed_let_syntax(NativePairTraceAccess::top_level(*frame.runtime));
        return 0;
    } catch (...) {
        frame.failure_slot=static_cast<unsigned>(frame.slots.size())+offset;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable lazy_take_thunks=[] {
    auto table=private_tail_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::TailGuard)]=
        reinterpret_cast<std::uintptr_t>(&require_private_nested_let);
    return table;
}();
struct WikiIntersectFilter {
    native_pair::DictionaryFilterSource plan;
    Function::Native callback;
    unsigned slot;
};
struct WikiIntersectFrame : PrivateTailCallFrame {
    const WikiIntersectFilter* filter;
};
unsigned execute_wiki_intersect_filter(void* opaque,unsigned target,unsigned source,unsigned captured) noexcept {
    auto& frame=*static_cast<WikiIntersectFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (!frame.filter || target!=frame.filter->slot || source>=target || captured>=target)
            throw Error("invalid generated Wiki intersection filter site");
        replay_private_tail(frame);
        auto& root=NativePairTraceAccess::top_level(*frame.runtime);
        const auto positions=source_call_path(frame.sites,target);
        std::vector<Value> path;
        for (const auto* form:positions) path.push_back(*form);
        if (!native_pair::canonical_filter(root))
            NativePairTraceAccess::raise_native_multicall(*frame.runtime,*frame.diagnostic,path,
                std::make_exception_ptr(Error("compiled filter requires canonical filter binding")));
        if (NativePairTraceAccess::has_call_transformer(*frame.runtime,root,frame.filter->plan.lambda)) {
            path.push_back(frame.filter->plan.lambda);
            NativePairTraceAccess::raise_native_multicall(*frame.runtime,*frame.diagnostic,path,
                std::make_exception_ptr(Error("compiled filter requires canonical fn syntax")));
        }
        const auto callable=instantiate_dictionary_filter(*frame.runtime,root,frame.filter->plan,
            frame.filter->callback,frame.slots[captured]);
        frame.slots[target]=NativePairTraceAccess::filter_native_unary(*frame.runtime,*frame.diagnostic,path,
            callable,frame.slots[source]);
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable wiki_intersect_thunks=[] {
    auto table=private_tail_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::GuardedTextMap)]=
        reinterpret_cast<std::uintptr_t>(&execute_wiki_intersect_filter);
    return table;
}();
struct VerifiedPrivateLexicalTail {
    std::shared_ptr<void> mapping;
    const Function* owner;
    std::vector<Site> sites;
    std::vector<laxis::native::CallSite> calls;
    std::vector<std::weak_ptr<Function>> members;
    std::array<unsigned,2> edges;
    unsigned slots, result, dependencies;
    bool lazy=false;
    unsigned lazy_rank=0;
    mutable Function::Native bundled_force;

    template<class Invoke>
    Value invoke(Runtime& rt,Environment& env,const List& arguments,Invoke native) const {
        using namespace laxis::native;
        NativePairTraceAccess::require_native_context(rt);
        auto& root=NativePairTraceAccess::top_level(rt);
        if (!native_pair::bindings_match(root,dependencies))
            throw Error("compiled pairs require canonical primitive bindings");
        if (lazy)
            native_pair::require_unshadowed_managed_syntax(root,"if","compiled lazy take requires unshadowed if syntax");
        arity(arguments,3);
        std::vector<Value> values(arguments.begin(),arguments.end());
        for (const auto& argument:arguments)
            if (symbol_transformer(argument)) throw Error("compiled private tail requires ordinary arguments");
        values.resize(slots);
        PrivateTailCallFrame frame{
            TwoSiteTailFrame{SelfTailFrame{Frame{values,{},verified_two_site_tail_marker,&rt},owner,0,slots},
                edges[0],edges[1]},calls,members,sites,&env,lazy ? &bundled_force : nullptr};
        const auto status=native(frame);
        if (frame.failure) {
            if (std::any_of(calls.begin(),calls.end(),[&](const auto& call) {return call.slot==frame.failure_slot;}))
                std::rethrow_exception(frame.failure);
            replay_private_tail(frame);
            const auto failed=frame.failure_slot.value();
            if (failed<3 || failed>=sites.size()) throw Error("missing generated private tail failure site");
            const auto path=source_call_path(sites,failed);
            const auto op=symbol(car(*path.back()));
            if (op=="let" || op==owner->debug_name ||
                (op=="filter" && !native_pair::canonical_filter(root)) ||
                (op=="raw-slot" && !native_pair::canonical_object_call(root,native_pair::ObjectCall::RawSlot)) ||
                (op=="cdr" && !native_pair::bindings_match(root,native_pair::mask(native_pair::Primitive::Cdr))) ||
                (op=="car" && !native_pair::bindings_match(root,native_pair::mask(native_pair::Primitive::Car))) ||
                (op=="dictionary-get" && !native_pair::canonical_dictionary_call(root,native_pair::DictionaryCall::Get))) {
                NativePairTraceAccess::native_failure_expression(rt,*path.back());
                std::rethrow_exception(frame.failure);
            }
            const auto function=std::get<std::shared_ptr<Function>>(root.get(op).data);
            NativePairTraceAccess::raise(rt,env,path,*function,frame.failure);
        }
        if (status) throw Error("native private lexical tail entry failed");
        return values[result];
    }
    Value operator()(Runtime& rt,Environment& env,const List& args) const {
        return invoke(rt,env,args,[&](PrivateTailCallFrame& frame) {
            return reinterpret_cast<Entry>(mapping.get())(&frame,lazy ? &lazy_take_thunks : &private_tail_thunks);
        });
    }
};
unsigned* lazy_take_rank(Function::Native& native,const Function& fn) noexcept {
    auto* tail=native.target<VerifiedPrivateLexicalTail>();
    return tail && tail->lazy && tail->owner==&fn ? &tail->lazy_rank : nullptr;
}
const unsigned* lazy_take_rank(const Function::Native& native,const Function& fn) noexcept {
    const auto* tail=native.target<VerifiedPrivateLexicalTail>();
    return tail && tail->lazy && tail->owner==&fn ? &tail->lazy_rank : nullptr;
}
struct VerifiedWikiIntersect {
    VerifiedPrivateLexicalTail tail;
    WikiIntersectFilter filter;
    Value operator()(Runtime& rt,Environment& env,const List& args) const {
        return tail.invoke(rt,env,args,[&](PrivateTailCallFrame& frame) {
            WikiIntersectFrame scoped{frame,&filter};
            const auto status=reinterpret_cast<Entry>(tail.mapping.get())(&scoped,&wiki_intersect_thunks);
            frame=static_cast<PrivateTailCallFrame&>(scoped);
            return status;
        });
    }
};
Function::Native prepare_private_lexical_tail(const Function& fn,const PairProgram& program,
                                              std::span<const native_pair::VerifiedImportSite> descriptors) {
    const auto intersection=fn.debug_name=="%wiki-intersect" && descriptors.size()==1 &&
        descriptors.front().name=="%wiki-key-set" && descriptors.front().arity==1;
    const auto lazy=fn.debug_name=="lazy-take-step" && descriptors.size()==3 &&
        descriptors[0].name=="lazy-list?" && descriptors[0].arity==1 &&
        descriptors[1].name=="force" && descriptors[1].arity==1 &&
        descriptors[2].name=="take-step" && descriptors[2].arity==3;
    if (program.arity!=3 || (!intersection && !lazy && descriptors.size()!=4) || program.slots>64 ||
        program.result_slot>=program.slots || (!intersection && program.owned_captured_call))
        throw Error("invalid generated private lexical tail metadata");
    std::vector<Site> sites(program.arity);
    const auto scopes=lazy ? 2u : 1u;
    if (map_lexical_let_sites(fn.body.front(),sites)!=scopes || sites.size()!=program.slots+scopes ||
        car(sites.back().form)!=Value(Symbol{"let"}))
        throw Error("invalid generated private lexical tail source sites");
    auto calls=map_import_tree(sites,program,descriptors,intersection);
    std::array<unsigned,2> edges{};
    unsigned count=0;
    for (auto i=program.arity;i<program.slots;++i) {
        if (!std::holds_alternative<Pair>(sites[i].form.data) ||
            car(sites[i].form)!=Value(Symbol{fn.debug_name})) continue;
        if (count==edges.size() || !sites[i].tail_branch)
            throw Error("invalid private lexical self edge");
        edges[count++]=i;
    }
    if ((intersection || lazy) && count==1) edges[count++]=edges[0];
    if (count!=edges.size()) throw Error("missing private lexical self edge");
    VerifiedPrivateLexicalTail result{seal(program),&fn,std::move(sites),std::move(calls),
        std::vector<std::weak_ptr<Function>>(descriptors.size()),edges,program.slots,program.result_slot,program.dependencies,lazy,0,{}};
    if (!intersection) return result;
    if (!program.owned_captured_call || program.owned_predicate || program.owned_iterator || program.retained_bigint_slots)
        throw Error("invalid generated Wiki intersection callback metadata");
    const auto& child_info=*program.owned_captured_call;
    if (child_info.slot<program.arity || child_info.slot>=program.slots || !child_info.word_offset ||
        child_info.word_offset>=program.words.size() ||
        child_info.word_count!=program.words.size()-child_info.word_offset ||
        child_info.slots!=3 || child_info.result_slot!=2 || child_info.dependencies)
        throw Error("invalid generated Wiki intersection child");
    const auto& filter=result.sites[child_info.slot].form;
    const auto fields=list(filter);
    if (fields.size()!=3 || fields.front()!=Value(Symbol{"filter"}))
        throw Error("invalid generated Wiki filter source");
    const auto parts=list(fields[1]);
    const auto predicate=list(parts[2]);
    auto plan=native_pair::named_dictionary_filter_form(filter,List{fields[2],predicate[1]});
    if (!plan) throw Error("invalid generated Wiki filter callback source");
    Function shape;
    shape.params={plan->captured,symbol(car(parts[1]))};
    shape.body.push_back(parts[2]);
    auto* address=static_cast<std::uint32_t*>(result.mapping.get())+child_info.word_offset;
    auto child_entry=std::shared_ptr<void>(result.mapping,address);
    PairProgram child;
    child.arity=2;
    child.slots=child_info.slots;
    child.result_slot=child_info.result_slot;
    child.dependencies=child_info.dependencies;
    auto callback=prepare_predicate_code(shape,child,std::move(child_entry));
    return VerifiedWikiIntersect{std::move(result),WikiIntersectFilter{std::move(*plan),std::move(callback),child_info.slot}};
}
bool is_live_dictionary_key_set(const Function& fn,const Environment& root) {
    const auto* entry=fn.native.target<VerifiedDictionaryMapPairs>();
    return entry && entry->owner==&fn && fn.debug_name=="%wiki-key-set" && fn.closure==&root &&
        !fn.replacement && !fn.generic && !fn.macro && !fn.operative && !fn.symbol_macro &&
        fn.rest_parameter.empty() && fn.params.size()==1 && fn.types.size()==1 && fn.types.front().empty() &&
        fn.result_type.empty();
}
bool is_original_dictionary_key_set(const Function& fn,const Environment& root) {
    if (!is_live_dictionary_key_set(fn,root) || fn.body.size()!=1 ||
        !native_pair::named_dictionary_map_pairs_form(fn.body.front(),fn.params.front()))
        return false;
    const auto lambda=list(list(fn.body.front())[1])[1];
    return list(list(lambda)[2])[2]==Value(true);
}
bool is_original_wiki_normalizer(const Function& fn,const Environment& root) {
    const auto* entry=fn.native.target<VerifiedTextMap>();
    if (!entry || entry->owner!=&fn || fn.debug_name!="%wiki-lower" || fn.closure!=&root ||
        fn.replacement || fn.generic || fn.macro || fn.operative || fn.symbol_macro ||
        !fn.rest_parameter.empty() || !verified_untyped_signature(fn,1) || fn.body.size()!=1)
        return false;
    const Value body=List{Symbol{"codepoints->text"},List{Symbol{"map"},Symbol{"%wiki-lower-code"},
        List{Symbol{"text->codepoints"},Symbol{fn.params.front()}}}};
    return fn.body.front()==body && entry->outer==body;
}
struct PrivateDictionaryFrame : laxis::native::Frame {
    const std::weak_ptr<Function>* member;
    const Value* outer;
    const Value* inner;
    Environment* diagnostic;
    unsigned callback;
};
unsigned capture_private_dictionary_member(void* opaque,unsigned target,unsigned arity) noexcept {
    auto& frame=*static_cast<PrivateDictionaryFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (arity!=1 || target!=frame.callback || target>=frame.slots.size() || !frame.runtime)
            throw Error("invalid generated private dictionary capture");
        auto& root=NativePairTraceAccess::top_level(*frame.runtime);
        const bool normalize=frame.inner!=nullptr;
        const auto& call=normalize ? *frame.inner : *frame.outer;
        const auto* name=normalize ? "%wiki-lower" : "%wiki-key-set";
        try {
            const auto binding=root.get(name);
            const auto* live=std::get_if<std::shared_ptr<Function>>(&binding.data);
            const auto member=frame.member->lock();
            if (!live || !member || *live!=member ||
                !(normalize ? is_original_wiki_normalizer(*member,root) : is_live_dictionary_key_set(*member,root)) ||
                (normalize && NativePairTraceAccess::has_call_transformer(*frame.runtime,root,call)))
                throw Error(std::string("compiled private call requires original verified module member: ")+name);
            frame.slots[target]=binding;
        } catch (...) {
            if (normalize) {
                const std::array path{*frame.outer,call,car(call)};
                NativePairTraceAccess::raise_native_multicall(*frame.runtime,*frame.diagnostic,path,std::current_exception());
            }
            const std::array path{call,car(call)};
            NativePairTraceAccess::raise_native_multicall(*frame.runtime,*frame.diagnostic,path,std::current_exception());
        }
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
unsigned invoke_private_dictionary_member(void* opaque,unsigned target,const unsigned char* slots,unsigned arity) noexcept {
    auto& frame=*static_cast<PrivateDictionaryFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (arity!=1 || target!=frame.callback || target>=frame.slots.size() || !slots || *slots>=target)
            throw Error("invalid generated private dictionary invocation");
        const auto fn=std::get<std::shared_ptr<Function>>(frame.slots[target].data);
        if (frame.inner) {
            const std::array path{*frame.outer,*frame.inner};
            frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(*frame.runtime,*frame.diagnostic,
                path,*fn,List{frame.slots[*slots]});
        } else frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(*frame.runtime,*frame.diagnostic,
            {frame.outer,1},*fn,List{frame.slots[*slots]});
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable private_dictionary_import_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::CaptureVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&capture_private_dictionary_member);
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&invoke_private_dictionary_member);
    return table;
}();
struct VerifiedPrivateDictionaryImport {
    const Function* owner;
    std::shared_ptr<void> mapping;
    std::weak_ptr<Function> member;
    std::vector<Site> sites;
    unsigned result;
    native_pair::PrivateDictionaryOrder order;
    Value operator()(Runtime& runtime,Environment& env,const List& arguments) const {
        NativePairTraceAccess::require_native_context(runtime);
        arity(arguments,2);
        for (const auto& value:arguments)
            if (symbol_transformer(value)) throw Error("compiled private dictionary requires ordinary arguments");
        std::array<Value,6> values{arguments[0],arguments[1]};
        const bool normalize=order==native_pair::PrivateDictionaryOrder::NormalizeThenLookup;
        if (normalize && NativePairTraceAccess::has_call_transformer(
                runtime,NativePairTraceAccess::top_level(runtime),sites[result].form)) {
            NativePairTraceAccess::native_failure_expression(runtime,sites[result].form);
            throw Error("compiled dictionary-get requires ordinary call syntax");
        }
        const auto callback=normalize ? 2u : result;
        PrivateDictionaryFrame frame{laxis::native::Frame{std::span(values).first(sites.size()),{},std::nullopt,&runtime},
            &member,&sites[result].form,normalize ? &sites[callback].form : nullptr,&env,callback};
        const auto status=reinterpret_cast<Entry>(mapping.get())(&frame,&private_dictionary_import_thunks);
        if (frame.failure) {
            const auto failed=frame.failure_slot.value();
            if (failed==callback) std::rethrow_exception(frame.failure);
            if (failed<2 || failed>result) throw Error("invalid generated private dictionary failure site");
            const auto path=source_call_path(sites,failed);
            const auto name=symbol(car(*path.back()));
            auto& root=NativePairTraceAccess::top_level(runtime);
            using namespace native_pair;
            const auto canonical=name=="car" ? bindings_match(root,mask(Primitive::Car)) :
                canonical_dictionary_call(root,DictionaryCall::Get);
            if (!canonical) {
                NativePairTraceAccess::native_failure_expression(runtime,*path.back());
                std::rethrow_exception(frame.failure);
            }
            const auto callee=std::get<std::shared_ptr<Function>>(root.get(name).data);
            NativePairTraceAccess::raise(runtime,env,path,*callee,frame.failure);
        }
        if (status) throw Error("compiled private dictionary call entry failed");
        return values[result];
    }
};
Function::Native prepare_private_dictionary_import(const Function& fn,const PairProgram& program,native_pair::PrivateDictionaryImport plan) {
    std::vector<Site> sites(2);
    const auto result=map_sites(plan.call,sites);
    const bool normalize=plan.order==native_pair::PrivateDictionaryOrder::NormalizeThenLookup;
    if (program.arity!=2 || program.slots!=(normalize ? 5u : 6u) ||
        program.result_slot+1!=program.slots || program.dependencies ||
        sites.size()!=program.slots || static_cast<unsigned>(result)!=program.result_slot ||
        (normalize && sites[2].form!=plan.lookup))
        throw Error("invalid generated private dictionary call metadata");
    return VerifiedPrivateDictionaryImport{&fn,seal(program),{},std::move(sites),program.result_slot,plan.order};
}
struct PrivateScannerFrame : laxis::native::MultiCallFrame {
    const std::string* name;
    const std::weak_ptr<Function>* member;
};
unsigned capture_private_scanner(void* opaque,unsigned target,unsigned arity) noexcept {
    using namespace native_pair;
    auto& frame=*static_cast<PrivateScannerFrame*>(opaque);
    if (frame.failure) return 1;
    const auto& path=frame.calls.front().path;
    try {
        if (target!=PrivateScannerResult || arity!=3)
            throw Error("invalid generated private scanner capture");
        auto& root=NativePairTraceAccess::top_level(*frame.runtime);
        const auto binding=root.get(*frame.name);
        const auto* live=std::get_if<std::shared_ptr<Function>>(&binding.data);
        const auto member=frame.member->lock();
        if (!live || !member || *live!=member || member->replacement ||
            !member->native.target<VerifiedPrivateLexicalTail>())
            throw Error("compiled private call requires original verified module member: "+*frame.name);
        frame.slots[target]=binding;
        return 0;
    } catch (...) {
        try {
            const std::array scoped{path.front(),car(path.front())};
            NativePairTraceAccess::raise_native_multicall(*frame.runtime,*frame.diagnostic_env,scoped,
                std::current_exception());
        } catch (...) {
            frame.failure_slot=target;
            frame.failure=std::current_exception();
            return 1;
        }
    }
}
unsigned decode_private_scanner_text(void* opaque,unsigned target,unsigned step,unsigned input) noexcept {
    using namespace native_pair;
    auto& frame=*static_cast<PrivateScannerFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (target!=PrivateScannerDecoded || input!=PrivateScannerArgument ||
            step!=static_cast<unsigned>(laxis::native::TextMapStep::Decode))
            throw Error("invalid generated private text decode site");
        auto& root=NativePairTraceAccess::top_level(*frame.runtime);
        if (!canonical_text_to_codepoints(root))
            throw Error("compiled text->codepoints requires canonical text->codepoints binding");
        frame.slots[target]=text_codepoint_list(frame.slots[input]);
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable private_scanner_thunks=[] {
    auto table=multicall_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::CaptureVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&capture_private_scanner);
    table[static_cast<unsigned>(laxis::native::PairThunk::GuardedTextMap)]=
        reinterpret_cast<std::uintptr_t>(&decode_private_scanner_text);
    return table;
}();
struct VerifiedPrivateScanner {
    std::shared_ptr<void> mapping;
    const Function* owner;
    std::string name;
    std::weak_ptr<Function> member;
    laxis::native::CallSite call;
    Value decode;

    Value operator()(Runtime& rt,Environment& env,const List& arguments) const {
        using namespace native_pair;
        using namespace laxis::native;
        NativePairTraceAccess::require_native_context(rt);
        arity(arguments,1);
        std::array<Value,PrivateScannerSlots> slots;
        slots[PrivateScannerArgument]=arguments.front();
        if (symbol_transformer(slots[PrivateScannerArgument]))
            throw Error("compiled private scanner requires an ordinary argument");
        PrivateScannerFrame frame{MultiCallFrame{CrossCallFrame{
            SelfTailFrame{Frame{slots,{},verified_multicall_frame_marker,&rt},owner},
            nullptr,nullptr,&env,0,1},std::span(&call,1)},&name,&member};
        const auto status=reinterpret_cast<Entry>(mapping.get())(&frame,&private_scanner_thunks);
        if (frame.failure) {
            if (frame.failure_slot!=PrivateScannerDecoded) std::rethrow_exception(frame.failure);
            auto& root=NativePairTraceAccess::top_level(rt);
            if (!canonical_text_to_codepoints(root)) {
                NativePairTraceAccess::native_failure_expression(rt,decode);
                std::rethrow_exception(frame.failure);
            }
            const auto function=std::get<std::shared_ptr<Function>>(root.get("text->codepoints").data);
            const std::array path{&call.path.front(),&decode};
            NativePairTraceAccess::raise(rt,env,path,*function,frame.failure);
        }
        if (status) throw Error("native private scanner entry failed");
        return slots[PrivateScannerResult];
    }
};
Function::Native prepare_private_scanner(const Function& fn,const PairProgram& program,native_pair::PrivateScannerImport plan) {
    using namespace native_pair;
    if (program.arity!=1 || program.slots!=PrivateScannerSlots ||
        program.result_slot!=PrivateScannerResult || program.dependencies)
        throw Error("invalid generated private scanner metadata");
    return VerifiedPrivateScanner{seal(program),&fn,std::move(plan.name),{},
        {PrivateScannerResult,3,{std::move(plan.call)}},std::move(plan.decode)};
}
bool is_wiki_root_member(const Function& fn,const Environment& root,std::size_t index) {
    if (index>=native_pair::wiki_root_members.size()) return false;
    const auto& [name,count]=native_pair::wiki_root_members[index];
    const auto body_size=index==10 ? 4u : index==9 || index==11 || index==17 ? 2u : 1u;
    if (fn.debug_name!=name || fn.closure!=&root || !verified_untyped_signature(fn,count) ||
        fn.replacement || fn.generic || fn.macro || fn.operative || fn.symbol_macro ||
        !fn.rest_parameter.empty() || fn.body.size()!=body_size) return false;
    switch (index) {
    case 0:
        return is_verified_untyped_pair_callable(fn,root,2) && fn.body.front()==Value(List{
            Symbol{"if"},Symbol{fn.params[0]},Unit{},List{Symbol{"error"},Symbol{fn.params[1]}}});
    case 1: return is_original_wiki_normalizer(fn,root);
    case 2: if (const auto* code=fn.native.target<VerifiedPrivateScanner>()) return code->owner==&fn; break;
    case 3: if (const auto* code=fn.native.target<VerifiedWikiJoin>()) return code->owner==&fn; break;
    case 4: if (const auto* code=fn.native.target<VerifiedWikiIntersect>()) return code->tail.owner==&fn; break;
    case 5: return is_verified_untyped_pair_callable(fn,root,2);
    case 6: return is_original_dictionary_key_set(fn,root);
    case 7: return is_verified_untyped_pair_callable(fn,root,1);
    case 8: case 9:
        if (const auto* code=fn.native.target<VerifiedLexicalControl>())
            return code->owner==&fn && code->plan.wiki_payload;
        break;
    case 13:
        if (const auto* code=fn.native.target<VerifiedLexicalControl>())
            return code->owner==&fn && code->plan.wiki_root;
        break;
    case 14: case 15: case 16: {
        if (is_verified_untyped_pair_callable(fn,root,count)) return true;
        using CheckedLexicalTail=decltype(prepare_native<false,false,true,false,true,false,false,false,
            false,false,false,false,false,native_pair::ObjectCall::Identity,false,false,true>(
            std::declval<const Function&>(),std::declval<const PairProgram&>()));
        return native_pair::literal_named_lexical_tail(name,fn.body.front()) &&
               fn.native.target<CheckedLexicalTail>()!=nullptr;
    }
    case 10: case 11: case 12: case 17:
        if (const auto* code=fn.native.target<VerifiedLexicalControl>())
            return code->owner==&fn && code->plan.wiki_loader;
        break;
    }
    return false;
}
void link_private_forward_import(Function& fn,const Environment& root,
                                 const Environment& staged,std::span<const std::shared_ptr<Function>> members) {
    if (auto* prepared=fn.native.target<VerifiedPrivateForwardImport>()) {
        if (prepared->owner!=&fn) throw Error("invalid generated private forward call owner");
        prepared->member=link_private_forward_member(prepared->name,root,staged,members,prepared->predicate);
    } else if (auto* control=fn.native.target<VerifiedLexicalControl>(); control && control->plan.wiki_root) {
        if (control->owner!=&fn) throw Error("invalid generated Wiki root owner");
        for (std::size_t i=0;i<native_pair::wiki_root_members.size();++i) {
            const auto name=native_pair::wiki_root_members[i].first;
            const auto needed=std::any_of(control->plan.sites.begin(),control->plan.sites.end(),[&](const auto& site) {
                return site.kind==native_pair::LexicalControlSite::Kind::PrivateCapture && site.name==name;
            });
            if (needed)
                control->wiki_members[i]=link_private_native_member(std::string(name),staged,members,
                    [&](const Function& target) { return is_wiki_root_member(target,root,i); });
        }
    } else if (auto* control=fn.native.target<VerifiedLexicalControl>();
               control && !control->plan.private_member.empty()) {
        if (control->owner!=&fn) throw Error("invalid generated lexical loop private call owner");
        if (control->plan.private_member=="%forward-cycle?")
            control->member=link_private_native_member(control->plan.private_member,staged,members,
                [&](const Function& target) { return is_private_cycle_callable(target,root); });
        else if (control->plan.public_force && control->plan.private_member=="%force-promise")
            control->member=link_private_native_member(control->plan.private_member,staged,members,
                [&](const Function& target) { return is_private_force_callable(target,root); });
        else control->member=link_private_forward_member(control->plan.private_member,root,staged,members);
    } else if (auto* lookup=fn.native.target<VerifiedPrivateDictionaryImport>()) {
        if (lookup->owner!=&fn) throw Error("invalid generated private key-set call owner");
        if (lookup->order==native_pair::PrivateDictionaryOrder::NormalizeThenLookup)
            lookup->member=link_private_native_member("%wiki-lower",staged,members,
                [&](const Function& target) { return is_original_wiki_normalizer(target,root); });
        else lookup->member=link_private_native_member("%wiki-key-set",staged,members,
            [&](const Function& target) { return is_original_dictionary_key_set(target,root); });
    } else if (auto* scanner=fn.native.target<VerifiedPrivateScanner>()) {
        if (scanner->owner!=&fn) throw Error("invalid generated private scanner owner");
        scanner->member=link_private_native_member(scanner->name,staged,members,[](const Function& target) {
            return target.native.target<VerifiedPrivateLexicalTail>()!=nullptr;
        });
    } else if (auto* wiki=fn.native.target<VerifiedWikiIntersect>()) {
        auto& tail=wiki->tail;
        if (tail.owner!=&fn || tail.members.size()!=1)
            throw Error("invalid generated Wiki intersection owner");
        tail.members[0]=link_private_native_member("%wiki-key-set",staged,members,
            [&](const Function& target) { return is_original_dictionary_key_set(target,root); });
    } else if (auto* tail=fn.native.target<VerifiedPrivateLexicalTail>()) {
        if (tail->owner!=&fn) throw Error("invalid generated private lexical tail owner");
        for (std::size_t i=0;i<tail->calls.size();++i) {
            const auto& call=tail->calls[i];
            const auto name=symbol(car(call.path.back()));
            if (tail->lazy && name=="force") continue;
            tail->members[i]=link_private_native_member(name,staged,members,
                [&](const Function& target) {return is_verified_untyped_pair_rank_below(target,root,call.arity,1);});
        }
        if (tail->lazy) tail->lazy_rank=1;
    }
}

#ifdef LAXIS_PORT_AOT
const Value& original_assistant_goal_summary_source() {
    static const auto declaration=read_one(R"LAXIS((defn agent-goal-summary ()
    (text+ "Goal: " agent-goal-objective "\nState: " agent-goal-status
        "\nCriteria: " (- (length agent-goal-criteria) (length (agent-goal-open))) "/" (length agent-goal-criteria) " evidence-linked"
        "\n" (assistant-join (map (fn (item) (text+ (car item) " [" (at item 1) "] " (at item 2))) agent-goal-criteria) "\n"))))LAXIS");
    return declaration;
}

const Value& original_assistant_goal_find_source() {
    static const auto declaration=read_one(R"LAXIS((defn agent-goal-find (criterion)
    (filter (fn (item) (eq? (car item) criterion)) agent-goal-criteria)))LAXIS");
    return declaration;
}

bool verified_assistant_goal_entry(const Function& fn,const Environment& root,unsigned arity) {
    static const Value open=read_one(R"LAXIS((filter (fn (item) (not (eq? (at item 1) "evidence-linked"))) agent-goal-criteria))LAXIS");
    static const Value summary=list(original_assistant_goal_summary_source())[3];
    static const Value find=list(original_assistant_goal_find_source())[3];
    const auto& body=fn.debug_name=="agent-goal-open" ? open :
        fn.debug_name=="agent-goal-summary" ? summary : find;
    const auto exact_parameters=fn.debug_name=="agent-goal-find" ?
        arity==1 && fn.params.size()==1 && fn.params[0]=="criterion" &&
            fn.types.size()==1 && fn.types[0].empty() :
        arity==0 && fn.params.empty() && fn.types.empty();
    const auto* code=fn.native.target<VerifiedLexicalControl>();
    return exact_parameters && fn.closure==&root && root.active && !root.parent &&
        fn.body.size()==1 && fn.body.front()==body && !fn.macro && !fn.operative && !fn.generic && !fn.replacement &&
        !fn.evaluates_code && !fn.evaluates_in_closure && !fn.symbol_macro &&
        fn.result_type.empty() && fn.rest_parameter.empty() && fn.caller_parameter.empty() &&
        code && code->owner==&fn && code->mapping && code->plan.arity==arity && code->plan.ordered_body && !code->plan.wiki_root && code->plan.callbacks.size()==1;
}
#endif

bool named_nested_tail(const Function& fn) {
    if (fn.params.empty() || fn.params.size()!=fn.types.size() || fn.body.size()!=1 ||
        !fn.result_type.empty() || !fn.rest_parameter.empty() ||
        !std::all_of(fn.types.begin(),fn.types.end(),[](const auto& type){return type.empty();}))
        return false;
    List signature;
    for (const auto& name:fn.params) signature.emplace_back(Symbol{name});
    return native_pair::literal_named_nested_tail(Value(std::move(signature)),fn.debug_name,fn.body.front());
}
auto prepare_nested_tail(const Function& fn,const PairProgram& program) {
    return prepare_native<false,false,true,false,true,false,false,false,false,false,false,false,false,
                          native_pair::ObjectCall::Identity,false,false,false,true>(fn,program);
}
Function::Native prepare_checked_native(const Function& fn,const PairProgram& program,const Environment& root) {
    if (program.ordinary_lexical_entry) {
        if (!verified_ordinary_entry_signature(fn,static_cast<unsigned>(fn.params.size())))
            throw Error("ordinary native lexical entry requires a verified signature");
        List parameters;
        for (const auto& parameter:fn.params) parameters.emplace_back(Symbol{parameter});
        if (auto plan=native_pair::ordinary_lexical_control_plan(Value(parameters),fn.body))
            return prepare_lexical_control(fn,program,std::move(*plan));
        throw Error("invalid ordinary native lexical entry metadata");
    }
    if (fn.debug_name=="laxis-cond-expand" && verified_untyped_signature(fn,1)) {
        const auto params=Value(List{Symbol{fn.params.front()}});
        if (auto plan=native_pair::cond_expander_control_plan(fn.debug_name,params,fn.body))
            return prepare_lexical_control(fn,program,std::move(*plan));
    }
    if (fn.result_type.empty() &&
        std::all_of(fn.types.begin(),fn.types.end(),[](const auto& type) { return type.empty(); })) {
        List parameters;
        for (const auto& parameter:fn.params) parameters.emplace_back(Symbol{parameter});
        if (auto plan=native_pair::wiki_loader_control_plan(fn.debug_name,Value(parameters),fn.body)) {
            if (plan->reads_wiki_tables && !root.bindings.contains("%wiki-tables"))
                throw Error("compiled Wiki requires its declared table binding");
            return prepare_lexical_control(fn,program,std::move(*plan));
        }
    }
    if (fn.debug_name=="parallel-map-part" || fn.debug_name=="parallel-map" || fn.debug_name=="parallel-filter") {
        List parameters;
        for (const auto& parameter:fn.params) parameters.emplace_back(Symbol{parameter});
        if (auto plan=native_pair::sequence_part_control_plan(fn.debug_name,Value(parameters),fn.body))
            return prepare_lexical_control(fn,program,std::move(*plan));
    }
    if (fn.result_type==":i64" && fn.params.size()==fn.types.size() && fn.body.size()>1 &&
        std::all_of(fn.types.begin(),fn.types.end(),[](const auto& type) { return type==":i64"; })) {
        List parameters;
        for (std::size_t n=0;n<fn.params.size();++n)
            parameters.emplace_back(List{Symbol{fn.params[n]},Symbol{fn.types[n]}});
        if (auto plan=native_pair::typed_observation_control_plan(Value(parameters),fn.body))
            return prepare_lexical_control(fn,program,std::move(*plan));
    }
    if (fn.debug_name=="%wiki-join" && fn.params.size()==2 && fn.types.size()==2 &&
        fn.types[0].empty() && fn.types[1].empty() && fn.result_type.empty())
        if (auto plan=native_pair::wiki_join_source(List{Symbol{fn.params[0]},Symbol{fn.params[1]}},fn.body.front()))
            return prepare_wiki_join(fn,program,std::move(*plan));
    if (program.owned_captured_call && fn.body.size()==1) {
        List parameters;
        for (const auto& parameter:fn.params) parameters.emplace_back(Symbol{parameter});
        if (native_pair::literal_named_captured_call_factory(Value(parameters),fn.body.front()))
            return prepare_captured_call_factory(fn,program);
    }
    if (fn.result_type.empty() &&
        std::all_of(fn.types.begin(),fn.types.end(),[](const auto& t) { return t.empty(); })) {
        List parameters;
        for (const auto& parameter:fn.params) parameters.emplace_back(Symbol{parameter});
#ifdef LAXIS_PORT_AOT
        if (!native_pair::assistant_tail_sites(fn.debug_name,Value(parameters),fn.body) &&
            !native_pair::original_meta_equal_frame(fn.debug_name,Value(parameters),fn.body))
#endif
        if (auto plan=native_pair::ordered_body_control_plan(Value(parameters),fn.body)) {
            if (plan->reads_wiki_tables && !root.bindings.contains("%wiki-tables"))
                throw Error("compiled Wiki requires its declared table binding");
            return prepare_lexical_control(fn,program,std::move(*plan));
        }
    }
    if (fn.debug_name=="%wiki-check-entry") {
        List parameters;
        for (const auto& parameter:fn.params) parameters.emplace_back(Symbol{parameter});
        if (auto plan=native_pair::wiki_entry_control_plan(Value(parameters),fn.body))
            return prepare_lexical_control(fn,program,std::move(*plan));
        throw Error("unsupported native Wiki entry validation source");
    }
    if (fn.debug_name=="%wiki-payload") {
        List parameters;
        for (const auto& parameter:fn.params) parameters.emplace_back(Symbol{parameter});
        if (auto plan=native_pair::wiki_payload_control_plan(Value(parameters),fn.body.front()))
            return prepare_lexical_control(fn,program,std::move(*plan));
        throw Error("unsupported native Wiki payload source");
    }
    if (fn.debug_name=="%wiki-root-keys") {
        List parameters;
        for (const auto& parameter:fn.params) parameters.emplace_back(Symbol{parameter});
        if (auto plan=native_pair::wiki_root_control_plan(Value(parameters),fn.body.front()))
            return prepare_lexical_control(fn,program,std::move(*plan));
        throw Error("unsupported native Wiki root source");
    }
    if (fn.debug_name=="lazy-take-step" && fn.params.size()==3) {
        List signature;
        for (const auto& name:fn.params) signature.emplace_back(Symbol{name});
        const auto imports=native_pair::literal_named_lazy_take_imports(Value(std::move(signature)),fn.debug_name,fn.body.front());
        if (!imports.empty()) return prepare_private_lexical_tail(fn,program,imports);
    }
    if (named_nested_tail(fn)) return prepare_nested_tail(fn,program);
    if (fn.params.size()==2 && fn.types.size()==2 && fn.types[0].empty() && fn.types[1].empty() &&
        fn.result_type.empty())
        if (auto plan=native_pair::private_dictionary_import(fn.debug_name,List{Symbol{fn.params[0]},Symbol{fn.params[1]}},fn.body.front()))
            return prepare_private_dictionary_import(fn,program,std::move(*plan));
    if (fn.params.size()==2 && fn.types.size()==2 && fn.types[0].empty() && fn.types[1].empty() &&
        fn.result_type.empty())
        if (auto plan=native_pair::named_dictionary_filter_form(fn.body.front(),List{Symbol{fn.params[0]},Symbol{fn.params[1]}}))
            return prepare_dictionary_filter(fn,program,std::move(*plan));
    if (fn.params.size()==1 && fn.types.size()==1 && fn.types[0].empty() && fn.result_type.empty() &&
        native_pair::named_dictionary_map_pairs_form(fn.body.front(),fn.params[0]))
        return prepare_dictionary_map_pairs(fn,program);
    if (native_pair::named_text_length_form(fn.body.front()) ||
        native_pair::named_text_apply_form(fn.body.front()) ||
        native_pair::named_text_plus_form(fn.body.front()) ||
        native_pair::named_dictionary_from_pairs_form(fn.body.front()) ||
        native_pair::literal_named_dictionary_at_form(fn.body.front()) ||
        native_pair::literal_named_dictionary_lookup_form(fn.body.front()) ||
        native_pair::literal_named_sorted_set_form(fn.body.front()))
        return prepare_native<false>(fn,program);
    if (fn.params.size()==3 && fn.body.size()==1 && fn.result_type.empty() && fn.types.size()==3 &&
        std::all_of(fn.types.begin(),fn.types.end(),[](const auto& type){return type.empty();})) {
        List parameters;
        for (const auto& name:fn.params) parameters.emplace_back(Symbol{name});
        const auto imports=native_pair::private_lexical_tail_sites(Value(std::move(parameters)),fn.debug_name,fn.body.front());
        if (!imports.empty()) return prepare_private_lexical_tail(fn,program,imports);
    }
    if (fn.params.size()==1 && fn.types.size()==1 && fn.types[0].empty() &&
        fn.result_type.empty() && fn.body.size()==1) {
        const auto signature=Value(List{Symbol{fn.params[0]}});
        if (auto plan=native_pair::private_scanner_import(fn.debug_name,signature,fn.body.front()))
            return prepare_private_scanner(fn,program,std::move(*plan));
        if (auto plan=native_pair::private_forward_import(signature,fn.body.front()))
            return prepare_private_forward_import(fn,program,std::move(*plan));
    }
    if (fn.params.size()==1 && fn.types.size()==1 && fn.types[0].empty() &&
        fn.result_type.empty() && fn.body.size()==1)
        if (auto plan=native_pair::lexical_pair_loop(Value(List{Symbol{fn.params[0]}}),fn.body.front()))
            return prepare_lexical_pair_loop(program,std::move(*plan));
    if (fn.params.size()<=2 && fn.types.size()==fn.params.size() && fn.result_type.empty() &&
        std::all_of(fn.types.begin(),fn.types.end(),[](const auto& type) {return type.empty();}) &&
        fn.body.size()==1) {
        List params;
        for(const auto& param:fn.params) params.emplace_back(Symbol{param});
        if (auto plan=native_pair::lexical_control_plan(Value(std::move(params)),fn.body.front()))
            return prepare_lexical_control(fn,program,std::move(*plan));
    }
    if (auto plan=named_forward_guard(fn)) return prepare_forward_guard(fn,program,std::move(*plan));
    if (auto plan=named_protected_pending(fn)) return prepare_protected_pending(fn,program,std::move(*plan));
    if (native_pair::named_text_map_form(fn.body.front())) return prepare_text_map(fn,program);
    if (native_pair::named_managed_cond_form(fn.body.front())) {
        native_pair::require_managed_cond_syntax(root);
        return prepare_native<false,false,false,false,false,false,false,false,false,false,false,false,false,
                              native_pair::ObjectCall::Identity,false,true>(fn,program);
    }
    if (program.owned_captured_call) return prepare_captured_call_factory(fn,program);
    if (auto read=raw_thunk_read(fn)) {
        if (program.arity!=1 || program.slots!=4 || program.result_slot!=3 || program.dependencies)
            throw Error("invalid generated raw thunk call metadata");
        if (!native_pair::canonical_object_call(root,native_pair::ObjectCall::RawSlot))
            throw Error("compiled raw-slot requires canonical binding");
        return VerifiedRawThunkCall{seal(program),&fn,{fn.body.front(),std::move(*read)}};
    }
    if (named_scoped_callback_finally(fn)) return prepare_scoped_callback_finally(fn,program);
    if (named_shared_callback_finally(fn)) return prepare_shared_callback_finally(fn,program);
    if (auto sites=semaphore_scope_sites(fn)) {
        if (program.arity!=3 || program.slots!=native_pair::SemaphoreSlots ||
            program.result_slot!=native_pair::SemaphoreResult || program.dependencies)
            throw Error("invalid generated semaphore scope metadata");
        return VerifiedSemaphoreScope{seal(program),&fn,std::move(*sites)};
    }
    if (auto assignment=native_pair::local_assignment_form(fn.body.front())) {
        native_pair::require_managed_let_syntax(root);
        return prepare_local_assignment(fn,program,*assignment);
    }
    if (native_pair::literal_named_raw_set_slot_form(fn.body.front())) {
        if (!native_pair::canonical_object_call(root,native_pair::ObjectCall::RawSetSlot))
            throw Error("compiled raw-set-slot requires canonical binding");
        return prepare_native<false,false,false,false,false,false,false,false,false,false,false,false,false,native_pair::ObjectCall::RawSetSlot>(fn,program);
    }
    if (native_pair::literal_named_raw_slot_form(fn.body.front())) {
        if (!native_pair::canonical_object_call(root,native_pair::ObjectCall::RawSlot))
            throw Error("compiled raw-slot requires canonical binding");
        return prepare_native<false,false,false,false,false,false,false,false,false,false,false,false,false,native_pair::ObjectCall::RawSlot>(fn,program);
    }
    if (native_pair::managed_lexical_write_form(fn.body.front())) {
        native_pair::require_managed_let_syntax(root);
        native_pair::require_managed_do_syntax(root);
        if (program.retained_bigint_slots)
            return prepare_native<false,false,true,false,false,false,true,false,false,false,false,false,false,
                                  native_pair::ObjectCall::Identity,true>(fn,program);
        return prepare_native<false,false,true,false,false,false,false,false,false,false,false,false,false,
                              native_pair::ObjectCall::Identity,true>(fn,program);
    }
    if (auto collector=collector_sites(fn)) {
        if (program.arity!=2 || program.slots!=native_pair::CollectorSlots ||
            program.result_slot!=native_pair::CollectorResult)
            throw Error("invalid generated iterator collector metadata");
        return VerifiedIteratorCollector{seal(program),&fn,{collector->lexical,collector->call},
            collector->tail,collector->cons,collector->reverse};
    }
    if (program.owned_iterator) return prepare_iterator_factory(fn,program);
    if (named_nested_class_constructor(fn)) return prepare_nested_class_constructor(fn,program);
    if (named_live_class_constructor(fn)) return prepare_live_class_constructor(fn,program);
    if (named_map_dynamic(fn)) return prepare_map_dynamic(fn,program);
    if (named_map_car(fn)) return prepare_map_car(fn,program);
    if (named_force_slot(fn)) return prepare_force_slot(fn,program);
    if (named_lexical_car(fn)) return prepare_lexical_car(fn,program);
    if (named_live_class_test(fn)) return prepare_live_class_test(fn,program);
    if (native_pair::literal_type_of_form(fn.body.front())) {
        require_type_of_binding(root);
        return prepare_native<true>(fn,program);
    }
    if (local_predicate(fn))
        return prepare_native<false,false,false,false,true,false,false,false,false,false,false,true>(fn,program);
    if (fn.params.size()==1 &&
        native_pair::literal_named_local_nullary_body(fn.body.front(),fn.params.front()))
        return prepare_native<false,false,false,false,false,false,false,false,false,false,true>(fn,program);
    if (native_pair::literal_named_map_list_pair(fn.body.front())) {
        require_map_list_pair(root);
        return prepare_native<false,false,false,false,false,false,false,false,true>(fn,program);
    }
    if (!fn.params.empty() && verified_untyped_signature(fn,fn.params.size())) {
        List parameters;
        for (const auto& parameter:fn.params) parameters.emplace_back(Symbol{parameter});
        if (auto plan=native_pair::scoped_recursive_control_plan(fn.debug_name,Value(parameters),fn.body))
            return prepare_lexical_control(fn,program,std::move(*plan));
    }
    if (native_pair::literal_named_lexical_tail(fn.debug_name,fn.body.front()))
        return prepare_native<false,false,true,false,true,false,false,false,false,false,false,false,false,
                              native_pair::ObjectCall::Identity,false,false,true>(fn,program);
    const auto lexical_let=native_pair::managed_lexical_let_form(fn.body.front());
    const auto conditional_imports=fn.params.size()==2 &&
        std::holds_alternative<Pair>(fn.body.front().data) && car(fn.body.front())==Value(Symbol{"if"});
    if (lexical_let || fn.params.empty() || conditional_imports) {
        if (auto imports=tree_imports(fn); !imports.empty()) {
            if (fn.debug_name.empty() && fn.params.empty() &&
                native_pair::closed_literal_quote_call(fn.body.front()))
                return prepare_native<false,true,false,false,false,false,false,false,false,true>(fn,program,imports);
            if (program.retained_bigint_slots)
                throw Error("verified native import tree does not support retained literals");
            if (program.dynamic_result_call) {
                const auto source=list(fn.body.front());
                if (lexical_let || !fn.params.empty() || imports.size()!=1 || source.size()<2 || source.size()>3 ||
                    program.result_slot+1!=program.slots ||
                    imports.front().slot+source.size()+1!=program.slots ||
                    !std::holds_alternative<Pair>(source.front().data) || !std::holds_alternative<Pair>(imports.front().source.data) ||
                    std::get<Pair>(source.front().data)!=std::get<Pair>(imports.front().source.data))
                    throw Error("invalid generated dynamic result call");
                return prepare_native<false,false,false,false,false,false,false,false,false,true,false,false,true>(fn,program,imports);
            }
            if (program.semaphore_operand &&
                (!program.owned_predicate || program.owned_predicate_sibling || program.dynamic_result_call ||
                 program.slots!=5 || program.result_slot!=4 || program.owned_predicate->slot!=3 ||
                 !native_pair::literal_scoped_semaphore_capacity(fn.body.front())))
                throw Error("invalid generated scoped semaphore operand");
            if (program.owned_predicate) {
                const auto force_operand=imports.size()==2 && imports.front().name=="make-promise" &&
                    imports.back().name=="force" && [&] {
                        const auto source=list(fn.body.front());
                        if (source.size()!=2 || source.front()!=Value(Symbol{"force"}) ||
                            !is_list(source[1]) || source[1]!=imports.front().source)
                            return false;
                        const auto promise=list(source[1]);
                        return promise.size()==2 && native_pair::literal_owned_nullary_action(promise[1]);
                    }();
                if (lexical_let || !fn.params.empty() ||
                    (imports.size()!=1 && !force_operand) ||
                    std::get_if<Pair>(&imports.back().source.data)==nullptr ||
                    std::get<Pair>(imports.back().source.data)!=std::get<Pair>(fn.body.front().data))
                    throw Error("owned native predicate requires a closed root call with no other imports");
                return prepare_native<false,false,false,false,false,false,false,false,false,true,false,false,true>(fn,program,imports);
            }
            if (lexical_let) {
                native_pair::require_managed_let_syntax(root);
                return prepare_native<false,false,true,false,false,false,false,false,false,true>(fn,program,imports);
            }
            return prepare_native<false,false,false,false,false,false,false,false,false,true>(fn,program,imports);
        }
    }
    if (program.owned_predicate)
        throw Error("missing generated owned predicate call site");
    if (verified_untyped_signature(fn,2)) {
        const auto params=Value(List{Symbol{fn.params[0]},Symbol{fn.params[1]}});
        if (auto plan=native_pair::mixed_self_control_plan(fn.debug_name,params,fn.body))
            return prepare_lexical_control(fn,program,std::move(*plan));
    }
    if (native_pair::literal_named_two_site_tail(fn.debug_name,fn.body.front()))
        return prepare_native<false,false,false,false,true,false,false,false,false,false,false,false,false,
                              native_pair::ObjectCall::Identity,false,false,true>(fn,program);
    if (native_pair::literal_named_native_arguments(fn.debug_name,fn.body.front())) {
        if (native_pair::literal_named_self_tail(fn.debug_name,fn.body.front()))
            return prepare_native<false,false,false,false,true,true>(fn,program);
        if (program.retained_bigint_slots)
            return prepare_native<false,false,false,false,false,true,true>(fn,program);
        return prepare_native<false,false,false,false,false,true>(fn,program);
    }
    if (native_pair::literal_named_at_form(fn.body.front())) {
        require_named_at_binding(root);
        if (program.retained_bigint_slots)
            return prepare_native<false,false,false,true,false,false,true>(fn,program);
        return prepare_native<false,false,false,true>(fn,program);
    }
    if (lexical_let) {
        native_pair::require_managed_let_syntax(root);
        if (native_pair::literal_named_native_initializer(fn.debug_name,fn.body.front())) {
            if (program.retained_bigint_slots)
                return prepare_native<false,false,true,false,false,false,true,true>(fn,program);
            return prepare_native<false,false,true,false,false,false,false,true>(fn,program);
        }
        if (program.retained_bigint_slots)
            return prepare_native<false,false,true,false,false,false,true>(fn,program);
        return prepare_native<false,false,true>(fn,program);
    }
    if (native_pair::literal_named_native_terminal(fn.debug_name,fn.body.front()))
        return prepare_native<false,false,false,false,true,true>(fn,program);
    if (native_pair::literal_named_self_tail(fn.debug_name,fn.body.front()))
        return prepare_native<false,false,false,false,true>(fn,program);
    constexpr auto tail_dependencies=native_pair::mask(native_pair::Primitive::Cdr)
        | native_pair::mask(native_pair::Primitive::Rest);
    if ((program.dependencies & tail_dependencies) && native_pair::literal_quoted_tail(fn.body.front()))
        return prepare_native<false,true>(fn,program);
    if (program.retained_bigint_slots)
        return prepare_native<false,false,false,false,false,false,true>(fn,program);
    return prepare_native<false>(fn,program);
}

} // namespace

struct lisp::native_pair::IteratorBodyCode : IteratorBodySource {
    std::shared_ptr<void> entry;
    IteratorBodyCode(IteratorBodySource source,std::shared_ptr<void> sealed)
        : IteratorBodySource(std::move(source)),entry(std::move(sealed)) {}
};

std::shared_ptr<const lisp::native_pair::IteratorBodyCode>
lisp::native_pair::verify_iterator_body(const Value& source) {
    auto parsed=inspect_iterator_body(source);
#if defined(__aarch64__) && defined(__linux__)
    auto entry=seal(emit_iterator_body(parsed));
#else
    std::shared_ptr<void> entry;
#endif
    return std::make_shared<IteratorBodyCode>(std::move(parsed),std::move(entry));
}

namespace {
struct VerifiedCapturedIterator {
    std::shared_ptr<const lisp::native_pair::IteratorBodyCode> code;
    const Function* owner;
    Environment* closure;
    const Environment* root;

    Value operator()(Runtime& runtime,Environment& env,const List& arguments) const {
        NativePairTraceAccess::require_native_context(runtime);
        arity(arguments,0);
        if (root!=&NativePairTraceAccess::top_level(runtime) || !owner || !closure ||
            owner->closure!=closure || !closure->captured || closure->parent!=root)
            throw Error("native iterator belongs to a different runtime");
#if defined(__aarch64__) && defined(__linux__)
        auto cursor=closure->bindings.find(code->capture);
        if (cursor==closure->bindings.end()) throw Error("missing native iterator cursor");
        std::array<Value,IteratorSlots> slots;
        slots[Cursor]=cursor->second;
        IteratorBodyFrame frame{laxis::native::Frame{
            slots,{},iterator_run_marker,&runtime},&cursor->second};
        const auto entry=reinterpret_cast<Entry>(code->entry.get());
        const auto status=entry(&frame,&iterator_body_thunks);
        if (frame.failure) {
            if (frame.failure_slot==Result) {
                const bool empty=!std::get<bool>(slots[Present].data);
                const auto fn=list(code->source);
                const auto branch=list(fn[2]);
                const auto source=empty ? branch[2] : list(branch[3])[3];
                NativePairTraceAccess::native_failure_expression(runtime,source);
                NativePairTraceAccess::raise_native_terminal(runtime,env,frame.failure);
            }
            if (!frame.failure_slot || *frame.failure_slot>=code->paths.size() ||
                code->paths[*frame.failure_slot].empty())
                std::rethrow_exception(frame.failure);
            NativePairTraceAccess::raise_native_multicall(runtime,env,
                code->paths[*frame.failure_slot],frame.failure);
        }
        if (status) throw Error("native iterator entry failed");
        return std::move(slots[Result]);
#else
        (void)env;
        throw Error("requires an ARM64 runtime");
#endif
    }
};
bool verified_captured_iterator(const Function& fn,const Environment& root) noexcept {
    if (!fn.native || fn.replacement || fn.generic || fn.macro || fn.operative || fn.symbol_macro ||
        fn.evaluates_code || fn.evaluates_in_closure || fn.applies_function || fn.calls_function ||
        !fn.params.empty() || !fn.types.empty() || !fn.result_type.empty() || fn.body.size()!=1 ||
        !fn.rest_parameter.empty() || !fn.caller_parameter.empty()) return false;
    const auto* native=fn.native.target<VerifiedCapturedIterator>();
    return native && native->owner==&fn && native->code && native->root==&root &&
           native->closure==fn.closure && fn.closure && fn.closure->captured &&
           fn.closure->parent==&root;
}
}

namespace {
using lisp::native_pair::IteratorBodyCode;

Value activate_selected_iterator(Runtime& runtime,const std::shared_ptr<const IteratorBodyCode>& code,
                                 const Value& input) {
    NativePairTraceAccess::require_native_context(runtime);
    if (!code || !code->entry) throw Error("missing verified iterator code");
    auto& root=NativePairTraceAccess::top_level(runtime);
    auto value=NativePairTraceAccess::make_captured_function(runtime,root,code->source,code->capture,input);
    const auto& fn=std::get<std::shared_ptr<Function>>(value.data);
    fn->native=VerifiedCapturedIterator{code,fn.get(),fn->closure,&root};
    return value;
}

enum FactorySlot : unsigned { FactoryArgument, FactoryListTest, FactoryClosure, FactoryMessage, FactoryError,
                               FactoryResult, FactorySlots };
struct IteratorFactoryFrame : laxis::native::Frame {
    const std::shared_ptr<const IteratorBodyCode>* child;
};
unsigned iterator_factory_make(void* opaque,unsigned target,unsigned source) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (frame.failure_slot!=iterator_factory_marker || !frame.runtime ||
            target!=FactoryClosure || source!=FactoryArgument || frame.slots.size()!=FactorySlots)
            throw Error("invalid generated iterator factory frame");
        auto& factory=static_cast<IteratorFactoryFrame&>(frame);
        if (!factory.child || !*factory.child)
            throw Error("missing generated iterator factory child");
        auto& rt=*frame.runtime;
        auto& root=NativePairTraceAccess::top_level(rt);
        if (NativePairTraceAccess::has_call_transformer(rt,root,(*factory.child)->source))
            throw Error("owned iterator requires canonical fn syntax");
        frame.slots[target]=activate_selected_iterator(rt,*factory.child,frame.slots[source]);
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}

struct IteratorFactoryNative {
    const Function* owner;
    std::shared_ptr<void> entry;
    std::shared_ptr<const IteratorBodyCode> child;
    Value source,list_test,failure;
    Value operator()(Runtime& runtime,Environment& env,const List& arguments) const {
        NativePairTraceAccess::require_native_context(runtime);
        auto& root=NativePairTraceAccess::top_level(runtime);
        if (!owner || owner->closure!=&root ||
            !native_pair::bindings_match(root,native_pair::mask(native_pair::Primitive::IsList)))
            throw Error("compiled iterator requires canonical list? binding");
        arity(arguments,1);
        const auto* callable=std::get_if<std::shared_ptr<Function>>(&arguments.front().data);
        if (callable && *callable && (*callable)->symbol_macro)
            throw Error("symbol macro arguments are outside managed native compilation");
        std::array<Value,FactorySlots> slots;
        slots[FactoryArgument]=arguments.front();
        IteratorFactoryFrame frame{laxis::native::Frame{slots,{},iterator_factory_marker,&runtime},&child};
        const auto run=reinterpret_cast<Entry>(entry.get());
        const auto status=run(&frame,&thunks);
        if (frame.failure) {
            if (frame.failure_slot==FactoryError) {
                const std::array<const Value*,1> path{&failure};
                NativePairTraceAccess::raise_literal_error(runtime,env,path,
                    canonical_literal_error(root),frame.failure);
            }
            if (frame.failure_slot==FactoryListTest) {
                const auto predicate=std::get<std::shared_ptr<Function>>(root.get("list?").data);
                const std::array<const Value*,2> path{&source,&list_test};
                NativePairTraceAccess::raise(runtime,env,path,*predicate,frame.failure);
            }
            if (frame.failure_slot==FactoryClosure)
                NativePairTraceAccess::native_failure_expression(runtime,child->source);
            std::rethrow_exception(frame.failure);
        }
        if (status) throw Error("native iterator factory entry failed");
        return std::move(slots[FactoryResult]);
    }
};
Function::Native prepare_iterator_factory(const Function& fn,const PairProgram& program) {
    if (!program.owned_iterator || program.owned_predicate || program.retained_bigint_slots ||
        program.arity!=1 || program.slots!=FactorySlots || program.result_slot!=FactoryResult ||
        program.dependencies!=native_pair::mask(native_pair::Primitive::IsList) || fn.params.size()!=1 ||
        fn.types.size()!=1 || !fn.types.front().empty() || !fn.result_type.empty())
        throw Error("invalid generated iterator factory metadata");
    const auto& descriptor=*program.owned_iterator;
    if (descriptor.slot!=FactoryClosure || descriptor.slots!=IteratorSlots ||
        descriptor.result_slot!=Result || descriptor.dependencies ||
        !descriptor.word_offset || descriptor.word_offset>=program.words.size() ||
        descriptor.word_count!=program.words.size()-descriptor.word_offset)
        throw Error("invalid generated iterator child metadata");
    const auto& source=fn.body.front();
    auto child=native_pair::inspect_iterator_factory(Value(List{Symbol{fn.params[0]}}),source);
    if (!child) throw Error("invalid generated iterator factory source");
    auto entry=seal(program);
    const auto* memory=static_cast<const std::uint32_t*>(entry.get())+descriptor.word_offset;
    auto child_entry=std::shared_ptr<void>(entry,const_cast<std::uint32_t*>(memory));
    auto code=std::make_shared<IteratorBodyCode>(std::move(*child),std::move(child_entry));
    const auto parts=list(source);
    return IteratorFactoryNative{&fn,std::move(entry),std::move(code),source,parts[1],parts[3]};
}
}

Value lisp::native_pair::activate_iterator_body(Runtime& runtime,
    const std::shared_ptr<const IteratorBodyCode>& code,const Value& input) {
    NativePairTraceAccess::require_native_context(runtime);
    if (!code) throw Error("missing verified iterator code");
    if (!is_list(input)) throw Error("expected proper list");
#if defined(__aarch64__) && defined(__linux__)
    return activate_selected_iterator(runtime,code,input);
#else
    throw Error("requires an ARM64 runtime");
#endif
}

namespace {
constexpr auto captured_factory_marker=laxis::native::verified_live_nested_class_frame_marker-1;
constexpr auto captured_callback_marker=captured_factory_marker-1;

using native_pair::CapturedCallShape;
struct PreparedCapturedCall {
    native_pair::CapturedCallFactorySource source;
    Value outer,inner;
    std::shared_ptr<void> entry;
    bool compose() const { return source.shape==CapturedCallShape::ComposeUnary; }
    bool curry() const { return source.curry(); }
    bool uncurry() const { return source.shape==CapturedCallShape::UncurryBinary; }
};
struct CapturedCallbackFrame final : laxis::native::Frame {
    const PreparedCapturedCall* code;
    Environment* lexical;
    Environment* diagnostic;
    const std::shared_ptr<const PreparedCapturedCall>* code_owner{};
};
template<class Primitive>
bool canonical_captured_primitive(const Function& fn) {
    return fn.native.target<Primitive>() && fn.body.empty() &&
           !fn.replacement && !fn.macro && !fn.operative && !fn.symbol_macro &&
           !fn.generic && !fn.evaluates_code && !fn.evaluates_in_closure &&
           !fn.applies_function && !fn.calls_function;
}
Value invoke_captured_leaf(CapturedCallbackFrame& call,std::span<const Value> path,
                           const Value& binding,const List& arguments) {
    auto& rt=*call.runtime;
    auto& env=*call.diagnostic;
    const auto& root=NativePairTraceAccess::top_level(rt);
    const auto* callable=std::get_if<std::shared_ptr<Function>>(&binding.data);
    bool primitive=false,verified=false;
    try {
        if (!callable || !*callable) throw TypedError(":type-error","expected function");
        const auto& fn=**callable;
        primitive=arguments.size()==2 && (canonical_captured_primitive<native_pair::SubtractEntry>(fn) ||
            (call.code->curry() && canonical_captured_primitive<native_pair::AddEntry>(fn)));
        verified=fn.params.empty()
            ? is_verified_pair_callable(fn,root) && is_verified_nullary_pair_leaf_callable(fn,root)
            : is_verified_untyped_pair_rank_below(fn,root,static_cast<unsigned>(fn.params.size()),1);
        if (!primitive && !verified)
            throw Error(arguments.size()==2 ? "compiled flip callback requires a verified native binary leaf"
                                            : "compiled compose callback requires a verified native unary leaf");
    } catch (...) {
        NativePairTraceAccess::raise_native_multicall(rt,env,path,std::current_exception());
    }
    const auto& fn=**callable;
    if (verified && fn.params.size()!=arguments.size())
        NativePairTraceAccess::raise_native_callback_arity(rt,env,path,fn,static_cast<unsigned>(arguments.size()));
    return NativePairTraceAccess::invoke_native_multicall(rt,env,path,fn,arguments);
}
template<class Action>
unsigned on_captured_call(void* opaque,unsigned target,Action action) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (frame.failure_slot!=captured_callback_marker || !frame.runtime ||
            frame.slots.size()!=3 || target>=3)
            throw Error("invalid generated captured callback frame");
        auto& call=static_cast<CapturedCallbackFrame&>(frame);
        frame.slots[target]=action(call);
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
unsigned capture_compose_outer(void* opaque,unsigned target,unsigned source) noexcept {
    return on_captured_call(opaque,target,[=](auto& call) {
        if (!call.code->compose() || target!=2 || source!=0)
            throw Error("invalid generated outer composition capture");
        try {
            // Lisp reads the operator now but tests whether it is callable
            // only after the nested operand has returned.
            return call.lexical->get(call.code->source.bindings[0]);
        } catch (...) {
            const std::array path{call.code->outer,car(call.code->outer)};
            NativePairTraceAccess::raise_native_multicall(*call.runtime,*call.diagnostic,path,std::current_exception());
        }
    });
}
unsigned captured_callback_call(void* opaque,unsigned target,unsigned first,unsigned second) noexcept {
    return on_captured_call(opaque,target,[=](auto& call) {
        const auto& code=*call.code;
        if (second!=0 || (!code.compose() && (target!=2 || first!=1)) ||
            (code.compose() && !((target==1 && first==0) || (target==2 && first==1))))
            throw Error("invalid generated captured callback operands");
        const auto binding=[&] {
            if (code.compose() && target==2) return call.slots[2];
            const auto inner=code.compose();
            try {
                return call.lexical->get(code.source.bindings[inner ? 1 : 0]);
            } catch (...) {
                if (inner) {
                    const std::array path{code.outer,code.inner,car(code.inner)};
                    NativePairTraceAccess::raise_native_multicall(*call.runtime,*call.diagnostic,path,std::current_exception());
                }
                const std::array path{code.outer,car(code.outer)};
                NativePairTraceAccess::raise_native_multicall(*call.runtime,*call.diagnostic,path,std::current_exception());
            }
        }();
        if (code.compose() && target==1) {
            const std::array path{code.outer,code.inner};
            return invoke_captured_leaf(call,path,binding,List{call.slots[first]});
        }
        const std::array path{code.outer};
        if (code.compose()) return invoke_captured_leaf(call,path,binding,List{call.slots[first]});
        return invoke_captured_leaf(call,path,binding,List{call.slots[first],call.slots[second]});
    });
}

void copy_captured_call_arguments(std::span<Value> slots,const List& arguments) {
    for (unsigned i=0;i<arguments.size();++i) {
        const auto* arg=std::get_if<std::shared_ptr<Function>>(&arguments[i].data);
        if (arg && *arg && (*arg)->symbol_macro)
            throw Error("symbol macro arguments are outside managed native compilation");
        slots[i]=arguments[i];
    }
}
unsigned stage_curry_callback(void*,unsigned,unsigned,unsigned) noexcept;
unsigned invoke_uncurry_callback(void*,unsigned,unsigned,unsigned) noexcept;
const AddressTable uncurry_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerified)]=
        reinterpret_cast<std::uintptr_t>(&invoke_uncurry_callback);
    return table;
}();
unsigned invoke_curry_callback(void*,unsigned,unsigned,unsigned) noexcept;
const AddressTable curry_stage_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerified)]=
        reinterpret_cast<std::uintptr_t>(&stage_curry_callback);
    return table;
}();
const AddressTable curry_apply_thunks=[] {
    auto table=thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerified)]=
        reinterpret_cast<std::uintptr_t>(&invoke_curry_callback);
    return table;
}();
struct CapturedCallNative {
    const Function* owner;
    Environment* lexical;
    const Environment* root;
    std::shared_ptr<const PreparedCapturedCall> code;
    struct Curried {
        const Function* owner;
        Environment* lexical;
        const Environment* root;
        std::shared_ptr<const PreparedCapturedCall> code;
        Value operator()(Runtime&,Environment&,const List&) const;
    };

    Value operator()(Runtime& rt,Environment& env,const List& arguments) const {
        NativePairTraceAccess::require_native_context(rt);
        arity(arguments,code->source.callback_arity());
        if (!owner || !lexical || root!=&NativePairTraceAccess::top_level(rt) ||
            owner->closure!=lexical || lexical->parent!=root || !lexical->captured)
            throw Error("compiled captured callback belongs to a different runtime");
        std::array<Value,3> slots;
        copy_captured_call_arguments(slots,arguments);
        CapturedCallbackFrame frame{
            laxis::native::Frame{slots,{},captured_callback_marker,&rt},code.get(),lexical,&env,code->curry()?&code:nullptr};
        const auto* table=code->curry()?&curry_stage_thunks:
            code->uncurry()?&uncurry_thunks:&captured_callback_thunks;
        const auto status=reinterpret_cast<Entry>(code->entry.get())(&frame,table);
        if (frame.failure) std::rethrow_exception(frame.failure);
        if (status) throw Error("native captured callback entry failed");
        return std::move(slots[2]);
    }
};

Value make_prepared_captured_call(Runtime& rt,Environment& root,
    const std::shared_ptr<const PreparedCapturedCall>& code,
    std::span<const NativePairTraceAccess::CapturedBinding> bindings) {
    auto value=NativePairTraceAccess::make_captured_function(rt,root,code->source.lambda,bindings);
    auto& fn=*std::get<std::shared_ptr<Function>>(value.data);
    fn.native=CapturedCallNative{&fn,fn.closure,&root,code};
    return value;
}
std::function<Value(Runtime&,Environment&)> prepare_owned_nested_constructor(
    native_pair::CapturedCallFactorySource source,std::shared_ptr<void> entry) {
    if (source.shape!=CapturedCallShape::CurryLiveAdd || source.capture_count() || !entry)
        throw Error("invalid generated owned nested constructor");
    auto outer=list(source.lambda)[2];
    auto inner=list(outer)[2];
    const auto code=std::make_shared<const PreparedCapturedCall>(PreparedCapturedCall{
        std::move(source),std::move(outer),std::move(inner),std::move(entry)});
    return [code](Runtime& rt,Environment& root) {
        return make_prepared_captured_call(rt,root,code,{});
    };
}
unsigned stage_curry_callback(void* opaque,unsigned target,unsigned first,unsigned second) noexcept {
    return on_captured_call(opaque,target,[=](auto& call) {
        const auto& code=*call.code;
        if (!code.curry() || !call.code_owner || target!=2 || first || second)
            throw Error("invalid generated curry stage");
        auto& rt=*call.runtime;
        auto& root=NativePairTraceAccess::top_level(rt);
        auto& parent=*call.lexical;
        try {
            if (NativePairTraceAccess::has_call_transformer(rt,parent,code.outer))
                throw Error("owned captured call requires canonical fn syntax");
            auto value=NativePairTraceAccess::make_captured_function(rt,parent,code.outer,code.source.bindings[1],call.slots[0]);
            const auto& fn=std::get<std::shared_ptr<Function>>(value.data);
            fn->native=CapturedCallNative::Curried{fn.get(),fn->closure,&root,*call.code_owner};
            return value;
        } catch (...) {
            const std::array path{code.outer};
            NativePairTraceAccess::raise_native_multicall(rt,*call.diagnostic,path,std::current_exception());
        }
    });
}
unsigned invoke_curry_callback(void* opaque,unsigned target,unsigned first,unsigned second) noexcept {
    return on_captured_call(opaque,target,[=](auto& call) {
        const auto& code=*call.code;
        if (!code.curry() || target!=2 || first || second)
            throw Error("invalid generated curried invocation");
        Value binding,x;
        try {
            binding=call.lexical->get(code.source.bindings[0]);
            x=call.lexical->get(code.source.bindings[1]);
        } catch (...) {
            const std::array path{code.inner};
            NativePairTraceAccess::raise_native_multicall(*call.runtime,*call.diagnostic,path,std::current_exception());
        }
        const std::array path{code.inner};
        return invoke_captured_leaf(call,path,binding,List{std::move(x),call.slots[0]});
    });
}
Value CapturedCallNative::Curried::operator()(Runtime& rt,Environment& env,const List& arguments) const {
    NativePairTraceAccess::require_native_context(rt);
    arity(arguments,1);
    if (!owner || !code || !code->curry() || !lexical ||
        root!=&NativePairTraceAccess::top_level(rt) || owner->closure!=lexical ||
        !lexical->parent || lexical->parent->parent!=root || !lexical->captured || !lexical->parent->captured)
        throw Error("compiled curried callback belongs to a different runtime");
    std::array<Value,3> slots;
    copy_captured_call_arguments(slots,arguments);
    CapturedCallbackFrame frame{
        laxis::native::Frame{slots,{},captured_callback_marker,&rt},code.get(),lexical,&env,{}};
    const auto status=reinterpret_cast<Entry>(code->entry.get())(&frame,&curry_apply_thunks);
    if (frame.failure) std::rethrow_exception(frame.failure);
    if (status) throw Error("native curried callback entry failed");
    return std::move(slots[2]);
}
unsigned invoke_uncurry_callback(void* opaque,unsigned target,unsigned first,unsigned second) noexcept {
    return on_captured_call(opaque,target,[=](auto& call) {
        const auto& code=*call.code;
        if (!code.uncurry() || target!=2 || first>1 || second)
            throw Error("invalid generated uncurried invocation");
        auto& rt=*call.runtime;
        auto& diag=*call.diagnostic;
        auto& root=NativePairTraceAccess::top_level(rt);
        const std::array path{code.outer,code.inner};
        const std::span current(path.data(),first==0?2u:1u);
        Value binding;
        const Function* callable;
        try {
            if (first==0) {
                const auto op=car(code.inner);
                try { binding=call.lexical->get(code.source.bindings[0]); }
                catch (...) {
                    const std::array lookup{code.outer,code.inner,op};
                    NativePairTraceAccess::raise_native_multicall(rt,diag,lookup,std::current_exception());
                }
            } else binding=call.slots[2];
            const auto* value=std::get_if<std::shared_ptr<Function>>(&binding.data);
            if (!value || !*value) throw TypedError(":type-error","expected function");
            const auto& fn=**value;
            if (fn.replacement || fn.macro || fn.operative || fn.symbol_macro || fn.generic ||
                fn.evaluates_code || fn.evaluates_in_closure || fn.applies_function || fn.calls_function)
                throw Error("compiled uncurried call requires a verified native callback");
            if (first==0) {
                const auto* stage=fn.native.template target<CapturedCallNative>();
                if (!stage || stage->owner!=&fn || stage->root!=&root ||
                    stage->lexical!=fn.closure || !stage->code || !stage->code->curry())
                    throw Error("compiled uncurried call requires a verified curried stage");
            } else {
                const auto* stage=fn.native.template target<CapturedCallNative::Curried>();
                if (!stage || stage->owner!=&fn || stage->root!=&root ||
                    stage->lexical!=fn.closure || !stage->code || !stage->code->curry())
                    throw Error("compiled uncurried call requires a verified curried result");
            }
            callable=&fn;
        } catch (const ConditionError&) { throw; }
        catch (...) { NativePairTraceAccess::raise_native_multicall(rt,diag,current,std::current_exception()); }
        return NativePairTraceAccess::invoke_native_multicall(rt,diag,current,*callable,List{call.slots[first]});
    });
}
unsigned read_live_minus_callback(void* opaque,unsigned target) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (frame.failure_slot!=laxis::native::verified_owned_predicate_frame_marker || !frame.runtime)
            throw Error("invalid live callback frame");
        auto& call=static_cast<laxis::native::OwnedPredicateFrame&>(frame);
        if (!call.call_site || !call.self_edge || !call.diagnostic_env ||
            target!=0 || frame.slots.empty() || call.calls.size()!=1 || call.calls.front().path.empty() || *call.self_edge!=Value(Symbol{"-"}))
            throw Error("invalid live callback source");
        auto& runtime=*frame.runtime;
        auto& root=NativePairTraceAccess::top_level(runtime);
        try {
            auto value=root.get(symbol(*call.self_edge));
            if (const auto* binding=std::get_if<std::shared_ptr<Function>>(&value.data);
                binding && *binding && (*binding)->symbol_macro)
                throw Error("compiled live callback cannot expand a symbol macro");
            frame.slots[target]=std::move(value);
        } catch (...) {
            const std::array path{*call.call_site,call.calls.front().path.back(),*call.self_edge};
            NativePairTraceAccess::raise_native_multicall(runtime,*call.diagnostic_env,path,std::current_exception());
        }
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
unsigned invoke_captured_result(void* opaque,unsigned target,unsigned source) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (frame.failure_slot!=laxis::native::verified_owned_predicate_frame_marker || !frame.runtime)
            throw Error("invalid verified dynamic result frame");
        auto& call=static_cast<laxis::native::OwnedPredicateFrame&>(frame);
        if (!call.call_site || !call.diagnostic_env || target!=call.call_slot ||
            target>=frame.slots.size() || source>=target || target-source<2 || target-source>3)
            throw Error("invalid verified dynamic result site");
        auto& rt=*frame.runtime;
        auto& env=*call.diagnostic_env;
        const std::span path(call.call_site,1);
        const auto argc=target-source-1;
        const auto run=[&]() -> const Function& {
            const auto* binding=std::get_if<std::shared_ptr<Function>>(&frame.slots[source].data);
            if (!binding || !*binding) throw TypedError(":type-error","expected function");
            const auto& f=**binding;
            const auto* callback=f.native.target<CapturedCallNative>();
            if (!callback || callback->owner!=&f || callback->lexical!=f.closure ||
                callback->root!=&NativePairTraceAccess::top_level(rt) || !callback->code ||
                f.replacement || f.macro || f.operative || f.symbol_macro || f.generic ||
                f.evaluates_code || f.evaluates_in_closure || f.applies_function || f.calls_function)
                throw Error("compiled computed call requires a verified native factory result");
            return f;
        };
        const Function* fn;
        try { fn=&run(); }
        catch (...) { NativePairTraceAccess::raise_native_multicall(rt,env,path,std::current_exception()); }
        if (fn->params.size()!=argc)
            NativePairTraceAccess::raise_native_callback_arity(rt,env,path,*fn,argc);
        const auto args=List(frame.slots.begin()+source+1,frame.slots.begin()+target);
        frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(rt,env,path,*fn,args);
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
struct CapturedFactoryFrame final : laxis::native::Frame {
    const std::shared_ptr<const PreparedCapturedCall>* child;
};
unsigned captured_factory_make(void* opaque,unsigned target,unsigned source) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (frame.failure_slot!=captured_factory_marker || !frame.runtime || source!=0)
            throw Error("invalid generated captured-call factory frame");
        auto& factory=static_cast<CapturedFactoryFrame&>(frame);
        const auto& child=*factory.child;
        if (!child || !child->entry || target!=child->source.capture_count() || frame.slots.size()!=target+1)
            throw Error("invalid generated captured-call factory operands");
        auto& rt=*frame.runtime;
        auto& root=NativePairTraceAccess::top_level(rt);
        if (NativePairTraceAccess::has_call_transformer(rt,root,child->source.lambda))
            throw Error("owned captured call requires canonical fn syntax");
        std::array<NativePairTraceAccess::CapturedBinding,2> bindings{};
        for (unsigned i=0;i<target;++i)
            bindings[i]={&child->source.bindings[i],&frame.slots[i]};
        frame.slots[target]=make_prepared_captured_call(rt,root,child,{bindings.data(),target});
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}

struct CapturedFactoryNative {
    const Function* owner;
    std::shared_ptr<void> entry;
    std::shared_ptr<const PreparedCapturedCall> child;

    Value operator()(Runtime& rt,Environment&,const List& arguments) const {
        NativePairTraceAccess::require_native_context(rt);
        if (!owner || owner->closure!=&NativePairTraceAccess::top_level(rt))
            throw Error("compiled captured-call factory belongs to a different runtime");
        const auto destination=child->source.capture_count();
        arity(arguments,destination);
        std::array<Value,3> slots;
        copy_captured_call_arguments(slots,arguments);
        CapturedFactoryFrame frame{laxis::native::Frame{
            {slots.data(),destination+1},{},captured_factory_marker,&rt},&child};
        const auto status=reinterpret_cast<Entry>(entry.get())(&frame,&captured_factory_thunks);
        if (frame.failure) {
            NativePairTraceAccess::native_failure_expression(rt,child->source.lambda);
            std::rethrow_exception(frame.failure);
        }
        if (status) throw Error("native captured-call factory entry failed");
        return std::move(slots[destination]);
    }
};

Function::Native prepare_captured_call_factory(const Function& fn,const PairProgram& program) {
    if (!program.owned_captured_call || program.owned_iterator || program.owned_predicate ||
        program.retained_bigint_slots || program.dependencies ||
        fn.params.size()!=fn.types.size() || !fn.result_type.empty() ||
        !std::all_of(fn.types.begin(),fn.types.end(),[](const auto& type){ return type.empty(); }))
        throw Error("invalid generated captured-call factory metadata");
    List signature;
    for (const auto& name:fn.params) signature.emplace_back(Symbol{name});
    auto source=native_pair::literal_named_captured_call_factory(Value(std::move(signature)),fn.body.front());
    if (!source || program.arity!=source->capture_count() ||
        program.slots!=program.arity+1 || program.result_slot!=program.arity)
        throw Error("invalid generated captured-call factory source");
    const auto& desc=*program.owned_captured_call;
    if (desc.slot!=program.result_slot || desc.slots!=3 || desc.result_slot!=2 || desc.dependencies ||
        !desc.word_offset || desc.word_offset>=program.words.size() ||
        desc.word_count!=program.words.size()-desc.word_offset)
        throw Error("invalid generated captured callback metadata");
    auto entry=seal(program);
    auto* address=static_cast<std::uint32_t*>(entry.get())+desc.word_offset;
    auto child_entry=std::shared_ptr<void>(entry,address);
    auto outer=list(source->lambda)[2];
    auto inner=source->shape==CapturedCallShape::ComposeUnary ? list(outer)[1] :
               source->curry() ? list(outer)[2] :
               source->shape==CapturedCallShape::UncurryBinary ? car(outer) : Value(Nil{});
    auto child=std::make_shared<PreparedCapturedCall>(PreparedCapturedCall{
        std::move(*source),std::move(outer),std::move(inner),std::move(child_entry)});
    return CapturedFactoryNative{&fn,std::move(entry),std::move(child)};
}

Function::Native link_original_collection_member(const Function& member) {
    if (!verified_untyped_signature(member,static_cast<unsigned>(member.params.size())) ||
        !native_pair::checked_closed_bundle(member.debug_name))
        throw Error("compiled collection requires its original fixed native source");
    List parameters;
    for (const auto& name:member.params) parameters.emplace_back(Symbol{name});
    List definition{Symbol{"defn"},Symbol{member.debug_name},std::move(parameters)};
    definition.insert(definition.end(),member.body.begin(),member.body.end());
    const auto machine=member.debug_name=="set-subset-step?" ?
        laxis::native::compile_pair_program(definition) :
        laxis::native::compile_ordinary_lexical_function(definition);
    return prepare_checked_native(member,machine,*member.closure);
}

const Value& budget_force_body() {
    static const Value body=read_one("(if (try-acquire permit 0) "
        "(try (result-values true (canonical-force promise)) (finally (release permit))) "
        "(result-values false unit))");
    return body;
}
bool canonical_budget_force(Runtime& rt,const std::shared_ptr<Function>& binding) {
    auto& root=NativePairTraceAccess::top_level(rt);
#ifdef LAXIS_PORT_AOT
    if (binding && binding->native && root.get("force-with-budget")==Value(binding)) {
        const auto* code=binding->native.target<VerifiedLexicalControl>();
        return code && code->budget_closure && is_verified_pair_callable(*binding,root);
    }
#endif
    if (!binding || !binding->closure || root.get("force-with-budget")!=Value(binding) ||
        binding->native || binding->replacement || binding->macro || binding->operative ||
        binding->generic || binding->symbol_macro ||
        binding->body!=List{budget_force_body()} || !verified_untyped_signature(*binding,2) ||
        binding->params!=std::vector<std::string>{"permit","promise"}) return false;
    auto& captures=*binding->closure;
    return captures.get("try-acquire")==root.get("semaphore-acquire!") &&
           captures.get("release")==root.get("semaphore-release!") &&
           captures.get("result-values")==root.get("values") &&
           NativePairTraceAccess::is_original_bundled_force(rt,captures.get("canonical-force")) &&
           captures.get("canonical-force")==root.get("force");
}
Function::Native link_original_budget_force(Runtime& rt,const std::shared_ptr<Function>& binding) {
    if (!canonical_budget_force(rt,binding)) throw Error("compiled budgeted Force requires its original captures");
    const auto project=[&](auto&& self,const Value& source)->Value {
        if (const auto* name=std::get_if<Symbol>(&source.data)) {
            const auto key=name->name();
            const auto replacement=key=="try-acquire" ? "semaphore-acquire!" :
                key=="release" ? "semaphore-release!" : key=="result-values" ? "values" :
                key=="canonical-force" ? "force" : nullptr;
            if (!replacement) return source;
            Value result=Symbol{replacement};
            result.origin=source.origin;
            return result;
        }
        if (!std::holds_alternative<Pair>(source.data)) return source;
        auto list=lisp::list(source);
        for (auto& item:list) item=self(self,item);
        Value result=std::move(list);
        result.origin=source.origin;
        return result;
    };
    auto& root=NativePairTraceAccess::top_level(rt);
    const auto body=project(project,binding->body.front());
    Value definition=List{Symbol{"defn"},Symbol{"force-with-budget"},
        List{Symbol{"permit"},Symbol{"promise"}},body};
    definition.origin=binding->definition_origin;
#ifdef LAXIS_PORT_AOT
    const auto program=*NativePairTraceAccess::prepared_promise_program(rt,definition);
#else
    const auto program=laxis::native::compile_pair_program(definition);
#endif
    const auto prepared=NativePairTraceAccess::prepare_definition(rt,list(definition),definition,root);
    const auto owner=std::get<std::shared_ptr<Function>>(prepared.data);
    owner->native=prepare_checked_native(*owner,program,root);
    return [owner](Runtime& active,Environment& env,const List& arguments) {
        return owner->native(active,env,arguments);
    };
}
}

lisp::Function::Native lisp::NativePairTraceAccess::link_bundled_promise_constructor(Runtime& rt,bool forwarding) {
    require_native_context(rt);
    const auto* promise_force=std::get_if<std::shared_ptr<Function>>(&rt.promise_force_.data);
    if (!promise_force || !*promise_force || !(*promise_force)->closure)
        throw Error("missing original bundled Promise function");
    auto& library=*(*promise_force)->closure;
    if (!library.active || library.parent || library.get("force")!=rt.promise_force_)
        throw Error("bundled Promise capture no longer matches the original library");
    const auto type=library.get("%promise-class");
    if (type!=Value(rt.promise_class_)) throw Error("bundled Promise class identity changed");
    const std::string name=forwarding ? "%make-forward-promise" : "make-promise";
    const Value state=Symbol{forwarding ? "forward-pending" : "pending"};
    const auto binding=library.get(name);
    if (top_level(rt).get(name)!=binding)
        throw Error("live "+name+" binding is not the original bundled constructor");
    const auto* fn=std::get_if<std::shared_ptr<Function>>(&binding.data);
    if (!fn || !*fn || (*fn)->closure!=&library || (*fn)->debug_name!=name ||
        (*fn)->macro || (*fn)->operative || (*fn)->symbol_macro || (*fn)->generic ||
        (*fn)->replacement || (*fn)->native || !(*fn)->rest_parameter.empty() ||
        (*fn)->body.size()!=1 || !named_live_class_constructor(**fn))
        throw Error("original bundled "+name+" is outside checked native constructor linking");
    const auto& actual_body=(*fn)->body.front();
    const auto forms=List{Symbol{"defn"},Symbol{(*fn)->debug_name},
                          List{Symbol{(*fn)->params.front()}},actual_body};
#ifdef LAXIS_PORT_AOT
    const auto program=*prepared_promise_program(rt,Value(forms));
#else
    const auto program=laxis::native::compile_pair_program(forms);
#endif
    auto sites=verified_constructor_source(**fn,program);
    if (sites.class_name!=Value(Symbol{"%promise-class"}) ||
        sites.initial_state!=state)
        throw Error("bundled "+name+" does not use the original Promise class and pending state");
    if (!native_pair::canonical_literal_meta(library,native_pair::LiteralMeta::FunctionPredicate) ||
        !native_pair::canonical_object_call(library,native_pair::ObjectCall::New) ||
        !canonical_literal_error(library))
        throw Error("bundled "+name+" requires original primitives");
    return [runtime=&rt,lexical=&library,actual_force=rt.promise_force_,binding,type,name,
            mapping=seal(program),sites=std::move(sites)](
                Runtime& active,Environment& diagnostic,const List& arguments)->Value {
        require_native_context(active);
        const auto& original=*std::get<std::shared_ptr<Function>>(binding.data);
        if (original.closure!=lexical || original.replacement || original.native ||
            original.macro || original.operative || original.symbol_macro || original.generic ||
            original.evaluates_code || original.evaluates_in_closure || original.applies_function ||
            original.calls_function || !original.rest_parameter.empty() || original.body.size()!=1 ||
            !std::holds_alternative<Pair>(original.body.front().data) ||
            std::get<Pair>(original.body.front().data)!=std::get<Pair>(sites.branch.data))
            throw Error("bundled "+name+" linkage lost its original binding identity");
        if (&active!=runtime || active.promise_force_!=actual_force ||
            Value(active.promise_class_)!=type || lexical->get("force")!=actual_force ||
            lexical->get("%promise-class")!=type || lexical->get(name)!=binding ||
            top_level(active).get(name)!=binding)
            throw Error("bundled "+name+" linkage lost its original binding identity");
        return invoke_live_constructor<true>(active,diagnostic,arguments,mapping,sites,lexical);
    };
}

#ifdef LAXIS_PORT_AOT
std::optional<lisp::Value> lisp::NativePairTraceAccess::budget_force_projection(const Value& source) {
    static const auto declaration=read_one(R"LAXIS(
        (def force-with-budget
            (let ((try-acquire semaphore-acquire!) (release semaphore-release!)
                  (canonical-force force) (result-values values))
                (fn (permit promise)
                    (if (try-acquire permit 0)
                        (try (result-values true (canonical-force promise))
                             (finally (release permit)))
                        (result-values false unit))))))LAXIS");
    if (source!=declaration || has_lexical_context(source)) return {};
    const auto parts=list(source);
    const auto fn=list(list(parts[2])[2]);
    const auto project=[&](auto&& self,const Value& expr)->Value {
        if (const auto* name=std::get_if<Symbol>(&expr.data))
            for (const auto& [alias,operation]:budget_force_captures)
                if (name->name()==alias) {
                    Value projected=Symbol{std::string(operation)};
                    projected.origin=expr.origin;
                    return projected;
                }
        if (!std::holds_alternative<Pair>(expr.data)) return expr;
        auto members=list(expr);
        for (auto& member:members) member=self(self,member);
        Value projected=std::move(members);
        projected.origin=expr.origin;
        return projected;
    };
    return Value(List{Symbol{"defn"},parts[1],fn[1],project(project,fn[2])});
}

lisp::Value lisp::NativePairTraceAccess::install_budget_force(
        Runtime& rt,const Value& source,const laxis::native::PairProgram& program) {
    require_native_context(rt);
    auto& root=top_level(rt);
    const auto projected=budget_force_projection(source);
    if (!projected || !program.ordinary_lexical_entry)
        throw Error("invalid authenticated budgeted Force declaration");
    const auto let_form=list(list(source)[2]);
    const auto& lambda=let_form[2];
    for (const auto* syntax:{"def","let","fn"})
        native_pair::require_unshadowed_managed_syntax(root,syntax,"compiled budgeted Force requires ordinary declaration syntax");
    if (has_call_transformer(rt,root,list(source)[2]) || has_call_transformer(rt,root,lambda))
        throw Error("compiled budgeted Force refuses a transformed initializer");

    std::array<Value,4> values;
    std::array<std::string,4> aliases;
    std::array<CapturedBinding,4> captures;
    for (std::size_t i=0;i<captures.size();++i) {
        const auto& [alias,operation]=budget_force_captures[i];
        values[i]=root.get(std::string(operation));
        const auto canonical=operation=="force" ? is_prepared_promise_member(rt,root,operation,values[i]) :
            operation=="values" ? native_pair::canonical_values(root) :
            native_pair::canonical_fresh_sync_call(root,operation=="semaphore-acquire!" ?
                native_pair::FreshSyncCall::SemaphoreAcquire : native_pair::FreshSyncCall::SemaphoreRelease);
        if (!canonical) throw Error("compiled budgeted Force requires original capture: "+std::string(operation));
        aliases[i]=alias;
        captures[i]={&aliases[i],&values[i]};
    }

    const auto named=list(*projected);
    auto plan=native_pair::ordinary_lexical_control_plan(named[2],std::span(named).subspan(3));
    if (!plan) throw Error("invalid authenticated budgeted Force control metadata");
    // Code uses projected dispatch names; diagnostics and transformer checks
    // use source nodes, not these internal aliases.
    std::unordered_map<const SourceOrigin*,Value> original;
    const auto index=[&](auto&& self,const Value& node)->void {
        if (node.origin) original.insert_or_assign(node.origin.get(),node);
        if (std::holds_alternative<Pair>(node.data))
            for (const auto& child:list(node)) self(self,child);
    };
    index(index,list(lambda)[2]);
    for (auto& site:plan->sites)
        for (auto& node:site.path) {
            const auto prior=original.find(node.origin.get());
            if (prior==original.end()) throw Error("missing original budgeted Force source site");
            node=prior->second;
        }

    auto value=make_captured_function(rt,root,lambda,captures);
    const auto& fn=std::get<std::shared_ptr<Function>>(value.data);
    fn->debug_name="force-with-budget";
    if (!fn->definition_origin) fn->definition_origin=source.origin;
    fn->native=prepare_lexical_control(*fn,program,std::move(*plan));
    auto* code=fn->native.target<VerifiedLexicalControl>();
    if (!code) throw Error("invalid authenticated budgeted Force activation");
    code->budget_closure=true;
    return root.define(fn->debug_name,value);
}

bool lisp::NativePairTraceAccess::is_prepared_promise_member(const Runtime& runtime,const Environment& lexical,
                                                            std::string_view name,const Value& candidate) {
    if (name!="force" && name!="make-promise" && name!="%make-forward-promise") return false;
    const auto* original_force=std::get_if<std::shared_ptr<Function>>(&runtime.promise_force_.data);
    const auto* member=std::get_if<std::shared_ptr<Function>>(&candidate.data);
    if (!original_force || !*original_force || !(*original_force)->closure || !member || !*member) return false;
    const auto& original=*(*original_force)->closure;
    const auto& root=top_level(runtime);
    const auto& fn=**member;
    if (!lexical.active || fn.closure!=&root || !fn.native || fn.debug_name!=name ||
        fn.replacement || fn.macro || fn.operative || fn.symbol_macro || fn.generic ||
        !verified_untyped_signature(fn,1) || !fn.rest_parameter.empty() ||
        original.get("%promise-class")!=Value(runtime.promise_class_)) return false;
    const auto expected=original.get(std::string(name));
    const auto* original_member=std::get_if<std::shared_ptr<Function>>(&expected.data);
    if (!original_member || !*original_member || fn.params!=(*original_member)->params ||
        fn.body!=(*original_member)->body) return false;
    if (name!="force") return is_verified_pair_callable(fn,root);
    const auto* code=fn.native.target<VerifiedLexicalControl>();
    return code && code->owner==&fn && code->mapping && code->plan.public_force && !code->member.expired();
}
#endif

lisp::Function::Native lisp::NativePairTraceAccess::link_bundled_force(Runtime& rt) {
    require_native_context(rt);
    const auto force=rt.promise_force_;
    const auto* original=std::get_if<std::shared_ptr<Function>>(&force.data);
    if (!original || !*original || !(*original)->closure ||
        top_level(rt).get("force")!=force)
        throw Error("live force binding is not the original bundled function");
    auto& library=*(*original)->closure;
    const auto type=library.get("%promise-class");
    if (!library.active || library.parent || library.get("force")!=force || type!=Value(rt.promise_class_))
        throw Error("bundled Force capture does not match the original Promise library");
    auto scope=std::make_shared<BundledForceScope>();
    scope->library=&library;
    constexpr std::array names{"%forward-next","%forward-cycle?","%force-promise","force"};
    constexpr std::array arities{1u,2u,1u,1u};
    for (unsigned i=0;i<names.size();++i) {
        const auto bound=library.get(names[i]);
        const auto* actual=std::get_if<std::shared_ptr<Function>>(&bound.data);
        if (!actual || !*actual || (*actual)->debug_name!=names[i] || (*actual)->closure!=&library ||
            (*actual)->native || (*actual)->replacement || (*actual)->macro || (*actual)->operative ||
            (*actual)->generic || !(*actual)->rest_parameter.empty() ||
            (*actual)->params.size()!=arities[i] || (*actual)->types.size()!=arities[i] ||
            std::any_of((*actual)->types.begin(),(*actual)->types.end(),[](const auto& t) { return !t.empty(); }) ||
            !(*actual)->result_type.empty() || (*actual)->body.size()!=1 ||
            !std::holds_alternative<Pair>((*actual)->body.front().data))
            throw Error("original bundled Force dependency is not a checked function: "+std::string(names[i]));
        auto& member=scope->entries[i];
        member.source=*actual;
        member.body=std::get<Pair>((*actual)->body.front().data);
        List parameters;
        for (const auto& param:(*actual)->params) parameters.emplace_back(Symbol{param});
        const auto definition=Value(List{Symbol{"defn"},Symbol{names[i]},parameters,(*actual)->body.front()});
#ifdef LAXIS_PORT_AOT
        const auto program=*prepared_promise_program(rt,definition);
#else
        const auto program=laxis::native::compile_pair_program(definition);
#endif
        if (!i) {
            auto plan=named_forward_guard(**actual);
            if (!plan) throw Error("missing original bundled forwarding reader shape");
            require_forward_guard_program(program);
            member.native=[mapping=seal(program),plan=std::move(*plan),lexical=&library](
                    Runtime& active,Environment& env,const List& arguments)->Value {
                return invoke_forward_guard<true>(active,env,arguments,mapping,plan,lexical);
            };
        } else {
            auto plan=native_pair::lexical_control_plan(Value(parameters),(*actual)->body.front());
            if (!plan || plan->private_member!=names[i-1] || plan->public_force!=(i==3) ||
                plan->protected_sites.size()!=(i==2 ? 2u : 0u))
                throw Error("missing original bundled Force dependency shape: "+std::string(names[i]));
            auto native=prepare_lexical_control(**actual,program,std::move(*plan));
            auto* control=native.target<VerifiedLexicalControl>();
            if (!control) throw Error("invalid bundled Force activation");
            member.native=[code=std::move(*control),compiled=scope.get()](
                    Runtime& active,Environment& env,const List& arguments)->Value {
                return code.invoke<true>(active,env,arguments,compiled);
            };
        }
    }
    return [runtime=&rt,force,type,scope=std::move(scope)](
                Runtime& active,Environment& env,const List& arguments)->Value {
        require_native_context(active);
        if (&active!=runtime || active.promise_force_!=force || Value(active.promise_class_)!=type ||
            top_level(active).get("force")!=force || scope->library->get("%promise-class")!=type)
            throw Error("bundled Force linkage lost its original binding identity");
        return scope->capture("force",1).native(active,env,arguments);
    };
}

#ifdef LAXIS_PORT_AOT
bool lisp::is_verified_studio_bootstrap(const Function& function,const Environment& lexical) {
    return verified_studio_bootstrap_callable(function,lexical);
}
#endif

bool lisp::is_verified_wiki_loader(const Function& function,const Environment& lexical) {
    constexpr auto& members=native_pair::wiki_root_members;
    constexpr auto loader=std::find_if(members.begin(),members.end(),[](const auto& member) {
        return member.first=="%wiki-load!";
    });
    static_assert(loader!=members.end());
    return is_wiki_root_member(function,lexical,static_cast<std::size_t>(loader-members.begin()));
}

bool lisp::is_verified_pair_callable(const Function& function,const Environment& lexical) noexcept {
#ifdef LAXIS_PORT_AOT
    if (const auto* code=function.native.target<VerifiedLexicalControl>(); code && code->budget_closure)
        return code->owner==&function && code->mapping && lexical.active && !lexical.parent &&
            function.closure && function.closure->captured && function.closure->parent==&lexical &&
            function.debug_name=="force-with-budget" && !function.replacement && !function.macro &&
            !function.operative && !function.generic && !function.symbol_macro &&
            verified_untyped_signature(function,2);
#endif
    if (const auto* closure=function.native.target<OwnedLexicalClosure>())
        return closure->valid(function,lexical);
    if (function.closure!=&lexical || lexical.parent || !lexical.active || !function.native ||
        function.replacement || function.macro || function.operative || function.symbol_macro ||
        function.generic || function.evaluates_code || function.evaluates_in_closure ||
        function.applies_function || function.calls_function || !function.rest_parameter.empty() ||
        !function.caller_parameter.empty() || function.body.empty() ||
        function.params.size()!=function.types.size())
        return false;
    if (const auto* code=function.native.target<VerifiedLexicalControl>();
        code && code->owner==&function && code->mapping &&
        (
#ifdef LAXIS_PORT_AOT
         (code->plan.scoped_catch && code->plan.arity==0 &&
          function.debug_name=="ide-memory-report" && function.result_type.empty() &&
          verified_ordinary_entry_signature(function,0) &&
          original_alien_dispatch_member(function,laxis::native::artifact::original_studio_memory_report())) ||
#endif
         ((code->plan.scoped_text || code->plan.scoped_forward) &&
           verified_ordinary_entry_signature(function,code->plan.arity)) ||
         (!code->plan.recursive_name.empty() && function.debug_name==code->plan.recursive_name &&
          verified_untyped_signature(function,code->plan.arity)) ||
         (code->plan.sequence_part && function.debug_name=="parallel-map-part" &&
          verified_untyped_signature(function,4)) ||
         (code->plan.sequence_entry && function.debug_name=="parallel-map" &&
          verified_untyped_signature(function,2)) ||
         (code->plan.sequence_filter && function.debug_name=="parallel-filter" &&
          verified_untyped_signature(function,2))))
        return true;
    if (function.body.size()!=1) return false;
    const auto prepared=[&]<bool TypeOf,bool QuoteTail=false,bool LexicalLet=false,bool At=false,
                             bool Self=false,bool Terminal=false,bool BigInt=false,bool Initializer=false,
                             bool MapListPair=false>() {
        using Target=decltype(prepare_native<TypeOf,QuoteTail,LexicalLet,At,Self,Terminal,BigInt,Initializer,MapListPair>(
            std::declval<const Function&>(),std::declval<const PairProgram&>()));
        return function.native.target<Target>()!=nullptr;
    };
    if (const auto* scope=function.native.target<VerifiedSemaphoreScope>())
        return scope->owner==&function && scope->mapping;
    if (const auto* tail=function.native.target<VerifiedPrivateLexicalTail>(); tail && tail->lazy)
        return tail->owner==&function && tail->mapping && tail->lazy_rank==1 &&
               tail->members.size()==3 && !tail->members.front().expired() && !tail->members.back().expired();
    if (const auto* factory=function.native.target<CapturedFactoryNative>())
        return factory->owner==&function && factory->entry && factory->child;
    if (const auto* factory=function.native.target<IteratorFactoryNative>())
        return factory->owner==&function && factory->entry && factory->child;
    if (const auto* constant=function.native.target<VerifiedNullaryLiteral>())
        return constant->owner==&function && function.params.empty() && constant->entry;
    using IsolatedLeaf=decltype(prepare_native<false>(function,std::declval<const PairProgram&>(),
        {},{},std::declval<Runtime*>()));
    return function.native.target<IsolatedLeaf>()!=nullptr ||
           prepared.template operator()<false>() || prepared.template operator()<true>() ||
           prepared.template operator()<false,true>() || prepared.template operator()<false,false,true>() ||
           prepared.template operator()<false,false,false,true>() ||
           prepared.template operator()<false,false,false,false,true>() ||
           import_rank(function.native,function) ||
           prepared.template operator()<false,false,false,false,false,false,true>() ||
           prepared.template operator()<false,false,true,false,false,false,true>() ||
           prepared.template operator()<false,false,false,true,false,false,true>() ||
           prepared.template operator()<false,false,false,false,false,false,false,false,true>() ||
           function.native.target<decltype(prepare_native<false,false,false,false,false,false,false,false,
               false,false,false,false,false,native_pair::ObjectCall::Identity,false,true>(
               std::declval<const Function&>(),std::declval<const PairProgram&>()))>()!=nullptr ||
           function.native.target<decltype(prepare_live_class_constructor(
               std::declval<const Function&>(),std::declval<const PairProgram&>()))>()!=nullptr ||
           (named_map_dynamic(function) && function.native.target<decltype(prepare_map_dynamic(
               std::declval<const Function&>(),std::declval<const PairProgram&>()))>()!=nullptr) ||
           function.native.target<decltype(prepare_map_car(
               std::declval<const Function&>(),std::declval<const PairProgram&>()))>()!=nullptr ||
           function.native.target<decltype(prepare_force_slot(
               std::declval<const Function&>(),std::declval<const PairProgram&>()))>()!=nullptr ||
           function.native.target<decltype(prepare_lexical_car(
               std::declval<const Function&>(),std::declval<const PairProgram&>()))>()!=nullptr ||
           function.native.target<decltype(prepare_nested_tail(
               std::declval<const Function&>(),std::declval<const PairProgram&>()))>()!=nullptr ||
           function.native.target<decltype(prepare_live_class_test(
               std::declval<const Function&>(),std::declval<const PairProgram&>()))>()!=nullptr ||
           function.native.target<decltype(prepare_forward_guard(
               std::declval<const Function&>(),std::declval<const PairProgram&>(),
               std::declval<native_pair::ForwardGuardPlan>()))>()!=nullptr ||
           [&] {
               const auto* assignment=function.native.target<VerifiedLocalAssignment>();
               return assignment && assignment->owner==&function && assignment->entry;
           }();
}
bool lisp::is_verified_nullary_pair_leaf_callable(const Function& function,const Environment& lexical) noexcept {
    return verified_captured_iterator(function,lexical) ||
           (function.params.empty() && function.result_type.empty() &&
            is_verified_pair_callable(function,lexical) && !import_rank(function.native,function));
}
bool lisp::is_verified_untyped_pair_rank_below(const Function& function,const Environment& lexical,
                                               unsigned arity,unsigned ceiling) noexcept {
    if (!verified_untyped_signature(function,arity) || !is_verified_pair_callable(function,lexical))
        return false;
    const auto* rank=import_rank(function.native,function);
    return rank ? *rank && *rank<ceiling : ceiling!=0;
}
bool lisp::is_verified_untyped_pair_initializer_callable(const Function& function,const Environment& lexical,
                                                         unsigned arity) noexcept {
    return is_verified_untyped_pair_rank_below(function,lexical,arity,2);
}
bool lisp::is_verified_untyped_pair_callable(const Function& function,const Environment& lexical,unsigned arity) noexcept {
    return is_verified_untyped_pair_rank_below(function,lexical,arity,1);
}
bool lisp::is_verified_untyped_unary_pair_callable(const Function& function,const Environment& lexical) noexcept {
    return is_verified_untyped_pair_callable(function,lexical,1);
}

void lisp::install_pair_compiler(Runtime& rt) {
    rt.bind_host("compile",[](Runtime& active,Environment& env,const List& args)->Value {
        arity(args,1);
        NativePairTraceAccess::require_native_context(active);
        auto& root=NativePairTraceAccess::top_level(active);
        const auto name=symbol(args[0]);
        const auto binding=env.get(name);
        const auto f=std::get_if<std::shared_ptr<Function>>(&binding.data);
        if(!f || !*f || (*f)->closure!=&root || (*f)->native || (*f)->replacement ||
           (*f)->macro || (*f)->operative || (*f)->generic || !(*f)->rest_parameter.empty() ||
           (*f)->body.empty())
            throw Error("definition is outside the managed native subset");
        List params;
        for(std::size_t i=0;i<(*f)->params.size();++i) {
            Symbol name{(*f)->params[i]};
            const auto& type=(*f)->types[i];
            if(type.empty()) params.emplace_back(std::move(name));
            else params.emplace_back(List{std::move(name),Symbol{type}});
        }
        List definition{Symbol{"defn"},args[0],std::move(params)};
        if(!(*f)->result_type.empty()) definition.emplace_back(Symbol{(*f)->result_type});
        definition.insert(definition.end(),(*f)->body.begin(),(*f)->body.end());
        auto program=laxis::native::compile_pair_program(definition);
        if(!native_pair::bindings_match(root,program.dependencies))
            throw Error("compiled pairs require canonical primitive bindings");
        auto candidate=prepare_checked_native(**f,program,root);
        link_verified_import(**f,candidate,root,root);
        check_verified_import_chain(**f,**f,candidate,root,root);
        (*f)->native=std::move(candidate);
        return binding;
    });
}



void lisp::require_pair_compiler_context(const Runtime& rt) {
    NativePairTraceAccess::require_native_context(rt);
}

namespace {
std::optional<Value> prepare_module_phase_request(const Runtime&,const List&);
std::optional<Value> prepare_module_terminal_request(const List&);
std::optional<Value> prepare_module_declaration_actions(const List&);
std::optional<Value> prepare_control_phase_request(const Runtime&,const List&);
std::optional<Value> prepare_ui_phase_request(const Runtime&,const List&);
std::optional<Value> prepare_standalone_declarations(const Value&);
}

std::string lisp::compile_pair_file_source(const Runtime& rt,const std::string& source) {
    require_pair_compiler_context(rt);
    if (!source.empty() && source.size()<=laxis::native::artifact::source_limit) {
        Reader reader(std::string_view(source),"<input>");
        auto first=reader.next();
        if (first && std::holds_alternative<Pair>(first->data)) {
            const auto operation=car(*first);
            std::optional<Value> standalone;
            if (operation==Value(Symbol{"do"})) {
                if (!reader.next()) standalone=prepare_standalone_declarations(*first);
            } else if (operation==Value(Symbol{"defn"}) || operation==Value(Symbol{"def"}) ||
                       operation==Value(Symbol{"defclass"}) || operation==Value(Symbol{"defgeneric"})) {
                List forms{Symbol{"do"},*first};
                bool complete=false;
                while (forms.size()<=16) {
                    auto form=reader.next();
                    if (!form) {complete=true;break;}
                    forms.push_back(std::move(*form));
                }
                if (complete && forms.size()>2) {
                    Value body=std::move(forms);
                    body.origin=first->origin;
                    standalone=prepare_standalone_declarations(body);
                }
            }
            if (standalone) {
                const auto bytes=laxis::native::make_pair_file_artifact(repr(*standalone));
                return {reinterpret_cast<const char*>(bytes.data()),bytes.size()};
            }
        }
        if (first && std::holds_alternative<Pair>(first->data) && car(*first)==Value(Symbol{"load"})) {
            List forms{*first};
            while (forms.size()<8) {
                auto form=reader.next();
                if (!form) break;
                forms.push_back(std::move(*form));
            }
            if (const auto phase=prepare_module_phase_request(rt,forms)) {
                const auto bytes=laxis::native::make_pair_file_artifact(repr(*phase));
                return {reinterpret_cast<const char*>(bytes.data()),bytes.size()};
            }
            if (const auto control=prepare_control_phase_request(rt,forms)) {
                const auto bytes=laxis::native::make_pair_file_artifact(repr(*control));
                return {reinterpret_cast<const char*>(bytes.data()),bytes.size()};
            }
            if (const auto actions=prepare_module_declaration_actions(forms)) {
                const auto bytes=laxis::native::make_pair_file_artifact(repr(*actions));
                return {reinterpret_cast<const char*>(bytes.data()),bytes.size()};
            }
            if (const auto ui=prepare_ui_phase_request(rt,forms)) {
                const auto bytes=laxis::native::make_pair_file_artifact(repr(*ui));
                return {reinterpret_cast<const char*>(bytes.data()),bytes.size()};
            }
            auto bundled=bundle_checked_native_module(forms);
            if (bundled.size()==1 && checked_native_module_request(bundled.front())) {
                const auto bytes=laxis::native::make_pair_file_artifact(repr(bundled.front()));
                return {reinterpret_cast<const char*>(bytes.data()),bytes.size()};
            }
            if (const auto terminal=prepare_module_terminal_request(forms)) {
                const auto bytes=laxis::native::make_pair_file_artifact(repr(*terminal));
                return {reinterpret_cast<const char*>(bytes.data()),bytes.size()};
            }
        }
    }
    const auto bytes=laxis::native::make_pair_file_artifact(source);
    return {reinterpret_cast<const char*>(bytes.data()),bytes.size()};
}

NativePairTraceAccess::IsolatedSequenceCallback NativePairTraceAccess::prepare_isolated_sequence_callback(
        Runtime& runtime,const Value& value) {
    require_native_context(runtime);
    auto& lexical=top_level(runtime);
    const auto* binding=std::get_if<std::shared_ptr<Function>>(&value.data);
    if (!binding || !*binding || !is_verified_untyped_unary_pair_callable(**binding,lexical))
        throw Error("native sequence worker requires a verified native unary callback");
    const auto original=*binding;
    const auto& body=original->body.front();
    const auto parts=list(body);
    if (parts.size()!=3 || parts.front()!=Value(Symbol{"+"}) ||
        parts[1]!=Value(Symbol{original->params.front()}) ||
        !std::holds_alternative<std::int64_t>(parts[2].data) ||
        !has_inert_expansion(runtime,lexical,body))
        throw Error("native sequence worker currently requires an inert unary arithmetic callback");
#ifdef LAXIS_PORT_AOT
    const Value source=List{Symbol{"defn"},Symbol{original->debug_name},
        List{Symbol{original->params.front()}},body};
    auto program=*prepared_sequence_callback(runtime,source);
#else
    const Value source=List{Symbol{"defn"},Symbol{"%sequence-worker-callback"},
        List{Symbol{original->params.front()}},body};
    auto program=laxis::native::compile_pair_program(source);
#endif
    if (program.arity!=1 || program.slots!=3 || program.result_slot!=2 ||
        program.dependencies!=native_pair::mask(native_pair::Primitive::Add) ||
        !native_pair::bindings_match(lexical,program.dependencies))
        throw Error("invalid native sequence callback program");
    auto mapping=seal(program);
    const auto* parent_lexical=&lexical;
    return [original,mapping,program=std::move(program),parent_lexical](Runtime& worker,const Value& cloned) {
        NativePairTraceAccess::require_isolated_native_leaf(worker,&worker);
        auto& scope=NativePairTraceAccess::top_level(worker);
        const auto* binding=std::get_if<std::shared_ptr<Function>>(&cloned.data);
        if (&scope==parent_lexical || !binding || !*binding || *binding==original ||
            (*binding)->debug_name!=original->debug_name || (*binding)->params!=original->params ||
            (*binding)->body!=original->body || (*binding)->closure!=&scope ||
            ((*binding)->native.target_type()!=original->native.target_type() &&
             !(*binding)->native.target<decltype(prepare_native<false>(**binding,program,{},mapping,&worker))>()) ||
            !is_verified_untyped_unary_pair_callable(**binding,scope) ||
            !native_pair::bindings_match(scope,program.dependencies) ||
            !NativePairTraceAccess::has_inert_expansion(worker,scope,(*binding)->body.front()))
            throw Error("native sequence worker lost its authenticated callback clone");
        (*binding)->native=prepare_native<false>(**binding,program,{},mapping,&worker);
    };
}

Value NativePairTraceAccess::prepare_owned_lazy_transform(Runtime& rt,Environment& env,const Value& source,
                                                          std::string_view bytes) {
    require_native_context(rt);
    const auto verified=laxis::native::verify_pair_file_artifact(
        std::span(reinterpret_cast<const std::uint8_t*>(bytes.data()),bytes.size()));
    if (verified.size()!=1) throw Error("invalid compiled lazy transform artifact count");
    return prepare_authenticated_lazy_transform(rt,env,source,verified[0].source,verified[0].program);
}
Value NativePairTraceAccess::prepare_authenticated_lazy_transform(Runtime& rt,Environment& env,const Value& source,
        const Value& expected,const PairProgram& program) {
    require_native_context(rt);
    const auto lambda=list(source);
    if (lambda.size()!=3 || lambda.front()!=Value(Symbol{"fn"}) ||
        lambda[1]!=Value(List{Symbol{"v"}}))
        throw Error("invalid compiled lazy transform");
    const auto body=list(lambda[2]);
    if (body.size()!=3 || body[0]!=Value(Symbol{"+"}) || body[1]!=Value(Symbol{"v"}) ||
        !std::holds_alternative<std::int64_t>(body[2].data))
        throw Error("invalid compiled lazy transform");
    const Value definition=List{Symbol{"defn"},Symbol{"%owned-lazy-transform"},lambda[1],lambda[2]};
    if (expected!=definition || program.arity!=1 || !native_pair::bindings_match(env,program.dependencies))
        throw Error("invalid compiled lazy transform bindings or payload");
    auto function=rt.make_function(lambda[1],lambda,2,env);
    auto fn=std::get<std::shared_ptr<Function>>(function.data);
    fn->native=prepare_checked_native(*fn,program,env);
    return function;
}

void NativePairTraceAccess::install_literal_phase_definition(Runtime& rt,Environment& lexical,const Value& definition,
                                                            std::string_view bytes) {
    require_native_context(rt);
    const auto verified=laxis::native::verify_pair_file_artifact(
        std::span(reinterpret_cast<const std::uint8_t*>(bytes.data()),bytes.size()));
    const auto forms=list(definition);
    if (verified.size()!=1 || verified[0].source!=definition ||
        forms.size()!=4 || !std::holds_alternative<Nil>(forms[2].data) ||
        !std::holds_alternative<std::int64_t>(forms[3].data) || verified[0].program.dependencies)
        throw Error("invalid compiled phase module definition");
    auto function=prepare_definition(rt,forms,definition,lexical);
    auto fn=std::get<std::shared_ptr<Function>>(function.data);
    fn->native=prepare_checked_native(*fn,verified[0].program,lexical);
    lexical.define(symbol(forms[1]),std::move(function));
}

bool lisp::checked_native_load_name(std::string_view name) {
    if (!name.ends_with(".lxs") || name.size()<=4 || name.size()>128 || name.front()=='.')
        return false;
    return std::all_of(name.begin(),name.end(),[](unsigned char ch) {
        return (ch>='a' && ch<='z') || (ch>='A' && ch<='Z') || (ch>='0' && ch<='9')
            || ch=='-' || ch=='_' || ch=='.';
    });
}

namespace {
const HostLoadEntry& checked_source_host(const Environment& env) {
    const auto binding=env.get("load");
    const auto* slot=std::get_if<std::shared_ptr<Function>>(&binding.data);
    if (!slot || !*slot) throw Error("compiled source load requires canonical host load");
    const auto& fn=**slot;
    const auto* host=fn.native.target<HostLoadEntry>();
    if (!host || !host->resolve_source || fn.debug_name!="load" || !fn.body.empty()
        || fn.replacement || fn.generic || fn.macro || fn.operative || fn.symbol_macro
        || fn.evaluates_code || fn.evaluates_in_closure || fn.applies_function || fn.calls_function)
        throw Error("compiled source load requires canonical host load");

    return *host;
}
Value checked_expression_definition(const Value& body) {
    Value definition=List{Symbol{"defn"},Symbol{"%native-source-load"},Nil{},body};
    definition.origin=body.origin;
    return definition;
}
Value run_checked_expression(Runtime& rt,Environment& env,const Value& body,const std::string& origin) {
    const auto definition=checked_expression_definition(body);
    const auto program=laxis::native::compile_pair_program(definition);
    if (!native_pair::bindings_match(env,program.dependencies))
        throw Error("compiled source load requires canonical arithmetic bindings: "+origin);
    const auto lexical=NativePairTraceAccess::prepare_definition(rt,list(definition),definition,env);
    const auto owned=std::get<std::shared_ptr<Function>>(lexical.data);
    auto native=prepare_checked_native(*owned,program,env);
    return native(rt,env,{});
}
Value run_checked_arithmetic(Runtime& rt,Environment& env,const Value& body,const List& calls,
                             const std::string& origin) {
    for (const auto& call:calls)
        if (NativePairTraceAccess::has_call_transformer(rt,env,call))
            throw Error("compiled source load refuses active arithmetic transformer: "+origin);
    auto result=run_checked_expression(rt,env,body,origin);
    if (calls.empty()) result.origin=body.origin;
    return result;
}
}
Value lisp::load_checked_native_source(Runtime& rt,const Value& argument) {
    require_pair_compiler_context(rt);
    auto& env=NativePairTraceAccess::top_level(rt);
    const auto* name=std::get_if<Text>(&argument.data);
    if (!name || !checked_native_load_name(*name->storage))
        throw Error("compiled source load requires a local .lxs filename");
    const auto& host=checked_source_host(env);
    // Use the ordinary host's exact resolver, not read-text-file, suffix
    // rewriting, search outside that host's scope, or interpreter fallback.
    const auto source=host.resolve_source(*name->storage);
    // No dispatch is installed: source using a custom reader is explicitly
    // outside this checked mode and gets the Reader's ordinary unavailable error.
    Reader reader(source.bytes,source.origin);
    const auto body=reader.next();
    if (!body || reader.next())
        throw Error("compiled source load requires one closed native arithmetic expression: "+source.origin);
    const auto calls=checked_native_load_calls(*body);
    if (!calls)
        throw Error("compiled source load requires one closed native arithmetic expression: "+source.origin);
    return run_checked_arithmetic(rt,env,*body,*calls,source.origin);
}

namespace {
Value activate_checked_artifacts(Runtime& rt,const std::vector<laxis::native::VerifiedPairArtifact>& artifacts) {
    auto& lexical=NativePairTraceAccess::top_level(rt);
    if (artifacts.size()==1 && !artifacts.front().initializer) {
        const auto& artifact=artifacts.front();
        if (!native_pair::bindings_match(lexical,artifact.program.dependencies))
            throw Error("compiled pairs require canonical primitive bindings");
        const auto forms=list(artifact.source);
        auto function=NativePairTraceAccess::prepare_definition(rt,forms,artifact.source);
        auto fn=std::get<std::shared_ptr<Function>>(function.data);
        fn->native=prepare_checked_native(*fn,artifact.program,lexical);
        link_private_forward_import(*fn,lexical,lexical,{});
        link_verified_import(*fn,fn->native,lexical,lexical);
        check_verified_import_chain(*fn,*fn,fn->native,lexical,lexical);
        return lexical.define(symbol(forms[1]),std::move(function));
    }

    // Stage definitions and pure constructors in source order. The staged
    // namespace is used for initializer lookup; function closures still
    // belong to the actual live runtime root.
    Environment staged=lexical;
    std::vector<std::shared_ptr<Function>> functions(artifacts.size());
    std::set<std::string,std::less<>> owned_generics;
    const auto mixed=std::any_of(artifacts.begin(),artifacts.end(),[](const auto& artifact) {
        return artifact.initializer.has_value();
    });
    bool publishes_template_macro=false;
    Value result;
    for (std::size_t i=0;i<artifacts.size();++i) {
        const auto& artifact=artifacts[i];
        if (mixed && NativePairTraceAccess::has_call_transformer(rt,staged,artifact.source))
            throw Error("compiled module initialization refuses active declaration transformer");
        const auto forms=list(artifact.source);
        if (const auto& init=artifact.initializer) {
            if (init->template_macro) {
                native_pair::require_unshadowed_managed_syntax(staged,symbol(forms[0]).c_str(),
                    "compiled syntax registration requires an unshadowed declaration");
                if (lisp::car(forms[3])==Value(Symbol{"list"}) &&
                    (!native_pair::bindings_match(staged,native_pair::mask(native_pair::Primitive::List)) ||
                     NativePairTraceAccess::has_call_transformer(rt,staged,forms[3])))
                    throw Error("compiled syntax template requires canonical list construction");
                auto transformer=NativePairTraceAccess::prepare_template_macro(rt,forms,artifact.source,lexical);
                if (init->native_transformer) {
                    const auto fn=std::get<std::shared_ptr<Function>>(transformer.data);
                    auto plan=native_pair::ordered_body_control_plan(
                        laxis::native::artifact::native_transformer_signature(artifact.source),fn->body);
                    if (!plan || !plan->owned_closures)
                        throw Error("compiled macro requires a verified native phase plan");
                    fn->native=prepare_lexical_control(*fn,artifact.program,std::move(*plan));
                }
                result=staged.define(init->binding,std::move(transformer));
                publishes_template_macro=true;
                continue;
            }
            if (init->native_value_factory) {
                native_pair::require_unshadowed_managed_syntax(staged,"def",
                    "compiled closure factory requires an unshadowed definition");
                const auto& operation=init->native_factory_operation;
                const bool rule=operation=="meta-rule";
                if (!operation.empty()) {
                    auto binding=lexical.get(operation);
                    const auto* helper=std::get_if<std::shared_ptr<Function>>(&binding.data);
                    const auto arity=rule ? 3u : 2u;
                    if (!helper || !*helper || (*helper)->debug_name!=operation ||
                        !verified_untyped_signature(**helper,arity) || !is_verified_pair_callable(**helper,lexical))
                        throw Error("compiled value factory requires its original native constructor");
                    List layout{Symbol{"list"}};
                    for (const auto& param:(*helper)->params) layout.emplace_back(Symbol{param});
                    if ((*helper)->body!=List{Value(std::move(layout))})
                        throw Error("compiled value factory requires its original native constructor");
                }
                const auto definition=laxis::native::artifact::closure_factory_definition(artifact.source);
                auto owner=NativePairTraceAccess::prepare_definition(rt,list(definition),artifact.source,lexical);
                const auto fn=std::get<std::shared_ptr<Function>>(owner.data);
                fn->native=prepare_checked_native(*fn,artifact.program,staged);
                auto value=fn->native(rt,lexical,{});
                if (operation.empty()) {
                    const auto* closure=std::get_if<std::shared_ptr<Function>>(&value.data);
                    if (!closure || !*closure || !is_verified_pair_callable(**closure,lexical))
                        throw Error("compiled closure factory did not return an authenticated native closure");
                    if ((*closure)->debug_name.empty()) (*closure)->debug_name=init->binding;
                    if (!(*closure)->definition_origin) (*closure)->definition_origin=artifact.source.origin;
                } else {
                    const auto fields=list(value);
                    if (rule ? fields.size()!=3 : fields.size()!=2 || fields[0]!=Value(Symbol{init->binding}))
                        throw Error("compiled value factory returned an invalid descriptor");
                    if (rule || operation=="meta-pass") {
                        const auto* callback=std::get_if<std::shared_ptr<Function>>(&fields.back().data);
                        if (!callback || !*callback || !is_verified_pair_callable(**callback,lexical))
                            throw Error("compiled value factory requires an authenticated callback");
                    } else if (!is_list(fields[1])) throw Error("compiled language factory requires a pass list");
                }
                result=staged.define(init->binding,std::move(value));
                continue;
            }
            if (init->literal_binding) {
                native_pair::require_unshadowed_managed_syntax(staged,"def",
                    "compiled constant requires an unshadowed definition");
                native_pair::require_unshadowed_managed_syntax(staged,"quote",
                    "compiled constant requires unshadowed literal data");
                result=staged.define(init->binding,*init->literal_binding);
                continue;
            }
            if (init->generic_arity) {
                native_pair::require_unshadowed_managed_syntax(staged,symbol(forms[0]).c_str(),
                    "compiled generic requires unshadowed declaration syntax");
                if (!native_pair::canonical_generic_binding(staged))
                    throw Error("compiled generic requires the canonical generic constructor");
                auto value=native_pair::GenericEntry{}(rt,staged,List{std::int64_t(*init->generic_arity)});
                std::get<std::shared_ptr<Function>>(value.data)->debug_name=init->binding;
                owned_generics.insert(init->binding);
                result=staged.define(init->binding,std::move(value));
                continue;
            }
            if (init->method) {
                native_pair::require_unshadowed_managed_syntax(staged,"defmethod",
                    "compiled method requires unshadowed defmethod");
                if (!owned_generics.contains(init->binding) || !native_pair::canonical_add_method_binding(staged))
                    throw Error("compiled method requires a canonical registration on a staged generic");
                List specializers;
                specializers.reserve(init->method->specializers.size());
                for (const auto& id:init->method->specializers) {
                    auto type=std::holds_alternative<Nil>(id.data) ? Value(Nil{}) : staged.get(symbol(id));
                    if (!std::holds_alternative<Nil>(id.data) && !std::holds_alternative<ClassRef>(type.data))
                        throw Error("compiled method requires an ordinary specializer class");
                    specializers.push_back(std::move(type));
                }
                const auto definition=laxis::native::artifact::method_definition({artifact.source,init});
                auto function=NativePairTraceAccess::prepare_definition(rt,list(definition),artifact.source,lexical);
                result=native_pair::AddMethodEntry{}(rt,staged,List{staged.get(init->binding),specializers,function});
                functions[i]=std::get<std::shared_ptr<Function>>(function.data);
                continue;
            }
            if (init->wiki_tables) {
                result=staged.define(init->binding,Nil{});
                continue;
            }
            if (forms.front()==Value(Symbol{"defclass"}))
                native_pair::require_unshadowed_managed_syntax(staged,"defclass",
                    "compiled class initializer requires an unshadowed declaration");
            if (!native_pair::canonical_object_call(staged,native_pair::ObjectCall::Class))
                throw Error("compiled class initializer requires canonical class binding");
            // Ordinary quote is syntax, not a call. Replay only the verified
            // pure class constructor, without evaluating any source form.
            auto parent=init->class_parent ? staged.get(symbol(*init->class_parent)) : Value(Nil{});
            if (init->class_parent && (symbol_transformer(parent) || !std::holds_alternative<ClassRef>(parent.data)))
                throw Error("compiled class requires an ordinary parent class");
            auto type=native_pair::ObjectClassEntry{}(rt,staged,List{init->name,std::move(parent),init->slots});
            result=staged.define(init->binding,std::move(type));
        } else {
            auto function=NativePairTraceAccess::prepare_definition(rt,forms,artifact.source);
            functions[i]=std::get<std::shared_ptr<Function>>(function.data);
            result=staged.define(symbol(forms[1]),std::move(function));
        }
    }
    for (std::size_t i=0;i<artifacts.size();++i) {
        const auto& function=functions[i];
        if (!function) continue;
        if (!native_pair::bindings_match(staged,artifacts[i].program.dependencies))
            throw Error("compiled pairs require canonical primitive bindings");
        if (native_pair::literal_type_of_form(function->body.front())) require_type_of_binding(staged);
        if (native_pair::managed_lexical_let_form(function->body.front()))
            native_pair::require_managed_let_syntax(staged);
        if (native_pair::literal_named_at_form(function->body.front()))
            require_named_at_binding(staged);
    }
    for (std::size_t i=0;i<artifacts.size();++i) {
        if (auto& function=functions[i])
            function->native=prepare_checked_native(*function,artifacts[i].program,staged);
    }

    // The lazy take lexical region has two checked import-free module
    // dependencies and one runtime-owned Force edge. Publish its rank in the
    // tentative graph only after checking both original staged leaf identities.
    for (const auto& function:functions) if (function) {
        const auto* tail=function->native.target<VerifiedPrivateLexicalTail>();
        if (tail && tail->lazy) link_private_forward_import(*function,lexical,staged,functions);
    }

    // Resolve imports against the complete tentative namespace, but require
    // every candidate's closure to be owned by this actual live runtime root.
    for (unsigned pass=0;pass<max_closed_import_rank;++pass) {
        bool deferred=false;
        for (const auto& fn:functions)
            if (fn) deferred|=!link_verified_import(*fn,fn->native,lexical,staged,true);
        if (!deferred) break;
    }
    for (const auto& fn:functions) {
        if (!fn) continue;
        link_private_forward_import(*fn,lexical,staged,functions);
        link_verified_import(*fn,fn->native,lexical,staged);
        check_verified_import_chain(*fn,*fn,fn->native,lexical,staged);
    }

    // Check compiler-phase helpers only after linking, without expanding
    // or executing any macro body during registration.
    for (const auto& artifact:artifacts) if (artifact.initializer) {
        for (const auto& [name,arity]:artifact.initializer->phase_helpers) {
            const auto binding=staged.get(name);
            const auto* helper=std::get_if<std::shared_ptr<Function>>(&binding.data);
            if (!helper || !*helper || (*helper)->debug_name!=name ||
                !verified_untyped_signature(**helper,arity) || !is_verified_pair_callable(**helper,lexical))
                throw Error("compiled syntax registration requires a verified native phase helper: "+name);
        }
    }
    // Commit once, after all definitions and all executable mappings exist.
    lexical.bindings.swap(staged.bindings);
    if (publishes_template_macro) NativePairTraceAccess::enable_transformer_lookup(rt);
    return result;
}


}

namespace {
struct BundledForceExpressionFrame : laxis::native::OwnedPredicateFrame {
    std::array<std::shared_ptr<Function>,2> originals;
    const std::array<Function::Native,2>* linked;
};
std::pair<const laxis::native::CallSite&,unsigned> bundled_force_expression_call(
        const BundledForceExpressionFrame& frame,unsigned target,unsigned arity) {
    if (frame.failure_slot!=laxis::native::verified_owned_predicate_frame_marker ||
        !frame.runtime || !frame.diagnostic_env || !frame.linked ||
        target>=frame.slots.size() || arity!=1)
        throw Error("invalid bundled native expression frame");
    const auto site=std::find_if(frame.calls.begin(),frame.calls.end(),
        [target](const auto& entry) { return entry.slot==target; });
    if (site==frame.calls.end() || site->arity!=1 || site->path.empty())
        throw Error("invalid bundled native expression site");
    const auto& name=symbol(car(site->path.back()));
    if (name=="force") return {*site,0};
    if (name=="make-promise") return {*site,1};
    throw Error("unexpected bundled native expression binding");
}
unsigned capture_bundled_expression(void* opaque,unsigned target,unsigned arity) noexcept {
    auto& frame=*static_cast<BundledForceExpressionFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        const auto [site,index]=bundled_force_expression_call(frame,target,arity);
        try {
            const auto& name=symbol(car(site.path.back()));
            const auto current=NativePairTraceAccess::top_level(*frame.runtime).get(name);
            if (current!=Value(frame.originals[index]))
                throw Error("bundled expression lost its original binding identity: "+name);
            frame.slots[target]=current;
        } catch (...) {
            auto path=site.path;
            path.push_back(car(path.back()));
            NativePairTraceAccess::raise_native_multicall(*frame.runtime,*frame.diagnostic_env,path,
                                                        std::current_exception());
        }
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
unsigned invoke_bundled_expression(void* opaque,unsigned target,const unsigned char* slots,unsigned arity) noexcept {
    auto& frame=*static_cast<BundledForceExpressionFrame*>(opaque);
    if (frame.failure) return 1;
    try {
        const auto [site,index]=bundled_force_expression_call(frame,target,arity);
        if (!slots || slots[0]>=frame.slots.size() ||
            frame.slots[target]!=Value(frame.originals[index]))
            throw Error("invalid bundled native expression operands");
        frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
            *frame.runtime,*frame.diagnostic_env,site.path,*frame.originals[index],
            (*frame.linked)[index],List{frame.slots[slots[0]]});
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
const AddressTable bundled_force_expression_thunks=[] {
    auto table=multicall_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::CaptureVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&capture_bundled_expression);
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&invoke_bundled_expression);
    return table;
}();

Value activate_bundled_force_expression(Runtime& rt,const laxis::native::VerifiedPairArtifact& artifact) {
    const auto& program=artifact.program;
    if (program.arity || !program.owned_predicate || program.owned_predicate_sibling ||
        program.dependencies || program.retained_bigint_slots || program.slots>64)
        throw Error("invalid generated bundled Force expression");
    auto& root=NativePairTraceAccess::top_level(rt);
    const auto& source=artifact.source;
    const auto ctor=list(source)[1];
    if (NativePairTraceAccess::has_call_transformer(rt,root,source) ||
        NativePairTraceAccess::has_call_transformer(rt,root,ctor))
        throw Error("bundled Force expression requires ordinary call syntax");
    std::vector<Site> sites;
    map_sites<true>(source,sites);
    if (sites.size()!=program.slots || program.result_slot>=sites.size())
        throw Error("invalid generated bundled Force source map");
    auto descriptors=native_pair::literal_named_native_import_tree({},Nil{},source);
    auto calls=map_import_tree(sites,program,descriptors);
    if (calls.size()!=2) throw Error("invalid generated bundled Force call tree");
    auto mapping=seal(program);
    const std::array predicates{map_owned_predicate(program,sites,mapping,*program.owned_predicate,
                                     static_cast<unsigned>(program.words.size()))};
    // Public operators resolve in caller order. The private code they link
    // uses the real captured library scope and never writes user bindings.
    const std::array linked{NativePairTraceAccess::link_bundled_force(rt),
                            NativePairTraceAccess::link_bundled_promise_constructor(rt)};
    const std::array originals{std::get<std::shared_ptr<Function>>(root.get("force").data),
                               std::get<std::shared_ptr<Function>>(root.get("make-promise").data)};
    Function owner;
    owner.closure=&root;
    std::vector<Value> slots(program.slots);
    BundledForceExpressionFrame frame{
        laxis::native::OwnedPredicateFrame{laxis::native::MultiCallFrame{
            laxis::native::CrossCallFrame{
                laxis::native::SelfTailFrame{laxis::native::Frame{
                    slots,{},laxis::native::verified_owned_predicate_frame_marker,&rt},&owner},
                nullptr,nullptr,&root,0,0},calls},predicates},
        originals,&linked};
    const auto status=reinterpret_cast<Entry>(mapping.get())(&frame,&bundled_force_expression_thunks);
    if (frame.failure) std::rethrow_exception(frame.failure);
    if (status) throw Error("bundled Force expression machine entry failed");
    return std::move(slots[program.result_slot]);
}
Value invoke_bundled_wiki(Runtime&,Environment&,const List& arguments) {
    // Match the standard Wiki isolation and lazy snapshot. This runtime
    // activates the shipped Lisp module's ARM64 code, never its evaluator.
    struct Session {
        std::istringstream input;
        std::ostringstream output;
        Runtime engine{input,output};
    };
    thread_local std::unique_ptr<Session> wiki;
    if (!wiki) {
        auto session=std::make_unique<Session>();
        auto& engine=session->engine;
        engine.set_text_reader([](const std::string& file)->std::string {
            if (file=="lib/wiki-entries.lxd") return std::string(wiki_entries);
            if (file=="lib/wiki-terms.lxd") return std::string(wiki_terms);
            throw Error("unknown bundled Wiki input");
        });
        std::vector<laxis::native::VerifiedPairArtifact> module;
        for (auto& item:laxis::native::artifact::module_source(wiki_source,"lib/wiki.lxs")) {
            auto program=item.initializer ? PairProgram{} : laxis::native::compile_pair_program(item.source);
            if (!item.initializer && (program.words.empty() || program.words.size()>laxis::native::artifact::word_limit))
                throw Error("bundled Wiki native instruction limit");
            module.push_back({std::move(item.source),std::move(program),std::move(item.initializer)});
        }
        activate_checked_artifacts(engine,module);
        wiki=std::move(session);
    }
    auto& engine=wiki->engine;
    auto& env=NativePairTraceAccess::top_level(engine);
    const auto entry=std::get<std::shared_ptr<Function>>(env.get("wiki").data);
    const std::array path{Value(List{Symbol{"wiki"},List{Symbol{"quote"},arguments.front()}})};
    const auto result=NativePairTraceAccess::invoke_native_multicall(engine,env,path,*entry,arguments);
    return *std::get<Text>(result.data).storage;
}

struct StandardExpressionFrame : laxis::native::Frame {
    std::span<const Value> path;
    std::shared_ptr<Function> callee;
    bool bundled=false;
    Function::Native scoped;
};
unsigned capture_standard_expression(void* opaque,unsigned target,unsigned arity) noexcept {
    auto& frame=*static_cast<StandardExpressionFrame*>(opaque);
    if (frame.failure) return 1;
    auto& root=NativePairTraceAccess::top_level(*frame.runtime);
    try {
        if (target!=1 || arity!=1 || frame.slots.size()<2)
            throw Error("invalid generated Wiki call");
        const auto& name=symbol(car(frame.path.back()));
        const auto bound=root.get(name);
        const auto* function=std::get_if<std::shared_ptr<Function>>(&bound.data);
        if (!function || !*function || (*function)->replacement || (*function)->macro ||
            (*function)->operative || (*function)->symbol_macro || (*function)->generic ||
            (*function)->evaluates_code || (*function)->evaluates_in_closure ||
            (*function)->applies_function || (*function)->calls_function || (*function)->debug_name!=name)
            throw Error(name=="laxis-cond-expand" ? "compiled cond requires its original recursive binding"
                                                   : "compiled Wiki requires its ordinary verified binding");
        if (name=="laxis-cond-expand") {
            if (!verified_untyped_signature(**function,1) || !(*function)->closure ||
                !(*function)->closure->active || (*function)->closure->parent ||
                (*function)->body.size()!=1 || !(*function)->rest_parameter.empty())
                throw Error("compiled cond requires its original recursive binding");
            if ((*function)->closure->get(name)!=bound)
                throw Error("compiled cond requires its original recursive binding");
            const auto* code=(*function)->native.target<VerifiedLexicalControl>();
            if (!(code && code->owner==function->get() && code->plan.recursive_name==name)) {
                if ((*function)->native)
                    throw Error("compiled cond requires its original recursive binding");
                const auto& declaration=native_pair::original_cond_expander();
                const auto fields=list(declaration);
                const auto params=Value(List{Symbol{(*function)->params.front()}});
                if (fields.size()!=4 || fields[1]!=Value(Symbol{name}) || fields[2]!=params ||
                    fields[3]!=(*function)->body.front())
                    throw Error("compiled cond requires its original recursive binding");
                auto plan=native_pair::cond_expander_control_plan(name,params,(*function)->body);
                if (!plan) throw Error("unsupported bundled cond expansion source");
                const auto program=laxis::native::compile_pair_program(declaration);
                frame.scoped=prepare_lexical_control(**function,program,std::move(*plan));
            }
            frame.callee=*function;
            return 0;
        }
        if (name=="g-wiki") {
            if (!(*function)->native.target<native_pair::WikiWindowEntry>() || !(*function)->body.empty())
                throw Error("compiled graphical Wiki requires its ordinary window binding");
            frame.callee=*function;
            return 0;
        }
        frame.bundled=(*function)->native.target<native_pair::WikiTextEntry>() && (*function)->body.empty();
        const auto* verified=(*function)->native.target<VerifiedLexicalControl>();
        if (!frame.bundled && !(verified && verified->owner==function->get() && verified->plan.wiki_loader &&
             (*function)->closure==&root && verified_untyped_signature(**function,1)))
            throw Error("compiled Wiki requires its ordinary verified binding");
        frame.callee=*function;
        return 0;
    } catch (...) {
        auto failure=std::current_exception();
        try {
            std::vector path(frame.path.begin(),frame.path.end());
            path.push_back(car(path.back()));
            NativePairTraceAccess::raise_native_multicall(*frame.runtime,root,path,failure);
        } catch (...) { frame.failure=std::current_exception(); }
        return 1;
    }
}
unsigned run_standard_expression(void* opaque,unsigned target,const unsigned char* slots,unsigned arity) noexcept {
    auto& frame=*static_cast<StandardExpressionFrame*>(opaque);
    if (frame.failure) return 1;
    auto& root=NativePairTraceAccess::top_level(*frame.runtime);
    try {
        if (target!=1 || arity!=1 || !slots || *slots!=0 || !frame.callee)
            throw Error("invalid generated Wiki operands");
        const List arguments{frame.slots[0]};
#ifdef LAXIS_PORT_AOT
        if (frame.callee->debug_name=="g-wiki") {
            const auto* ui=frame.callee->native.target<native_pair::WikiWindowEntry>();
            if (!ui || !ui->open_resolved) throw Error("Graphical Wiki needs a Studio window; use wiki for text");
            Value result;
            if (arguments.front()==Value(std::string{}))
                result=read_one("((text . \"Search for a LAXIS symbol or feature.\"))");
            else {
                const auto lookup=root.get("%wiki-result");
                const auto* fn=std::get_if<std::shared_ptr<Function>>(&lookup.data);
                if (!fn || !*fn || !is_wiki_root_member(**fn,root,17))
                    throw Error("compiled graphical Wiki requires its prepared resolver");
                result=NativePairTraceAccess::invoke_native_multicall(*frame.runtime,root,frame.path,**fn,arguments);
            }
            frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                *frame.runtime,root,frame.path,*frame.callee,ui->open_resolved,List{arguments.front(),std::move(result)});
            return 0;
        }
#endif
        if (frame.scoped) {
            frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                *frame.runtime,root,frame.path,*frame.callee,frame.scoped,arguments);
        } else if (frame.bundled) {
            static const Function::Native action=invoke_bundled_wiki;
            frame.slots[target]=NativePairTraceAccess::invoke_scoped_native_multicall(
                *frame.runtime,root,frame.path,*frame.callee,action,arguments);
        } else frame.slots[target]=NativePairTraceAccess::invoke_native_multicall(
                *frame.runtime,root,frame.path,*frame.callee,arguments);
        return 0;
    } catch (...) { frame.failure=std::current_exception(); return 1; }
}
const AddressTable standard_expression_thunks=[] {
    auto table=multicall_thunks;
    table[static_cast<unsigned>(laxis::native::PairThunk::CaptureVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&capture_standard_expression);
    table[static_cast<unsigned>(laxis::native::PairThunk::InvokeVerifiedArgs)]=
        reinterpret_cast<std::uintptr_t>(&run_standard_expression);
    return table;
}();
Value activate_standard_expression(Runtime& rt,const laxis::native::VerifiedPairArtifact& artifact,
                                      native_pair::StandardExpressionCall call) {
    const auto& program=artifact.program;
    const unsigned size=call.text_predicate ? 3 : 2;
    const auto deps=call.text_predicate ? native_pair::mask(native_pair::Primitive::IsString) : 0u;
    if (program.arity || program.dependencies!=deps || program.slots!=size || program.result_slot!=size-1 ||
        program.owned_predicate || program.owned_captured_call || program.retained_bigint_slots)
        throw Error("invalid generated Wiki expression");
    auto& root=NativePairTraceAccess::top_level(rt);
    const auto source_operand=list(call.expression)[1];
    if (!native_pair::bindings_match(root,deps) ||
        (std::holds_alternative<Pair>(source_operand.data) &&
         NativePairTraceAccess::has_call_transformer(rt,root,source_operand)) ||
        NativePairTraceAccess::has_call_transformer(rt,root,artifact.source) ||
        (call.text_predicate && NativePairTraceAccess::has_call_transformer(rt,root,call.expression)))
        throw Error("compiled Wiki requires ordinary call syntax and canonical predicates");
    std::array<Value,3> slots{std::move(call.operand),Nil{},Nil{}};
    const std::array path{artifact.source,call.expression};
    StandardExpressionFrame frame{{std::span(slots).first(size),{},std::nullopt,&rt},
        std::span(path).first(call.text_predicate ? 2 : 1),{},false,{}};
    const auto mapping=seal(program);
    const auto status=reinterpret_cast<unsigned (*)(StandardExpressionFrame*,const AddressTable*) noexcept>(
        mapping.get())(&frame,&standard_expression_thunks);
    if (frame.failure) std::rethrow_exception(frame.failure);
    if (status) throw Error("bundled Wiki native entry failed");
    return std::move(slots[size-1]);
}
}
Value lisp::load_pair_compiler_artifact(Runtime& rt,const std::string& bytes,std::string_view source_name) {
    require_pair_compiler_context(rt);
    const auto encoded=std::span(reinterpret_cast<const std::uint8_t*>(bytes.data()),bytes.size());
    if (laxis::native::artifact::has_magic(encoded,laxis::native::artifact::expression_magic)) {
        const auto artifact=laxis::native::verify_pair_expression_artifact(encoded,
            source_name.empty() ? std::string_view{"<input>"} : source_name);
        if (checked_native_module_request(artifact.source)) {
            static const auto module_call_thunks=[] {
                auto table=thunks;
                table[static_cast<unsigned>(laxis::native::PairThunk::TailRebind)]=
                    reinterpret_cast<std::uintptr_t>(&laxis_rt_checked_module_call_v1);
                return table;
            }();
            if (artifact.program.slots!=1 || artifact.program.result_slot || artifact.program.dependencies)
                throw Error("invalid saved native module call");
            auto mapping=seal(artifact.program);
            std::array<Value,1> slots{};
            laxis::native::Frame frame{slots,{},{},&rt};
            const auto code=reinterpret_cast<Entry>(mapping.get())(&frame,&module_call_thunks);
            if (frame.failure) std::rethrow_exception(frame.failure);
            if (code) throw Error("saved native module call failed");
            return std::move(slots.front());
        }
        if (artifact.program.saved_phase_entry) {
            static const auto phase_thunks=[] {
                auto table=thunks;
                table[static_cast<unsigned>(laxis::native::PairThunk::TailRebind)]=
                    reinterpret_cast<std::uintptr_t>(&laxis_rt_saved_phase_v1);
                return table;
            }();
            if (artifact.program.slots!=1 || artifact.program.result_slot || artifact.program.dependencies)
                throw Error("invalid saved native phase call");
            auto mapping=seal(artifact.program);
            std::array<Value,1> slots{};
            laxis::native::Frame frame{slots,{},{},&rt};
            const auto code=reinterpret_cast<Entry>(mapping.get())(&frame,&phase_thunks);
            if (frame.failure) std::rethrow_exception(frame.failure);
            if (code) throw Error("saved native phase call failed");
            return std::move(slots.front());
        }
        const auto activate_expression=[&]() -> Value {
            if (auto wiki=native_pair::bundled_wiki_call(artifact.source))
                return activate_standard_expression(rt,artifact,std::move(*wiki));
            if (native_pair::closed_literal_quote_call(artifact.source) &&
                car(artifact.source)==Value(Symbol{"laxis-cond-expand"})) {
                const auto argument=list(list(artifact.source)[1])[1];
                return activate_standard_expression(rt,artifact,{artifact.source,argument,false});
            }
            if (native_pair::bundled_force_expression(artifact.source))
                return activate_bundled_force_expression(rt,artifact);
            auto& root=NativePairTraceAccess::top_level(rt);
            if (!native_pair::bindings_match(root,artifact.program.dependencies) ||
                NativePairTraceAccess::has_call_transformer(rt,root,artifact.source))
                throw Error("compiled expression requires canonical bindings and no active transformer");
            // The analyzed expression already owns its source AST. This private
            // invocation owner is never defined as a named Lisp function.
            Function owner;
            owner.closure=&root;
            owner.body.push_back(artifact.source);
            auto mapper=prepare_checked_native(owner,artifact.program,root);
            owner.native=std::move(mapper);
            link_verified_import(owner,owner.native,root,root);
            check_verified_import_chain(owner,owner,owner.native,root,root);
            return owner.native(rt,root,{});
        };
        // Loading source establishes a new diagnostic expression scope.
        // Establish the same boundary for native code, without evaluating it.
        if (!source_name.empty())
            return NativePairTraceAccess::within_loaded_expression(rt,artifact.source,activate_expression);
        return activate_expression();
    }
    const auto artifacts=laxis::native::verify_pair_file_artifact(encoded);
    return activate_checked_artifacts(rt,artifacts);
}
bool lisp::checked_native_module_path(std::string_view name) {
    constexpr std::string_view prefix="src/lib/";
    return name.starts_with(prefix) && checked_native_load_name(name.substr(prefix.size()));
}
namespace {
bool checked_module_scalar(const Value& value) {
    return std::holds_alternative<std::int64_t>(value.data) || std::holds_alternative<Nil>(value.data) ||
        std::holds_alternative<bool>(value.data) || std::holds_alternative<Text>(value.data) ||
        std::holds_alternative<Unit>(value.data) || std::holds_alternative<double>(value.data);
}
bool checked_module_quote(const List& form) {
    if (form.size()!=2 || form.front()!=Value(Symbol{"quote"})) return false;
    unsigned nodes=0;
    const auto datum=[&](auto& walk,const Value& value,unsigned depth) -> bool {
        if (++nodes>128 || depth>64) return false;
        if (const auto* name=std::get_if<Symbol>(&value.data)) return !name->lexical_context;
        if (const auto* pair=std::get_if<Pair>(&value.data))
            return walk(walk,(*pair)->head,depth+1) && walk(walk,(*pair)->tail,depth+1);
        return checked_module_scalar(value);
    };
    return datum(datum,form[1],0);
}
bool checked_module_function_ref(const Value& value) {
    return value==Value(Symbol{"+"}) || value==Value(Symbol{"-"});
}
bool checked_module_nested_fn(const Value& value) {
    const auto plan=native_pair::literal_named_captured_call_factory(Nil{},value);
    return plan && plan->shape==CapturedCallShape::CurryLiveAdd && plan->capture_count()==0;
}
bool checked_module_nullary_fn(const List& form) {
    if (form.size()!=3 || form.front()!=Value(Symbol{"fn"}) ||
        !std::holds_alternative<Nil>(form[1].data)) return false;
    if (checked_module_scalar(form[2])) return true;
    if (!std::holds_alternative<Pair>(form[2].data) || !is_list(form[2])) return false;
    const auto body=list(form[2]);
    if (checked_module_quote(body)) return true;
    return body.size()==3 && body.front()==Value(Symbol{"cons"}) &&
        std::holds_alternative<std::int64_t>(body[1].data) && std::holds_alternative<Nil>(body[2].data);
}
bool checked_module_unary_fn(const List& form) {
    if (form.size()!=3 || form.front()!=Value(Symbol{"fn"}) ||
        !is_list(form[1]) || !is_list(form[2])) return false;
    const auto args=list(form[1]), body=list(form[2]);
    if (args.size()!=1 || body.size()!=3 ||
        (body[0]!=Value(Symbol{"+"}) && body[0]!=Value(Symbol{">"}) && body[0]!=Value(Symbol{"<"}) &&
         body[0]!=Value(Symbol{"-"}) && body[0]!=Value(Symbol{"*"})) ||
        body[1]!=args[0] ||
        !std::holds_alternative<std::int64_t>(body[2].data)) return false;
    const auto* name=std::get_if<Symbol>(&args.front().data);
    return name && !name->lexical_context && !name->name().empty() && name->name()!="+" && name->name()!=">" && name->name()!="<" &&
        !name->name().starts_with('%') && !name->name().starts_with('&') && !name->name().starts_with(':');
}
// These are ordinary anonymous functions, not a second VM. Their
// inert source is bounded here and goes through the verified ARM64 closure
// compiler before any module code is allowed to call them.
bool checked_module_simple_fn(const List& form) {
    if (form.size()!=3 || form.front()!=Value(Symbol{"fn"}) || !is_list(form[1])) return false;
    const auto parameters=list(form[1]);
    if (parameters.empty() || parameters.size()>2) return false;
    const auto id=[](const Value& value) {
        const auto* name=std::get_if<Symbol>(&value.data);
        return name && !name->lexical_context && !name->name().empty() &&
            !name->name().starts_with('%') && !name->name().starts_with('&') && !name->name().starts_with(':');
    };
    if (!std::all_of(parameters.begin(),parameters.end(),id) ||
        (parameters.size()==2 && parameters[0]==parameters[1])) return false;
    const auto simple_operand=[&](const Value& value) {
        return checked_module_scalar(value) || std::find(parameters.begin(),parameters.end(),value)!=parameters.end() ||
            (std::holds_alternative<Pair>(value.data) && is_list(value) && checked_module_quote(list(value)));
    };
    if (simple_operand(form[2])) return true;
    if (!std::holds_alternative<Pair>(form[2].data) || !is_list(form[2])) return false;
    const auto call=list(form[2]);
    if (call.empty() || !id(call.front())) return false;
    const auto& op=symbol(call.front());
    constexpr std::string_view syntax[]{"let","let-values","fn","do","if","cond","loop","set","quote",
        "quasiquote","syntax-quote","unquote","unquote-splicing","def","defn","defmacro"};
    if (std::find(std::begin(syntax),std::end(syntax),op)!=std::end(syntax)) return false;
    return call.size()>=2 && call.size()<=9 && id(call.front()) &&
        std::find(parameters.begin(),parameters.end(),call.front())==parameters.end() &&
        std::all_of(call.begin()+1,call.end(),simple_operand);
}
unsigned module_expression_nodes(const Value& expr);
bool checked_module_tree(const Value& expr,bool& nested,unsigned& nodes,unsigned depth=0) {
    if (++nodes>64 || depth>8) return false;
    if (checked_module_scalar(expr)) return depth>0;
    if (const auto* id=std::get_if<Symbol>(&expr.data))
        return depth>0 && !id->lexical_context && !id->name().empty() && !id->name().starts_with('%');
    if (!std::holds_alternative<Pair>(expr.data) || !is_list(expr)) return false;
    const auto call=list(expr);
    if (call.empty()) return false;
    if (call.front()==Value(Symbol{"quote"}) || call.front()==Value(Symbol{"fn"})) {
        if (!depth || has_lexical_context(expr)) return false;
        nested=true;
        if (checked_module_quote(call)) return true;
        if (checked_module_nested_fn(expr)) {
            nodes+=4; // inner fn, its expression, and its two operands
            return nodes<=64;
        }
        if (!checked_module_unary_fn(call) && !checked_module_nullary_fn(call) &&
            !checked_module_simple_fn(call)) return false;
        nodes+=module_expression_nodes(call[2]);
        // The body and its evaluated operands carry their own source spans.
        return nodes<=64;
    }
    if (call.size()>9) return false;
    if (std::holds_alternative<Pair>(call.front().data)) {
        nested=true;
        if (!checked_module_tree(call.front(),nested,nodes,depth+1)) return false;
    } else {
        const auto* name=std::get_if<Symbol>(&call.front().data);
        if (!name || name->lexical_context || name->name().empty() || name->name().starts_with('%') ||
            name->name()=="let" || name->name()=="let-values") return false;
        nested|=depth>0;
    }
    return std::all_of(call.begin()+1,call.end(),[&](const auto& value) {
        return checked_module_tree(value,nested,nodes,depth+1);
    });
}
bool checked_module_parallel_driver(const List& parts) {
    if (parts.size()!=4 || parts.front()!=Value(Symbol{"let"}) ||
        !std::holds_alternative<Nil>(parts[1].data) || !is_list(parts[2]) || !is_list(parts[3])) return false;
    const auto setter=list(parts[2]), outer=list(parts[3]);
    if (setter.size()!=2 || setter.front()!=Value(Symbol{"parallel-limit"}) ||
        !std::holds_alternative<std::int64_t>(setter[1].data) || outer.size()!=2 ||
        outer.front()!=Value(Symbol{"length"}) || !is_list(outer[1])) return false;
    const auto mapped=list(outer[1]);
    if (mapped.size()!=3 || mapped.front()!=Value(Symbol{"parallel-map"}) ||
        !is_list(mapped[1]) || !checked_module_unary_fn(list(mapped[1])) || !is_list(mapped[2]))
        return false;
    const auto range=list(mapped[2]);
    return range.size()==2 && range.front()==Value(Symbol{"range"}) &&
        std::holds_alternative<std::int64_t>(range[1].data);
}
struct ModuleValuesPlan {
    Value producer, result;
    List names;
};
std::optional<ModuleValuesPlan> checked_module_values_plan(const Value& expression) {
    if (!std::holds_alternative<Pair>(expression.data) || !is_list(expression)) return {};
    const auto parts=list(expression);
    if (parts.size()!=3 || parts.front()!=Value(Symbol{"let-values"}) || !is_list(parts[1]) || !is_list(parts[2]))
        return {};
    const auto bindings=list(parts[1]), result=list(parts[2]);
    if (bindings.size()!=1 || !is_list(bindings.front()) || result.empty() ||
        result.front()!=Value(Symbol{"list"})) return {};
    const auto binding=list(bindings.front());
    if (binding.size()!=2 || !is_list(binding.front())) return {};
    const auto names=list(binding.front());
    if (names.empty() || names.size()>8 || result.size()>9) return {};
    for (auto item=names.begin();item!=names.end();++item) {
        const auto& value=*item;
        const auto* name=std::get_if<Symbol>(&value.data);
        if (!name || name->lexical_context || name->name()=="list" || name->name().empty() ||
            name->name().starts_with('%') || name->name().starts_with('&') ||
            std::find(names.begin(),item,value)!=item) return {};
    }
    for (auto arg=result.begin()+1;arg!=result.end();++arg)
        if (std::find(names.begin(),names.end(),*arg)==names.end()) return {};
    bool nested=false;
    unsigned nodes=0;
    if (!checked_module_tree(binding[1],nested,nodes)) return {};
    return ModuleValuesPlan{binding[1],parts[2],names};
}
struct ModuleLetPlan {
    Value binding,initializer,branch,test,then_test,otherwise;
};
std::optional<ModuleLetPlan> checked_module_let_plan(const Value& expression) {
    if (!std::holds_alternative<Pair>(expression.data) || !is_list(expression)) return std::nullopt;
    const auto forms=list(expression);
    if (forms.size()!=3 || forms[0]!=Value(Symbol{"let"}) || !is_list(forms[1]) || !is_list(forms[2]))
        return std::nullopt;
    const auto bindings=list(forms[1]);
    if (bindings.size()!=1 || !is_list(bindings[0])) return std::nullopt;
    const auto binding=list(bindings[0]);
    if (binding.size()!=2) return std::nullopt;
    const auto* name=std::get_if<Symbol>(&binding[0].data);
    if (!name || name->lexical_context || name->name().empty() || name->name().starts_with('%')
        || name->name()=="=") return std::nullopt;
    bool nested=false;
    unsigned nodes=0;
    if (!checked_module_tree(binding[1],nested,nodes)) return std::nullopt;
    const auto branch=list(forms[2]);
    if (branch.size()!=4 || branch[0]!=Value(Symbol{"if"}) || !std::holds_alternative<bool>(branch[3].data))
        return std::nullopt;
    const auto test=[&](const Value& expr) {
        if (!is_list(expr)) return false;
        const auto parts=list(expr);
        if (parts.size()!=3 || parts[0]!=Value(Symbol{"="}) || !is_list(parts[1])) return false;
        const auto* number=std::get_if<double>(&parts[2].data);
        const auto call=list(parts[1]);
        if (!number || !std::isfinite(*number) || call.size()!=2 || call[1]!=binding[0]) return false;
        const auto* member=std::get_if<Symbol>(&call[0].data);
        return member && !member->lexical_context && !member->name().empty()
            && !member->name().starts_with('%') && member->name()!="=" && member->name()!="let"
            && member->name()!="if" && call[0]!=binding[0];
    };
    if (!test(branch[1]) || !test(branch[2]) || has_lexical_context(expression)) return std::nullopt;
    return ModuleLetPlan{binding[0],binding[1],forms[2],branch[1],branch[2],branch[3]};
}
unsigned module_expression_nodes(const Value& expr) {
    if (!std::holds_alternative<Pair>(expr.data)) return 1;
    const auto parts=list(expr);
    if (checked_module_quote(parts)) return 1;
    if (checked_module_unary_fn(parts) || checked_module_nullary_fn(parts) || checked_module_simple_fn(parts))
        return 1+module_expression_nodes(parts[2]);
    if (const auto plan=checked_module_values_plan(expr))
        return 1+module_expression_nodes(plan->producer)+module_expression_nodes(plan->result);
    if (parts[0]==Value(Symbol{"let"})) {
        if (checked_module_parallel_driver(parts))
            return 1+module_expression_nodes(parts[2])+module_expression_nodes(parts[3]);
        const auto binding=list(car(parts[1]));
        return 1+module_expression_nodes(binding[1])+module_expression_nodes(parts[2]);
    }
    unsigned size=1;
    for (auto it=parts.begin()+1;it!=parts.end();++it) size+=module_expression_nodes(*it);
    return size;
}
std::optional<std::string_view> checked_module_load_name(const Value& load) {
    if (!std::holds_alternative<Pair>(load.data) || !is_list(load) || has_lexical_context(load)) return {};
    const auto statement=list(load);
    if (statement.size()!=2 || statement[0]!=Value(Symbol{"load"})) return {};
    const auto* filename=std::get_if<Text>(&statement[1].data);
    if (!filename || !checked_native_module_path(*filename->storage)) return {};
    return *filename->storage;
}
List checked_module_loads(const Value& setup) {
    if (checked_module_load_name(setup)) return {setup};
    if (!std::holds_alternative<Pair>(setup.data) || !is_list(setup)) return {};
    auto loads=list(setup);
    if ((loads.size()!=2 && loads.size()!=3) ||
        checked_module_load_name(loads[0])!="src/lib/sequence.lxs") return {};
    if (loads.size()==2 && checked_module_load_name(loads[1])=="src/lib/linalg.lxs") return loads;
    if (checked_module_load_name(loads[1])!="src/lib/meta.lxs") return {};
    if (loads.size()==3 && checked_module_load_name(loads[2])!="src/lib/optimizer.lxs" &&
        checked_module_load_name(loads[2])!="src/lib/control.lxs") return {};
    return loads;
}
bool checked_module_pair(const Value& setup,const Value& entry,bool& nested,unsigned& nodes) {
    const auto loads=checked_module_loads(setup);
    if (loads.empty()) return false;
    if (checked_module_tree(entry,nested,nodes)) return true;
    const bool driver=loads.size()==1 && checked_module_load_name(loads.front())=="src/lib/sequence.lxs" && is_list(entry) &&
        checked_module_parallel_driver(list(entry));
    if (!driver && !checked_module_let_plan(entry) && !checked_module_values_plan(entry)) return false;
    nested=true;
    nodes=module_expression_nodes(entry);
    return nodes<=64;
}
List origin_span(const SourceOrigin& o) {
    return {std::int64_t(o.line),std::int64_t(o.column),std::int64_t(o.end_line),std::int64_t(o.end_column)};
}
bool valid_span(const List& span) {
    if (span.size()!=4) return false;
    for (const auto& field:span) {
        const auto* n=std::get_if<std::int64_t>(&field.data);
        if (!n || *n<1 || *n>1024*1024) return false;
    }
    const auto n=[&](unsigned i){return std::get<std::int64_t>(span[i].data);};
    return n(2)>n(0) || (n(2)==n(0) && n(3)>=n(1));
}
bool collect_module_spans(const Value& expr,const std::string& original,List& spans) {
    const auto& origin=expr.origin;
    if (!origin || origin->previous || origin->definition || !origin->transformer.empty()
        || origin->source!=original) return false;
    spans.emplace_back(origin_span(*origin));
    if (!std::holds_alternative<Pair>(expr.data)) return true;
    const auto call=list(expr);
    if (checked_module_quote(call)) return true;
    if (checked_module_nested_fn(expr)) {
        const auto inner=list(call[2]);
        const auto& location=call[2].origin;
        if (!location || location->previous || location->definition ||
            !location->transformer.empty() || location->source!=original) return false;
        spans.emplace_back(origin_span(*location));
        return collect_module_spans(inner[2],original,spans);
    }
    if (checked_module_unary_fn(call) || checked_module_nullary_fn(call) || checked_module_simple_fn(call))
        return collect_module_spans(call[2],original,spans);
    if (const auto plan=checked_module_values_plan(expr))
        return collect_module_spans(plan->producer,original,spans) &&
            collect_module_spans(plan->result,original,spans);
    if (call[0]==Value(Symbol{"let"})) {
        if (checked_module_parallel_driver(call))
            return collect_module_spans(call[2],original,spans) && collect_module_spans(call[3],original,spans);
        const auto binding=list(car(call[1]));
        return collect_module_spans(binding[1],original,spans) && collect_module_spans(call[2],original,spans);
    }
    if (std::holds_alternative<Pair>(call.front().data) &&
        !collect_module_spans(call.front(),original,spans)) return false;
    return std::all_of(call.begin()+1,call.end(),[&](const auto& operand) {
        return collect_module_spans(operand,original,spans);
    });
}
// Expanded arithmetic is inert data in the request. Reattach its
// phase-origin records without executing a transformer while loading code.
// Intern repeated paths and ancestry. A generated declaration can contain
// many references to the same macro origin; keep the existing request bound.
class PhaseOriginTable {
    List names_, origins_, nodes_;
    std::map<std::string,std::int64_t> names_by_value_;
    std::map<const SourceOrigin*,std::int64_t> ids_;
    std::int64_t name(const std::string& value) {
        auto [it,inserted]=names_by_value_.try_emplace(value,names_.size());
        if (inserted) names_.emplace_back(value);
        return it->second;
    }
    std::int64_t origin(const std::shared_ptr<const SourceOrigin>& value,unsigned depth=0) {
        if (!value) return 0;
        if (depth>=24 || origins_.size()>=512) throw Error("compiled phase origin table limit");
        if (const auto match=ids_.find(value.get());match!=ids_.end()) return match->second;
        const auto previous=origin(value->previous,depth+1);
        const auto definition=origin(value->definition,depth+1);
        const auto id=static_cast<std::int64_t>(origins_.size()+1);
        origins_.emplace_back(List{name(value->source),std::int64_t(value->line),
            std::int64_t(value->column),std::int64_t(value->end_line),std::int64_t(value->end_column),
            name(value->transformer),previous,definition});
        ids_.emplace(value.get(),id);
        return id;
    }
    void visit(const Value& value,unsigned depth=0) {
        if (depth>128 || nodes_.size()>=512) throw Error("compiled phase node table limit");
        nodes_.emplace_back(origin(value.origin));
        if (const auto* pair=std::get_if<Pair>(&value.data)) {
            visit((*pair)->head,depth+1);
            visit((*pair)->tail,depth+1);
        }
    }
public:
    Value pack(const Value& value) {
        visit(value);
        return List{std::move(names_),std::move(origins_),std::move(nodes_)};
    }
};
Value restore_phase_table(const Value& value,const Value& encoded) {
    if (!is_list(encoded)) throw Error("invalid compiled phase table");
    const auto fields=list(encoded);
    if (fields.size()!=3 || !std::all_of(fields.begin(),fields.end(),is_list))
        throw Error("invalid compiled phase table");
    const auto names=list(fields[0]), origins=list(fields[1]), nodes=list(fields[2]);
    if (names.size()>512 || origins.size()>512 || nodes.size()>512)
        throw Error("compiled phase table limit");
    const auto index=[](const Value& item,std::size_t limit) {
        const auto* id=std::get_if<std::int64_t>(&item.data);
        if (!id || *id<0 || static_cast<std::uint64_t>(*id)>=limit)
            throw Error("invalid compiled phase table index");
        return static_cast<std::size_t>(*id);
    };
    const auto name=[&](const Value& item,std::size_t limit) {
        const auto* text=std::get_if<Text>(&names[index(item,names.size())].data);
        if (!text || text->storage->size()>limit || text->storage->find('\0')!=std::string::npos)
            throw Error("invalid compiled phase table name");
        return *text->storage;
    };
    std::vector<std::shared_ptr<const SourceOrigin>> decoded(1);
    std::vector<unsigned> depth(1);
    for (const auto& entry:origins) {
        if (!is_list(entry)) throw Error("invalid compiled phase span");
        const auto f=list(entry);
        if (f.size()!=8 || !valid_span(List(f.begin()+1,f.begin()+5)))
            throw Error("invalid compiled phase span");
        const auto prev=index(f[6],decoded.size()), def=index(f[7],decoded.size());
        const auto height=1+std::max(depth[prev],depth[def]);
        if (height>24) throw Error("compiled phase ancestry too deep");
        const auto n=[&](unsigned i){return static_cast<unsigned>(std::get<std::int64_t>(f[i].data));};
        auto source=name(f[0],512);
        if (source.empty()) throw Error("invalid compiled phase source name");
        decoded.push_back(std::make_shared<SourceOrigin>(SourceOrigin{std::move(source),n(1),n(2),n(3),n(4),
            name(f[5],256),decoded[prev],decoded[def]}));
        depth.push_back(height);
    }
    std::size_t next=0;
    const auto attach=[&](auto& walk,const Value& node,unsigned nesting) -> Value {
        if (nesting>128 || next>=nodes.size()) throw Error("invalid compiled phase node map");
        auto origin=decoded[index(nodes[next++],decoded.size())];
        Value result=node;
        if (const auto* pair=std::get_if<Pair>(&node.data)) {
            auto left=walk(walk,(*pair)->head,nesting+1);
            auto right=walk(walk,(*pair)->tail,nesting+1);
            result=cons(left,right);
        }
        result.origin=std::move(origin);
        return result;
    };
    auto result=attach(attach,value,0);
    if (next!=nodes.size()) throw Error("extra compiled phase node map");
    return result;
}
std::optional<Value> checked_module_phase_body(const Value& entry) {
    if (!std::holds_alternative<Pair>(entry.data) || !is_list(entry)) return {};
    const auto form=list(entry);
    if (form.size()!=3 || form[0]!=Value(Symbol{"native-phase-body-ir-v1"}) ||
        !checked_native_load_calls(form[1])) return {};
    try { return restore_phase_table(form[1],form[2]); }
    catch (const Error&) { return {}; }
}
// An ordinary expression can use existing machine-code lowering after the
// checked dependency graph has been activated. The origin map lets the loader
// rebuild the same verified expression without interpreting the saved syntax.
bool can_compile_module_terminal(const Value& body) {
    try {
        const auto program=laxis::native::compile_pair_program(checked_expression_definition(body));
        return program.arity==0 && !program.words.empty() && program.words.size()<=laxis::native::artifact::word_limit;
    } catch (const Error&) { return false; }
}
bool checked_ui_module(const List& loads) {
    return loads.size()==1 && checked_module_load_name(loads.front())=="src/lib/ui.lxs";
}
bool checked_lazy_module(const List& loads) {
    return loads.size()==1 && checked_module_load_name(loads.front())=="src/lib/lazy.lxs";
}
bool checked_lazy_terminal(const Value& source) {
    unsigned nodes=0;
    bool saw_delay=false;
    const auto visit=[&](auto&& self,const Value& value,unsigned depth)->bool {
        if (depth>=30 || ++nodes>200) return false;
        if (!std::holds_alternative<Pair>(value.data)) return !has_lexical_context(value);
        if (!is_list(value)) return false;
        const auto form=list(value);
        if (checked_module_quote(form)) return true;
        const auto* name=std::get_if<Symbol>(&form.front().data);
        if (!name || name->lexical_context) return false;
        if (name->name()=="delay" || name->name()=="delay-force") {
            if (form.size()!=2) return false;
            saw_delay=true;
        }
        return std::all_of(form.begin()+1,form.end(),[&](const auto& operand) {
            return self(self,operand,depth+1);
        });
    };
    return visit(visit,source,0) && saw_delay;
}
Value expand_checked_lazy_terminal(Runtime& rt,Environment& root,const Value& source) {
    const auto expand=[&](auto&& self,const Value& expression,unsigned depth)->Value {
        if (depth>=30) throw Error("compiled lazy expansion nesting limit");
        if (!std::holds_alternative<Pair>(expression.data)) return expression;
        auto parts=list(expression);
        if (checked_module_quote(parts)) return expression;
        const auto name=symbol(parts.front());
        if (name=="delay" || name=="delay-force") {
            const auto binding=root.get(name);
            const auto* transform=std::get_if<std::shared_ptr<Function>>(&binding.data);
            if (!transform || !*transform || !(*transform)->macro || (*transform)->native ||
                (*transform)->replacement || (*transform)->closure!=&root ||
                (*transform)->params.size()!=1 || (*transform)->body.size()!=1)
                throw Error("compiled lazy source requires its original "+name+" transformer");
            const auto& parameter=(*transform)->params.front();
            const auto constructor=name=="delay" ? "make-promise" : "%make-forward-promise";
            const Value expected=List{Symbol{"hygienic-quote"},List{Symbol{constructor},
                List{Symbol{"fn"},Nil{},List{Symbol{"unquote"},Symbol{parameter}}}}};
            if ((*transform)->body.front()!=expected)
                throw Error("compiled lazy source requires its original "+name+" template");
            const auto expanded=NativePairTraceAccess::macroexpand_once(rt,root,expression);
            parts=list(expanded);
            if (parts.size()!=2 || !std::holds_alternative<Symbol>(parts.front().data) ||
                !is_list(parts[1])) throw Error("invalid native Promise expansion");
            const auto& introduced=std::get<Symbol>(parts.front().data);
            auto lambda=list(parts[1]);
            if (introduced.name()!=constructor || introduced.lexical_context!=*transform ||
                lambda.size()!=3 || lambda[0]!=Value(Symbol{"fn"}) || lambda[1]!=Value(Nil{}))
                throw Error("invalid native hygienic Promise expansion");
            // Only project this one introduced identifier. Its lexical
            // namespace is the verified live root above, and the emitter
            // captures the canonical constructor before the thunk operand.
            auto operator_source=parts.front().origin;
            parts.front()=Symbol{constructor};
            parts.front().origin=std::move(operator_source);
            lambda[2]=self(self,lambda[2],depth+1);
            const auto lambda_origin=parts[1].origin;
            parts[1]=std::move(lambda);
            parts[1].origin=lambda_origin;
            Value result=std::move(parts);
            result.origin=expanded.origin;
            return result;
        }
        for (auto item=parts.begin()+1;item!=parts.end();++item)
            *item=self(self,*item,depth+1);
        Value result=std::move(parts);
        result.origin=expression.origin;
        return result;
    };
    return expand(expand,source,0);
}
std::optional<Value> checked_module_native_terminal(const Value& entry,bool lazy=false) {
    if (!std::holds_alternative<Pair>(entry.data) || !is_list(entry)) return {};
    const auto form=list(entry);
    if (form.size()!=3 || form[0]!=Value(Symbol{"native-checked-terminal-ir-v1"}) ||
        !std::holds_alternative<Pair>(form[1].data) || !is_list(form[1]) ||
        has_lexical_context(form[1])) return {};
    try {
        auto body=restore_phase_table(form[1],form[2]);
        if (!(lazy && checked_lazy_terminal(body)) && !can_compile_module_terminal(body)) return {};
        return body;
    } catch (const Error&) { return {}; }
}
std::optional<Value> encode_module_terminal_request(const List& forms,const Value& body) {
    if (forms.size()<2 || forms.size()>4) return {};
    Value setup=forms.size()==2 ? forms[0] : Value(List(forms.begin(),forms.end()-1));
    const auto loads=checked_module_loads(setup);
    if (loads.empty() || (loads.size()==1 && !checked_lazy_module(loads) && !checked_ui_module(loads) &&
                         checked_module_load_name(loads.front())!="src/lib/editor.lxs"))
        return {};
    const auto& origin=forms.back().origin;
    if (!origin || origin->previous || origin->definition || !origin->transformer.empty()) return {};
    try {
        Value terminal=List{Symbol{"native-checked-terminal-ir-v1"},body,PhaseOriginTable{}.pack(body)};
        Value request=List{Symbol{"native-checked-module-call-ir-v1"},std::move(setup),std::move(terminal),
            origin->source,std::int64_t(origin->line),std::int64_t(origin->column),
            std::int64_t(origin->end_line),std::int64_t(origin->end_column)};
        if (checked_native_module_request(request)) return request;
    } catch (const Error&) {}
    return {};
}
std::optional<Value> prepare_module_terminal_request(const List& forms) {
    if (forms.size()<2 || forms.size()>4) return {};
    return encode_module_terminal_request(forms,forms.back());
}
struct CheckedDeclarationActions {
    List actions;
    Value call;
};

std::optional<CheckedDeclarationActions> checked_module_declaration_actions(const Value& entry) {
    if (!std::holds_alternative<Pair>(entry.data) || !is_list(entry)) return {};
    const auto form=list(entry);
    if (form.size()!=3 || form[0]!=Value(Symbol{"native-checked-declaration-actions-ir-v1"}) ||
        !is_list(form[1]) || has_lexical_context(form[1])) return {};
    const auto producer=[](const Value& expr,bool mapped) {
        if (!std::holds_alternative<Pair>(expr.data) || !is_list(expr)) return false;
        const auto call=list(expr);
        if (call.empty()) return false;
        const auto* name=std::get_if<Symbol>(&call.front().data);
        if (!name || name->lexical_context) return false;
        const auto& id=name->name();
        const auto arguments=call.size()-1;
        if (mapped ? (id!="meta-schema-accessors" || arguments!=2) :
            (((id!="meta-derive-accessors" && id!="meta-derive-equality") || arguments!=1) &&
             ((id!="meta-schema-class" && id!="meta-apply-derive") || arguments!=2))) return false;
        bool nested=false;
        unsigned nodes=0;
        return checked_module_tree(expr,nested,nodes);
    };
    try {
        auto body=list(restore_phase_table(form[1],form[2]));
        if (body.size()<2 || body.size()>5) return {};
        bool generated=false;
        for (auto it=body.begin();it!=body.end()-1;++it) {
            if (!std::holds_alternative<Pair>(it->data) || !is_list(*it)) return {};
            const auto parts=list(*it);
            if (parts.size()==2 && parts[0]==Value(Symbol{"eval"}) && producer(parts[1],false)) generated=true;
            else if (parts.size()==3 && parts[0]==Value(Symbol{"map"}) &&
                     parts[1]==Value(Symbol{"eval"}) && producer(parts[2],true)) generated=true;
            else if (parts.empty() || parts[0]!=Value(Symbol{"defclass"}) ||
                     !laxis::native::artifact::module_initializer(*it)) return {};
        }
        bool nested=false;
        unsigned nodes=0;
        if (!generated || !checked_module_tree(body.back(),nested,nodes)) return {};
        auto call=std::move(body.back());
        body.pop_back();
        return CheckedDeclarationActions{std::move(body),std::move(call)};
    } catch (const Error&) { return {}; }
}

std::optional<Value> prepare_module_declaration_actions(const List& forms) {
    if (forms.size()<4 || forms.size()>7 ||
        checked_module_load_name(forms[0])!="src/lib/sequence.lxs" ||
        checked_module_load_name(forms[1])!="src/lib/meta.lxs") return {};
    const auto& origin=forms.back().origin;
    if (!origin || origin->previous || origin->definition || !origin->transformer.empty()) return {};
    try {
        const Value body=List(forms.begin()+2,forms.end());
        const Value action=List{Symbol{"native-checked-declaration-actions-ir-v1"},body,PhaseOriginTable{}.pack(body)};
        if (checked_module_declaration_actions(action))
            return Value(List{Symbol{"native-checked-module-call-ir-v1"},List{forms[0],forms[1]},action,
                origin->source,std::int64_t(origin->line),std::int64_t(origin->column),
                std::int64_t(origin->end_line),std::int64_t(origin->end_column)});
    } catch (const Error&) {}
    return {};
}

struct CheckedPhaseDeclaration {
    std::vector<laxis::native::artifact::ModuleItem> definitions;
    Value call;
    bool native_terminal=false;
};
std::optional<CheckedPhaseDeclaration> checked_module_phase_declaration(const Value& entry,bool standalone=false) {
    if (!std::holds_alternative<Pair>(entry.data) || !is_list(entry)) return {};
    const auto form=list(entry);
    if (form.size()!=5 || form[0]!=Value(Symbol{"native-phase-declaration-ir-v1"}) ||
        !is_list(form[1]) || !is_list(form[2]) || !is_list(form[4])) return {};
    bool nested=false;
    unsigned nodes=0;
    const auto* binding=std::get_if<Symbol>(&form[3].data);
    const bool constant_read=binding && !binding->lexical_context && !binding->name().empty() &&
        !binding->name().starts_with('%');
    if (has_lexical_context(form[1]) || has_lexical_context(form[3])) return {};
    try {
        const auto bodies=list(restore_phase_table(form[1],form[2]));
        if (bodies.empty() || bodies.size()>8) return {};
        CheckedPhaseDeclaration result{{},restore_phase_table(form[3],form[4])};
        if (!constant_read && (standalone || native_pair::closed_local_call_form(result.call) ||
                               !checked_module_tree(result.call,nested,nodes))) {
            if (!can_compile_module_terminal(result.call)) return {};
            result.native_terminal=true;
        }
        for (const auto& body:bodies) {
            if (!std::holds_alternative<Pair>(body.data) || !is_list(body)) return {};
            auto initializer=laxis::native::artifact::module_initializer(body);
            if (initializer) {
                const auto op=list(body).front();
                if (!initializer->native_value_factory && !initializer->literal_binding &&
                    !(standalone && (initializer->generic_arity || initializer->method)) &&
                    op!=Value(Symbol{"defclass"}) && !(op==Value(Symbol{"defmacro"}) &&
                    initializer->template_macro && !initializer->native_transformer &&
                    (initializer->phase_helpers.empty() ||
                     initializer->phase_helpers==std::vector<std::pair<std::string,unsigned>>{{"meta-syntax-choose",2}})))
                    return {};
            } else laxis::native::artifact::require_named(body);
            result.definitions.push_back({body,std::move(initializer)});
        }
        // The syntax matcher has already run. A residual arithmetic form
        // belongs to the ordinary machine-code backend, not module imports.
        if (checked_native_load_calls(result.call) && can_compile_module_terminal(result.call))
            result.native_terminal=true;
        if (constant_read && std::none_of(result.definitions.begin(),result.definitions.end(),[&](const auto& member){
            return member.initializer && member.initializer->binding==binding->name() && member.initializer->literal_binding;
        })) return {};
        return result;
    } catch (const Error&) { return {}; }
}
std::optional<Value> prepare_standalone_declarations(const Value& source) {
    if (!is_list(source) || has_lexical_context(source)) return {};
    const auto forms=list(source);
    if (forms.size()<3 || forms.size()>16 || forms[0]!=Value(Symbol{"do"})) return {};
    List declarations;
    auto next=forms.begin()+1;
    for (;next!=forms.end()-1;++next) {
        if (!std::holds_alternative<Pair>(next->data) || !is_list(*next)) break;
        const auto parts=list(*next);
        const auto op=parts.front();
        if (op==Value(Symbol{"defn"})) {
            try { laxis::native::artifact::require_named(*next); } catch (const Error&) { return {}; }
        } else {
            const auto descriptor=laxis::native::artifact::module_initializer(*next);
            if (!descriptor || (!descriptor->generic_arity && !descriptor->method && !descriptor->literal_binding &&
                                op!=Value(Symbol{"defclass"})))
                break;
        }
        declarations.push_back(*next);
    }
    if (declarations.empty()) return {};
    const auto& origin=source.origin;
    if (!origin || origin->previous || origin->definition || !origin->transformer.empty()) return {};
    List expressions(next,forms.end());
    Value terminal;
    if (expressions.size()==1) terminal=expressions.front();
    else {
        expressions.insert(expressions.begin(),forms.front());
        terminal=std::move(expressions);
        terminal.origin=origin;
    }
    const Value definitions=std::move(declarations);
    const auto request=List{Symbol{"native-phase-declaration-ir-v1"},definitions,
        PhaseOriginTable{}.pack(definitions),terminal,PhaseOriginTable{}.pack(terminal)};
    if (!checked_module_phase_declaration(request,true)) return {};
    return Value(List{Symbol{"native-checked-module-call-ir-v1"},Nil{},request,
        origin->source,std::int64_t(origin->line),std::int64_t(origin->column),
        std::int64_t(origin->end_line),std::int64_t(origin->end_column)});
}
std::optional<Value> prepare_ui_phase_request(const Runtime& current,const List& forms) {
    if (forms.size()!=3 || !checked_ui_module(checked_module_loads(forms.front())) ||
        !std::holds_alternative<Pair>(forms[1].data) || !is_list(forms[1]) ||
        car(forms[1])!=Value(Symbol{"define-container"})) return {};
    const auto& origin=forms.back().origin;
    if (!origin || origin->previous || origin->definition || !origin->transformer.empty()) return {};
    const auto& host=checked_source_host(NativePairTraceAccess::top_level(current));
    const auto source=host.resolve_source("src/lib/ui.lxs");
    Reader reader(std::string_view(source.bytes),source.origin);
    while (auto entry=reader.next()) {
        if (!laxis::native::artifact::ui_container_template(*entry)) continue;
        auto definition=laxis::native::artifact::project_ui_container(forms[1],*entry);
        const Value definitions=List{std::move(definition)};
        const auto terminal=List{Symbol{"native-phase-declaration-ir-v1"},definitions,
            PhaseOriginTable{}.pack(definitions),forms[2],PhaseOriginTable{}.pack(forms[2])};
        if (!checked_module_phase_declaration(terminal)) return {};
        return Value(List{Symbol{"native-checked-module-call-ir-v1"},forms.front(),terminal,
            origin->source,std::int64_t(origin->line),std::int64_t(origin->column),
            std::int64_t(origin->end_line),std::int64_t(origin->end_column)});
    }
    return {};
}
bool pure_local_macro(const Value& binding) {
    if (!is_list(binding)) return false;
    const auto fields=list(binding);
    if (fields.size()!=3 || !std::holds_alternative<Symbol>(fields[0].data) ||
        !is_list(fields[1])) return false;
    const auto parameters=list(fields[1]);
    if (parameters.size()>8 || !std::all_of(parameters.begin(),parameters.end(),[](const auto& item) {
        const auto* id=std::get_if<Symbol>(&item.data);
        return id && !id->lexical_context && !id->name().empty() && !id->name().starts_with("&");
    })) return false;
    const auto data=[&](auto& walk,const Value& expr,unsigned depth) -> bool {
        if (depth>12) return false;
        if (std::find(parameters.begin(),parameters.end(),expr)!=parameters.end() ||
            std::holds_alternative<std::int64_t>(expr.data) || std::holds_alternative<Nil>(expr.data)) return true;
        if (!std::holds_alternative<Pair>(expr.data) || !is_list(expr)) return false;
        const auto call=list(expr);
        if (checked_module_quote(call)) return true;
        if (call.empty() || (call[0]!=Value(Symbol{"list"}) && call[0]!=Value(Symbol{"cons"})) || call.size()>9)
            return false;
        return std::all_of(call.begin()+1,call.end(),[&](const auto& arg){return walk(walk,arg,depth+1);});
    };
    return data(data,fields[2],0);
}
bool install_module_phase_helpers(Runtime& phase,const List& pattern_helpers,std::string_view entry) {
    // Establish the expansion-only closure of the existing matcher.
    // Defining these functions does not run their bodies or any library initializer.
    std::unordered_map<std::string,const Value*> available;
    for (const auto& form:pattern_helpers)
        if (!available.emplace(symbol(list(form)[1]),&form).second) return false;
    if (!available.contains(std::string(entry))) return false;
    std::set<std::string> selected;
    const auto collect=[&](auto& walk,const Value& value,unsigned depth) -> void {
        if (depth>=128) throw Error("module phase helper nesting limit");
        if (const auto* id=std::get_if<Symbol>(&value.data)) {
            if (auto match=available.find(id->name());match!=available.end() && selected.insert(id->name()).second) {
                const auto form=list(*match->second);
                for (auto term=form.begin()+3;term!=form.end();++term) walk(walk,*term,0);
            }
        } else if (std::holds_alternative<Pair>(value.data)) {
            if (car(value)==Value(Symbol{"quote"})) return;
            walk(walk,car(value),depth+1);
            walk(walk,cdr(value),depth+1);
        }
    };
    collect(collect,Value(Symbol{std::string(entry)}),0);
    for (const auto& definition:pattern_helpers)
        if (selected.contains(symbol(list(definition)[1]))) phase.eval(definition);
    return true;
}
std::optional<Value> prepare_control_phase_request(const Runtime& current,const List& forms) {
    if (forms.size()!=4 || checked_module_load_name(forms[0])!="src/lib/sequence.lxs" ||
        checked_module_load_name(forms[1])!="src/lib/meta.lxs" ||
        checked_module_load_name(forms[2])!="src/lib/control.lxs") return {};
    const auto& original=forms.back();
    if (!std::holds_alternative<Pair>(original.data) || !is_list(original) || !original.origin) return {};
    const auto head=car(original);
    if (head!=Value(Symbol{"with-control"}) && head!=Value(Symbol{"with-effect-handlers"})) return {};
    const auto& host=checked_source_host(NativePairTraceAccess::top_level(current));
    List definitions;
    std::optional<Value> syntax;
    for (auto it=forms.begin();it!=forms.end()-1;++it) {
        const auto library=host.resolve_source(std::string(*checked_module_load_name(*it)));
        Reader reader(library.bytes,library.origin);
        while (auto form=reader.next()) {
            if (!std::holds_alternative<Pair>(form->data) || !is_list(*form)) continue;
            const auto body=list(*form);
            if (body.size()>=4 && body[0]==Value(Symbol{"defn"}) &&
                std::holds_alternative<Symbol>(body[1].data)) definitions.push_back(*form);
            else if (body.size()==4 && body[0]==Value(Symbol{"defmacro"}) && body[1]==head) {
                if (syntax || checked_module_load_name(*it)!="src/lib/control.lxs") return {};
                const auto allowed=laxis::native::artifact::template_transformer(body);
                if (!allowed || allowed->phase_helpers!=std::vector<std::pair<std::string,unsigned>>{{"control-sequence",3}})
                    return {};
                syntax=std::move(*form);
            }
        }
    }
    if (!syntax) return {};
    std::istringstream input;
    std::ostringstream diagnostics;
    Runtime phase(input,diagnostics);
    phase.restrict_expansion();
    if (!install_module_phase_helpers(phase,definitions,"control-sequence")) return {};
    phase.eval(*syntax);
    return encode_module_terminal_request(forms,phase.expand(original,true));
}

std::optional<Value> prepare_module_phase_request(const Runtime& current,const List& forms) {
    if (forms.size()<3 || forms.size()>7 || checked_module_load_name(forms[0])!="src/lib/sequence.lxs" ||
        checked_module_load_name(forms[1])!="src/lib/meta.lxs") return {};
    const bool declaration=forms.size()>=4;
    const auto& original=forms[2];
    if (!std::holds_alternative<Pair>(original.data) || !is_list(original) || !original.origin) return {};
    const auto raw=list(original);
    const bool local=raw.front()==Value(Symbol{"let-macro"});
    const auto lexical_code=[](const Value& expr) {
        if (!is_list(expr)) return false;
        const auto form=list(expr);
        if (form.size()!=3 || form.front()!=Value(Symbol{"let"}) || !is_list(form[1]) ||
            !std::holds_alternative<Pair>(form.back().data) || !is_list(form.back())) return false;
        const auto call=list(form.back());
        return call.size()==2 && call.front()==Value(Symbol{"code"});
    };
    const bool quoted_code=!declaration && lexical_code(original);
    const bool contract=!declaration && raw.size()==5 && raw.front()==Value(Symbol{"with-contract"});
    const auto with_resource=[](auto& self,const Value& expr,unsigned depth) -> bool {
        if (depth>=16 || !std::holds_alternative<Pair>(expr.data) || !is_list(expr)) return false;
        const auto call=list(expr);
        if (call.empty() || call.front()==Value(Symbol{"quote"}) ||
            call.front()==Value(Symbol{"quasiquote"})) return false;
        if (call.size()>=3 && call.front()==Value(Symbol{"with-resource"})) return true;
        return std::any_of(call.begin(),call.end(),[&](const auto& child){return self(self,child,depth+1);});
    };
    const bool resource=!declaration && with_resource(with_resource,original,0);
    const auto set_slot_place=[](auto& self,const Value& expr,unsigned depth) -> bool {
        if (depth>=16 || !std::holds_alternative<Pair>(expr.data) || !is_list(expr)) return false;
        const auto call=list(expr);
        if (call.empty() || call.front()==Value(Symbol{"quote"}) ||
            call.front()==Value(Symbol{"quasiquote"})) return false;
        if (call.size()==3 && call.front()==Value(Symbol{"set"}) &&
            std::holds_alternative<Pair>(call[1].data) && is_list(call[1])) {
            const auto place=list(call[1]);
            if (place.size()==3 && place.front()==Value(Symbol{"slot"})) return true;
        }
        return std::any_of(call.begin(),call.end(),[&](const auto& child){return self(self,child,depth+1);});
    };
    const bool lexical_slot=declaration && set_slot_place(set_slot_place,forms.back(),0);
    std::set<std::string> requested, dependencies;
    bool library_accessors=false;
    bool pattern_syntax=false;
    if (declaration) {
        bool nested=false;
        unsigned nodes=0;
        const bool constant_read=raw.size()==3 && raw[0]==Value(Symbol{"defstatic"}) &&
            std::holds_alternative<Symbol>(forms.back().data) && forms.back()==raw[1] &&
            checked_native_load_calls(raw[2]).has_value();
        if (!(constant_read || lexical_slot || checked_module_tree(forms.back(),nested,nodes) ||
                               can_compile_module_terminal(forms.back())) || !forms.back().origin) return {};
        for (auto it=forms.begin()+2;it!=forms.end()-1;++it) {
            if (!std::holds_alternative<Pair>(it->data) || !is_list(*it)) return {};
            const auto part=list(*it);
            if (part.size()<3 || !std::holds_alternative<Symbol>(part[0].data)) return {};
            const auto& macro=symbol(part[0]);
            if (macro=="defcoroutine") {
                dependencies.insert({"meta-headed?","meta-control-marker?","meta-coroutine-plain",
                    "meta-coroutine-expression","meta-coroutine-sequence"});
            } else if (macro=="defspecialization") {
                dependencies.insert({"meta-specialize","meta-headed?","meta-partial",
                    "meta-assoc","meta-get","meta-integer-op?"});
            } else if (macro=="defclass") {
                if (!laxis::native::artifact::module_initializer(*it)) return {};
                continue;
            } else if (macro=="defmacro") {
                if (part.size()!=4 || !std::holds_alternative<Nil>(part[2].data) ||
                    !checked_module_quote(is_list(part[3]) ? list(part[3]) : List{}) ||
                    !laxis::native::artifact::template_transformer(part)) return {};
                continue;
            } else if (macro=="defsyntax") {
                if (!std::holds_alternative<Symbol>(part[1].data) ||
                    !laxis::native::artifact::syntax_rules_data(Value(List(part.begin()+2,part.end())))) return {};
                pattern_syntax=true;
            } else if (macro=="defstatic") {
                if (part.size()!=3 || !checked_native_load_calls(part[2])) return {};
            } else if (macro=="defschema") {
                dependencies.insert({"meta-schema-class","meta-schema-accessors"});
            } else if (macro=="with-attributes") dependencies.insert("meta-apply-attribute");
            else if (macro=="with-derivations") {
                dependencies.insert("meta-apply-derive");
                if (part.size()==3 && part[1]==Value(List{Symbol{"accessors"}}) &&
                    std::holds_alternative<Pair>(part[2].data) && is_list(part[2]) &&
                    car(part[2])==Value(Symbol{"defclass"}) && laxis::native::artifact::module_initializer(part[2])) {
                    library_accessors=true;
                    requested.insert("defderive");
                    dependencies.insert({"meta-headed?","meta-schema-accessors"});
                }
            }
            else if (macro=="defelaborator") requested.insert("defcompiler-pass");
            else if (macro!="deftyped-macro" && macro!="defgenerated" && macro!="defnative-pass" &&
                macro!="defcompiler-pass" && macro!="deflanguage" && macro!="defaspect" &&
                macro!="defattribute" && macro!="defderive" && macro!="defrewrite") return {};
            requested.insert(macro);
        }
    } else {
        requested.insert(local ? "let-macro" : quoted_code ? "code" : contract ? "with-contract" :
                         resource ? "with-resource" : "compile-if");
        if (quoted_code || contract || resource) {
            if (has_lexical_context(original)) return {};
        } else if (local) {
            if (raw.size()!=3 || !is_list(raw[1])) return {};
            const auto bindings=list(raw[1]);
            if (bindings.size()>8 || !std::all_of(bindings.begin(),bindings.end(),pure_local_macro)) return {};
        } else if (raw.size()!=4 || raw.front()!=Value(Symbol{"compile-if"}) ||
            !(std::holds_alternative<bool>(raw[1].data) || std::holds_alternative<Nil>(raw[1].data) ||
              std::holds_alternative<std::int64_t>(raw[1].data))) return {};
    }
    const auto& host=checked_source_host(NativePairTraceAccess::top_level(current));
    const auto library=host.resolve_source("src/lib/meta.lxs");
    const auto expected=declaration ? Value(Nil{}) : read_one(local ?
        "(defmacro let-macro (bindings &body body) `(let ,(map (fn (binding) (list (car binding) (cons 'macro (cdr binding)))) bindings) ,@body))" :
        quoted_code ? "(defmacro code (expression) (list 'quasiquote expression))" :
        contract ? R"laxis((defmacro with-contract (precondition expression result-name postcondition)
                    `(if ,precondition
                        (let ((,result-name ,expression))
                            (if ,postcondition ,result-name (error "Contract postcondition failed")))
                        (error "Contract precondition failed"))))laxis" :
        resource ? R"laxis((defmacro with-resource (binding &body body)
                    `(let ((,(car binding) ,(at binding 1)))
                        (unwind-protect (do ,@body) (funcall ,(at binding 2) ,(car binding))))))laxis" :
        "(defmacro compile-if (condition yes no) (if (eval condition) yes no))");
    std::set<std::string> found;
    List phase_forms, pattern_helpers;
    std::optional<Value> accessor_definition;
    bool slot_setter_loaded=false;
    Reader reader(library.bytes,library.origin);
    while (auto form=reader.next()) {
        if (!std::holds_alternative<Pair>(form->data) || !is_list(*form)) continue;
        const auto parts=list(*form);
        if (parts.size()<3 || !std::holds_alternative<Symbol>(parts[1].data)) continue;
        const auto& name=symbol(parts[1]);
        if (lexical_slot && name=="slot" && parts[0]==Value(Symbol{"defsetter"})) {
            const auto setter=laxis::native::artifact::template_transformer(parts);
            if (!setter || setter->binding!="%setter:slot" || slot_setter_loaded) return {};
            phase_forms.push_back(*form);
            slot_setter_loaded=true;
        }
        if (library_accessors && name=="accessors" && parts[0]==Value(Symbol{"defderive"})) {
            if (accessor_definition) return {};
            accessor_definition=*form;
        }
        if (parts.size()>=4 && parts[0]==Value(Symbol{"defn"})) {
            if (dependencies.erase(name)) phase_forms.push_back(*form);
            if (pattern_syntax) pattern_helpers.push_back(*form);
        }
        if (parts[0]==Value(Symbol{"defmacro"}) && requested.contains(name)) {
            if (!found.insert(name).second) return {};
            if (declaration) {
                const auto admitted=laxis::native::artifact::template_transformer(parts);
                if (!admitted || admitted->native_transformer!=(name=="defcoroutine")) return {};
                const auto expected_helper=name=="with-attributes" ? "meta-apply-attribute" :
                    name=="with-derivations" ? "meta-apply-derive" :
                    name=="defcoroutine" ? "meta-coroutine-sequence" : "";
                const auto& helpers=admitted->phase_helpers;
                std::vector<std::pair<std::string,unsigned>> required;
                if (name=="defspecialization") required.emplace_back("meta-specialize",3);
                else if (name=="defschema")
                    required={{"meta-schema-class",2},{"meta-schema-accessors",2}};
                else if (*expected_helper) required.emplace_back(expected_helper,2);
                if (helpers!=required) return {};
            } else if (*form!=expected) return {};
            phase_forms.push_back(std::move(*form));
        }
    }
    if (found!=requested || !dependencies.empty() || (lexical_slot && !slot_setter_loaded)) return {};
    std::istringstream input;
    std::ostringstream diagnostics;
    Runtime phase(input,diagnostics);
    phase.restrict_expansion();
    if (pattern_syntax && !install_module_phase_helpers(phase,pattern_helpers,"meta-syntax-choose")) return {};
    for (const auto& definition:phase_forms) phase.eval(definition);
    if (library_accessors) {
        if (!accessor_definition) return {};
        const auto transform=phase.expand(*accessor_definition,false);
        if (!std::holds_alternative<Pair>(transform.data) || !is_list(transform)) return {};
        const auto fields=list(transform);
        if (fields.size()!=4 || fields[0]!=Value(Symbol{"defn"}) ||
            fields[1]!=Value(Symbol{"meta-derive-accessors"})) return {};
        phase.eval(transform);
    }
    if (declaration) {
        List definitions;
        const auto append=[&](auto& walk,const Value& expr,bool publish_phase,unsigned depth) -> bool {
            if (depth>8 || definitions.size()>=8) return false;
            if (std::holds_alternative<Nil>(expr.data)) return true;
            if (!std::holds_alternative<Pair>(expr.data) || !is_list(expr)) return false;
            const auto form=list(expr);
            if (form.front()==Value(Symbol{"do"}))
                return std::all_of(form.begin()+1,form.end(),[&](const auto& item) {
                    return walk(walk,item,publish_phase,depth+1);
                });
            if (form.size()<3 || !std::holds_alternative<Symbol>(form[1].data) ||
                (form.front()!=Value(Symbol{"defn"}) && form.front()!=Value(Symbol{"def"}) &&
                 form.front()!=Value(Symbol{"defclass"}) && form.front()!=Value(Symbol{"defmacro"}))) return false;
            if (publish_phase) {
                const auto& name=symbol(form[1]);
                if (form.front()!=Value(Symbol{"defn"}) ||
                    !(name.starts_with("meta-attribute-") || name.starts_with("meta-derive-"))) return false;
                phase.eval(expr);
            }
            definitions.push_back(expr);
            return true;
        };
        for (auto it=forms.begin()+2;it!=forms.end()-1;++it) {
            const auto op=car(*it);
            const bool publish_phase=op==Value(Symbol{"defattribute"}) || op==Value(Symbol{"defderive"});
            auto expanded=phase.expand(*it,false);
            if (op==Value(Symbol{"defsyntax"})) {
                if (!std::holds_alternative<Pair>(expanded.data) || !is_list(expanded)) return {};
                const auto descriptor=laxis::native::artifact::template_transformer(list(expanded));
                if (!descriptor || descriptor->phase_helpers!=
                    std::vector<std::pair<std::string,unsigned>>{{"meta-syntax-choose",2}}) return {};
                phase.eval(expanded);
            }
            if (!append(append,expanded,publish_phase,0)) return {};
        }
        Value staged(definitions);
        auto terminal=lexical_slot || pattern_syntax ? phase.expand(forms.back(),true) : forms.back();
        auto declaration_records=PhaseOriginTable().pack(staged);
        auto call_records=PhaseOriginTable().pack(terminal);
        Value payload=List{Symbol{"native-phase-declaration-ir-v1"},std::move(staged),
            std::move(declaration_records),std::move(terminal),std::move(call_records)};
        const auto decoded=checked_module_phase_declaration(payload);
        if (!decoded) return {};
        for (const auto& def:decoded->definitions) (void)laxis::native::artifact::module_program(def);
        const auto& origin=*forms.back().origin;
        return List{Symbol{"native-checked-module-call-ir-v1"},List{forms[0],forms[1]},std::move(payload),
            origin.source,std::int64_t(origin.line),std::int64_t(origin.column),
            std::int64_t(origin.end_line),std::int64_t(origin.end_column)};
    }
    auto expanded=phase.expand(original,true);
    if (quoted_code || contract || resource) return encode_module_terminal_request(forms,expanded);
    if (local) {
        if (!std::holds_alternative<Pair>(expanded.data) || !is_list(expanded)) return {};
        const auto lexical=list(expanded);
        if (lexical.size()!=3 || lexical[0]!=Value(Symbol{"let"}) || !is_list(lexical[1])) return {};
        const auto remaining=list(lexical[1]);
        if (!std::all_of(remaining.begin(),remaining.end(),[](const auto& entry) {
            if (!is_list(entry)) return false;
            const auto part=list(entry);
            return part.size()==2 && std::holds_alternative<Pair>(part[1].data) &&
                car(part[1])==Value(Symbol{"macro"});
        })) return {};
        // This terminal subset has no names, reflective eval, or delayed
        // code, so it cannot observe the phase-local transformer bindings.
        if (!checked_native_load_calls(lexical[2])) return {};
        auto outer=expanded.origin;
        expanded=lexical[2];
        if (outer && expanded.origin) {
            auto joined=*outer;
            joined.previous=expanded.origin;
            expanded.origin=std::make_shared<SourceOrigin>(std::move(joined));
        }
    }
    if (!checked_native_load_calls(expanded)) return {};
    auto records=PhaseOriginTable().pack(expanded);
    const auto& origin=*original.origin;
    List fields{Symbol{"native-checked-module-call-ir-v1"},List{forms[0],forms[1]},
        List{Symbol{"native-phase-body-ir-v1"},std::move(expanded),std::move(records)},
        origin.source,std::int64_t(origin.line),std::int64_t(origin.column),
        std::int64_t(origin.end_line),std::int64_t(origin.end_column)};
    return Value(std::move(fields));
}
std::shared_ptr<const SourceOrigin> rebuild_module_origin(const std::string& source,const List& span) {
    const auto n=[&](unsigned i){return static_cast<unsigned>(std::get<std::int64_t>(span[i].data));};
    return std::make_shared<SourceOrigin>(SourceOrigin{source,n(0),n(1),n(2),n(3),{},nullptr,nullptr});
}
Value annotate_module_tree(const Value& expr,const std::string& source,const List& spans,std::size_t& next) {
    const auto span=list(spans[next++]);
    Value value;
    if (!std::holds_alternative<Pair>(expr.data)) value=expr;
    else {
        const auto call=list(expr);
        if (checked_module_quote(call)) value=expr;
        else if (checked_module_nested_fn(expr)) {
            const auto inner=list(call[2]);
            const auto inner_span=list(spans[next++]);
            Value lexical=List{inner[0],inner[1],annotate_module_tree(inner[2],source,spans,next)};
            lexical.origin=rebuild_module_origin(source,inner_span);
            value=List{call[0],call[1],std::move(lexical)};
        } else if (checked_module_unary_fn(call) || checked_module_nullary_fn(call) || checked_module_simple_fn(call))
            value=List{call[0],call[1],annotate_module_tree(call[2],source,spans,next)};
        else if (const auto plan=checked_module_values_plan(expr)) {
            auto producer=annotate_module_tree(plan->producer,source,spans,next);
            auto result=annotate_module_tree(plan->result,source,spans,next);
            value=List{call.front(),List{List{Value(plan->names),std::move(producer)}},std::move(result)};
        } else if (checked_module_parallel_driver(call)) {
            auto setup=annotate_module_tree(call[2],source,spans,next);
            auto result=annotate_module_tree(call[3],source,spans,next);
            value=List{call[0],call[1],std::move(setup),std::move(result)};
        } else if (call[0]==Value(Symbol{"let"})) {
            const auto binding=list(car(call[1]));
            auto initializer=annotate_module_tree(binding[1],source,spans,next);
            auto body=annotate_module_tree(call[2],source,spans,next);
            value=List{call[0],List{Value(List{binding[0],std::move(initializer)})},std::move(body)};
        } else {
            List parts{std::holds_alternative<Pair>(call.front().data) ?
                annotate_module_tree(call.front(),source,spans,next) : call.front()};
            for (auto it=call.begin()+1;it!=call.end();++it) parts.push_back(annotate_module_tree(*it,source,spans,next));
            value=std::move(parts);
        }
    }
    value.origin=rebuild_module_origin(source,span);
    return value;
}
}
std::optional<List> lisp::checked_native_module_request(const Value& source) {
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return std::nullopt;
    auto fields=list(source);
    bool nested=false;
    unsigned nodes=0;
    if ((fields.size()!=8 && fields.size()!=9) || fields[0]!=Value(Symbol{"native-checked-module-call-ir-v1"})
        || (!(fields.size()==8 && fields[1]==Value(Nil{}) &&
               checked_module_phase_declaration(fields[2],true).has_value()) &&
            !(fields.size()==8 && checked_module_loads(fields[1]).size()==2 &&
               (checked_module_phase_body(fields[2]).has_value() ||
                checked_module_phase_declaration(fields[2]).has_value() ||
                checked_module_native_terminal(fields[2]).has_value() ||
                checked_module_declaration_actions(fields[2]).has_value())) &&
            !(fields.size()==8 && checked_ui_module(checked_module_loads(fields[1])) &&
                checked_module_phase_declaration(fields[2]).has_value()) &&
            !(fields.size()==8 && (checked_lazy_module(checked_module_loads(fields[1])) ||
                                   checked_ui_module(checked_module_loads(fields[1])) ||
                                   checked_module_load_name(fields[1])=="src/lib/editor.lxs" ||
                                   checked_module_loads(fields[1]).size()==3) &&
              checked_module_native_terminal(fields[2],checked_lazy_module(checked_module_loads(fields[1]))).has_value()) &&
            (!checked_module_pair(fields[1],fields[2],nested,nodes) || nested!=(fields.size()==9)))) return std::nullopt;
    const auto* name=std::get_if<Text>(&fields[3].data);
    if (!name || name->storage->empty() || name->storage->size()>512
        || name->storage->find('\0')!=std::string::npos) return std::nullopt;
    const List root_span(fields.begin()+4,fields.begin()+8);
    if (!valid_span(root_span)) return std::nullopt;
    if (nested) {
        if (!is_list(fields[8])) return std::nullopt;
        const auto spans=list(fields[8]);
        if (spans.size()!=nodes || spans.front()!=Value(root_span)) return std::nullopt;
        for (const auto& span:spans)
            if (!is_list(span) || !valid_span(list(span))) return std::nullopt;
    }
    return fields;
}
List lisp::bundle_checked_native_module(List forms,std::optional<std::string_view> source_override) {
    bool nested=false;
    unsigned nodes=0;
    if (forms.size()!=2 && forms.size()!=3) return forms;
    auto setup=forms.size()==2 ? forms[0] : Value(List{forms[0],forms[1]});
    const auto& entry=forms.back();
    if ((checked_lazy_module(checked_module_loads(setup)) && checked_lazy_terminal(entry)) ||
        (checked_ui_module(checked_module_loads(setup)) && can_compile_module_terminal(entry))) return forms;
    if (!checked_module_pair(setup,entry,nested,nodes)) return forms;
    const auto& origin=entry.origin;
    if (!origin || origin->previous || origin->definition || !origin->transformer.empty()) return forms;
    List fields{Symbol{"native-checked-module-call-ir-v1"},std::move(setup),entry,
        std::string(source_override.value_or(origin->source)),std::int64_t(origin->line),std::int64_t(origin->column),
        std::int64_t(origin->end_line),std::int64_t(origin->end_column)};
    if (nested) {
        List spans;
        spans.reserve(nodes);
        if (!collect_module_spans(entry,origin->source,spans)) return forms;
        fields.emplace_back(std::move(spans));
    }
    Value request(std::move(fields));
    if (!checked_native_module_request(request)) return forms;
    return List{std::move(request)};
}
Value NativePairTraceAccess::load_and_call_checked_native_module(Runtime& rt,const Value& request) {
    require_native_context(rt);
    auto& root=top_level(rt);
    const auto fields=checked_native_module_request(request);
    if (!fields) throw Error("invalid checked native module call");
    const auto loads=checked_module_loads((*fields)[1]);
    const bool standalone=(*fields)[1]==Value(Nil{});
    const bool meta_setup=loads.size()>=2 && checked_module_load_name(loads[1])=="src/lib/meta.lxs";
    const bool linalg_setup=loads.size()==2 && checked_module_load_name(loads[1])=="src/lib/linalg.lxs";
    const auto* host=standalone ? nullptr : &checked_source_host(root);
    std::vector<std::pair<laxis::native::artifact::ModuleItem,std::string>> declarations;
    std::set<std::string> definition_names;
    std::string source_origin;
    for (const auto& load:loads) {
        if (has_call_transformer(rt,root,load))
            throw Error("compiled source module refuses active load transformer");
        const auto source=host->resolve_source(std::string(*checked_module_load_name(load)));
        source_origin=source.origin;
        // These admitted modules contain only verified native definitions and
        // typed initializers. Stage the complete dependency graph before any
        // binding is published. Do not silently replace a prior definition.
        for (auto& entry:laxis::native::artifact::module_source(source.bytes,source.origin)) {
            const auto name=entry.initializer ? entry.initializer->binding : symbol(list(entry.source)[1]);
            if ((!entry.initializer || !entry.initializer->method) && !definition_names.insert(name).second)
                throw Error("compiled modules contain a duplicate binding: "+name);
            declarations.emplace_back(std::move(entry),source.origin);
        }
    }
    const auto library_count=declarations.size();
    std::vector<laxis::native::VerifiedPairArtifact> compiled;
    compiled.reserve(library_count);
    auto call=(*fields)[2];
    const auto phase_body=checked_module_phase_body(call);
    const bool lazy_setup=checked_lazy_module(loads);
    auto compiled_terminal=checked_module_native_terminal(call,lazy_setup);
    auto phase_declaration=checked_module_phase_declaration(call,standalone);
    auto declaration_actions=checked_module_declaration_actions(call);
    const auto& caller_source=*std::get<Text>((*fields)[3].data).storage;
    if (phase_declaration) {
        for (auto& def:phase_declaration->definitions) {
            const auto name=def.initializer ? def.initializer->binding : symbol(list(def.source)[1]);
            if ((!def.initializer || !def.initializer->method) && !definition_names.insert(name).second)
                throw Error("compiled phase declaration would replace a library member: "+name);
            declarations.emplace_back(std::move(def),caller_source);
        }
        call=std::move(phase_declaration->call);
    } else if (compiled_terminal) {
        call=std::move(*compiled_terminal);
    } else if (declaration_actions) {
        call=std::move(declaration_actions->call);
    } else if (fields->size()==9) {
        const auto spans=list((*fields)[8]);
        std::size_t next=0;
        call=annotate_module_tree(call,caller_source,spans,next);
    } else {
        call.origin=rebuild_module_origin(caller_source,List(fields->begin()+4,fields->end()));
    }
    const bool native_terminal=compiled_terminal.has_value() ||
        (phase_declaration && phase_declaration->native_terminal);
    const bool constant_read=phase_declaration && std::holds_alternative<Symbol>(call.data);
    const auto driver_parts=constant_read || native_terminal ? List{} : list(call);
    const bool worker_driver=checked_module_parallel_driver(driver_parts);
    const auto sem_driver=native_pair::literal_scoped_semaphore_capacity(call);
    const auto primitive=[&](std::string_view name) -> std::optional<native_pair::Primitive> {
        using P=native_pair::Primitive;
        if (linalg_setup && name=="=") return P::NumericEqual;
        if (!meta_setup) return {};
        if (name=="car") return P::Car;
        if (name=="cdr") return P::Cdr;
        if (name=="list") return P::List;
        if (name=="=") return P::NumericEqual;
        if (name=="cons") return P::Cons;
        if (name=="eq?") return P::IdentityEqual;
        return {};
    };
    const auto builtin=[&](const std::string& name){
        return primitive(name).has_value() || (linalg_setup && name=="vector") || (meta_setup && (name=="native-ir" || name=="native-emit-ir" || name=="at" ||
            name=="eval" || name=="funcall" || name=="new")) ||
            (worker_driver && (name=="length" || name=="range" || name=="parallel-limit")) ||
            (sem_driver && name=="semaphore");
    };
    std::unordered_map<std::string,std::size_t> required;
    const auto inspect=[&](auto&& self,const Value& expr) -> void {
        if (checked_module_scalar(expr) || std::holds_alternative<Symbol>(expr.data)) return;
        const auto parts=list(expr);
        if (checked_module_quote(parts) || checked_module_unary_fn(parts) || checked_module_nullary_fn(parts) ||
            checked_module_simple_fn(parts) || checked_module_nested_fn(expr)) return;
        if (std::holds_alternative<Pair>(parts.front().data)) self(self,parts.front());
        else {
            const auto& name=symbol(parts.front());
            if (!builtin(name)) {
                const auto [pos,first]=required.try_emplace(name,parts.size()-1);
                if (!first && pos->second!=parts.size()-1)
                    throw Error("compiled source module call uses inconsistent member arity: "+source_origin);
            }
        }
        for (auto it=parts.begin()+1;it!=parts.end();++it) self(self,*it);
    };
    const auto lexical=checked_module_let_plan(call);
    const auto multi=checked_module_values_plan(call);
    if (multi) inspect(inspect,multi->producer);
    else if (lexical) {
        inspect(inspect,lexical->initializer);
        for (const auto* comparison:{&lexical->test,&lexical->then_test}) {
            const auto member=list(list(*comparison)[1]);
            auto [pos,first]=required.try_emplace(symbol(member[0]),1);
            if (!first && pos->second!=1)
                throw Error("compiled source module call uses inconsistent member arity: "+source_origin);
        }
    } else if (worker_driver) {
        inspect(inspect,driver_parts[2]);
        inspect(inspect,driver_parts[3]);
    } else if (!phase_body && !native_terminal && !constant_read && !declaration_actions) inspect(inspect,call);
    for (const auto& [entry,definition_origin]:declarations) {
        if (has_call_transformer(rt,root,entry.source))
            throw Error("compiled source module refuses active declaration transformer: "+definition_origin);
        if (entry.initializer) {
            if (entry.initializer->native_value_factory) required.erase(entry.initializer->binding);
            compiled.push_back({entry.source,laxis::native::artifact::module_program(entry),entry.initializer});
            continue;
        }
        const auto parts=list(entry.source);
        if (auto match=required.find(symbol(parts[1]));match!=required.end()) {
            // Phase output may be a genuine typed specialization. Its
            // checked native entry still receives the normal argument checks.
            const bool typed_phase=compiled.size()>=library_count && parts.size()==5 &&
                parts[3]==Value(Symbol{":i64"});
            const bool untyped=parts.size()>=4 && parts.front()==Value(Symbol{"defn"}) &&
                (parts.size()==4 || !(std::holds_alternative<Symbol>(parts[3].data) &&
                    symbol(parts[3]).starts_with(':')));
            if ((!untyped && !typed_phase) || list(parts[2]).size()!=match->second)
                throw Error("compiled source module entry requires matching arity: "+definition_origin);
            required.erase(match);
        }
        auto program=laxis::native::compile_pair_program(entry.source);
        if (program.words.empty() || program.words.size()>laxis::native::artifact::word_limit)
            throw Error("compiled source module instruction limit: "+definition_origin);
        compiled.push_back({entry.source,std::move(program)});
    }
    if (!required.empty()) throw Error("compiled source module does not declare entry: "+source_origin);
    if (standalone || compiled.size()==library_count) activate_checked_artifacts(rt,compiled);
    else {
        const auto split=compiled.begin()+static_cast<std::ptrdiff_t>(library_count);
        activate_checked_artifacts(rt,{compiled.begin(),split});
        for (auto it=split;it!=compiled.end();++it) activate_checked_artifacts(rt,{*it});
    }
    if (phase_body)
        return run_checked_arithmetic(rt,root,*phase_body,*checked_native_load_calls(*phase_body),caller_source);
    if (native_terminal)
        return run_checked_expression(rt,root,lazy_setup && checked_lazy_terminal(call) ?
            expand_checked_lazy_terminal(rt,root,call) : call,caller_source);
    if (constant_read) {
        auto value=root.get(symbol(call));
        if (symbol_transformer(value)) throw Error("compiled constant refuses a symbol transformer");
        return value;
    }

    const auto invoke=[&](auto&& self,Environment& env,const Value& expr) -> Value {
        if (checked_module_scalar(expr)) return expr;
        if (std::holds_alternative<Symbol>(expr.data)) {
            const auto value=env.get(symbol(expr));
            if (symbol_transformer(value))
                throw Error("compiled source operand refuses a symbol transformer");
            return value;
        }
        const auto parts=list(expr);
        Runtime::TraceScope trace(rt);
        trace.expression(expr);
        // Select the real linked callee before its arguments, like ordinary
        // evaluation. Retain the identity while arguments run left to right.
        try {
            if (checked_module_quote(parts)) {
                if (has_call_transformer(rt,env,expr)) throw Error("compiled source operand refuses active quote transformer");
                return parts[1];
            }
            if (checked_module_nested_fn(expr)) {
                if (has_call_transformer(rt,env,expr)) throw Error("compiled nested callback refuses active fn transformer");
                auto plan=native_pair::literal_named_captured_call_factory(Nil{},expr);
                auto program=laxis::native::compile_owned_native_predicate(expr);
                return prepare_owned_nested_constructor(std::move(*plan),seal(program))(rt,env);
            }
            const bool nullary=checked_module_nullary_fn(parts);
            const bool simple=checked_module_simple_fn(parts) && !checked_module_unary_fn(parts);
            if (nullary || simple || checked_module_unary_fn(parts)) {
                if (has_call_transformer(rt,env,expr) || has_call_transformer(rt,env,parts[2]))
                    throw Error("compiled source operand refuses an active callback transformer");
                auto value=rt.make_function(parts[1],parts,2,env);
                auto fn=std::get<std::shared_ptr<Function>>(value.data);
                const auto body=std::holds_alternative<Pair>(parts[2].data) ? list(parts[2]) : List{};
                if (nullary && (checked_module_scalar(parts[2]) || checked_module_quote(body))) {
                    // The quote owns this immutable value; the verified machine
                    // entry returns that value without evaluating the quoted data.
                    static const auto entry=[] {
                        laxis::native::PairMachineSink sink;
                        sink.argument(0,0);
                        return seal(sink.finish(1,0,0,0));
                    }();
                    const auto literal=body.empty() ? parts[2] : body[1];
                    fn->native=VerifiedNullaryLiteral{&rt,fn.get(),literal,entry};
                } else if (simple) {
                    compile_fresh_lexical_lambda(rt,env,expr,value);
                } else {
                    const Value definition=List{Symbol{"defn"},Symbol{"%checked-module-callback"},parts[1],parts[2]};
                    const auto program=laxis::native::compile_pair_program(definition);
                    if (program.arity!=(nullary ? 0u : 1u) || !native_pair::bindings_match(env,program.dependencies))
                        throw Error("compiled source callback requires canonical bindings");
                    fn->native=prepare_checked_native(*fn,program,root);
                }
                if (nullary ? !is_verified_nullary_pair_leaf_callable(*fn,root) :
                              !is_verified_pair_callable(*fn,root))
                    throw Error("compiled source callback is not verified");
                return value;
            }
            const bool indirect=std::holds_alternative<Pair>(parts.front().data);
            const auto name=indirect ? std::string{} : symbol(parts.front());
            const Value value=indirect ? self(self,env,parts.front()) : env.get(name);
            const auto* target=std::get_if<std::shared_ptr<Function>>(&value.data);
            const auto verified_builtin=[&] {
                if (!builtin(name)) return false;
                if (auto op=primitive(name)) return native_pair::bindings_match(env,native_pair::mask(*op));
                if (name=="vector") return native_pair::canonical_sequence_projection(env,
                    native_pair::ProjectedSequence::Vector,native_pair::SequenceBinding::Construct);
                if (name=="native-ir" || name=="native-emit-ir") return native_pair::canonical_native_ir(env,name=="native-emit-ir");
                if (name=="at") return native_pair::canonical_at(env);
                if (name=="new") return native_pair::canonical_object_call(env,native_pair::ObjectCall::New);
                if (name=="eval") return native_pair::canonical_eval(env);
                if (name=="funcall") return native_pair::canonical_forwarding_call(env,native_pair::ForwardingCall::Funcall);
                if (name=="semaphore")
                    return native_pair::canonical_fresh_sync_call(env,native_pair::FreshSyncCall::SemaphoreMake);
                if (name=="length")
                    return native_pair::bindings_match(env,native_pair::mask(native_pair::Primitive::Length));
                if (name=="range")
                    return native_pair::canonical_literal_sequence(env,native_pair::LiteralSequenceCall::Range);
                return canonical_wiki_builtin(env,"parallel-limit");
            };
            const auto verified_captured=[&] {
                if (!indirect || !target || !*target) return false;
                const auto& fn=**target;
                if (const auto* code=fn.native.target<CapturedCallNative>())
                    return code->owner==&fn && code->root==&root && code->lexical==fn.closure && code->code;
                if (const auto* code=fn.native.target<CapturedCallNative::Curried>())
                    return code->owner==&fn && code->root==&root && code->lexical==fn.closure && code->code;
                return false;
            };
            const auto checked_lexical_entry=[&] {
                if (!target || !*target || !meta_setup || indirect) return false;
                const auto& fn=**target;
                const auto* code=fn.native.target<VerifiedLexicalControl>();
                // These mapped bodies are verified but are not general
                // isolated-worker function values. Keep this admission local
                // to the checked, non-isolated source-module entry.
                return code && code->owner==&fn && code->mapping && fn.closure==&root &&
                    fn.debug_name==name && !fn.macro && !fn.operative && !fn.generic &&
                    !fn.replacement && !fn.evaluates_code && !fn.evaluates_in_closure &&
                    fn.rest_parameter.empty() && fn.caller_parameter.empty() &&
                    verified_untyped_signature(fn,parts.size()-1) &&
                    code->plan.ordered_body && !code->plan.wiki_root &&
                    code->plan.private_member.empty() && code->plan.protected_sites.empty() &&
                    (code->plan.indirect_collection || code->plan.scoped_eval || code->plan.scoped_catch);
            };
            const bool canonical=target && *target && verified_builtin();
            if (!target || !*target || (!canonical && !verified_captured() &&
                !is_verified_pair_callable(**target,root) && !checked_lexical_entry()) ||
                has_call_transformer(rt,env,expr))
                throw Error("compiled source module requires actual verified native entry");
            List operands;
            operands.reserve(parts.size()-1);
            for (auto it=parts.begin()+1;it!=parts.end();++it) operands.push_back(self(self,env,*it));
            if (name=="eval" && canonical) {
                // eval is explicit in the original LAXIS call. Its argument
                // is data built by a verified native function, not a fallback.
                enter_native_call(rt,**target,expr);
                arity(operands,1);
                if (meta_setup && loads.size()==3 && checked_module_load_name(loads[2])=="src/lib/control.lxs" &&
                    control_generated_eval(expr))
                    return run_checked_expression(rt,env,operands.front(),caller_source);
                return rt.eval_loop(operands.front(),env,nullptr,trace);
            }
            if (name=="funcall" && canonical) {
                if (operands.empty()) throw Error("funcall requires a callable");
                const auto* callable=std::get_if<std::shared_ptr<Function>>(&operands.front().data);
                if (!callable || !*callable) throw TypedError(":type-error","expected function");
                if (!is_verified_pair_callable(**callable,root))
                    throw Error("compiled source funcall requires an authenticated native callable");
                return invoke_native_terminal(rt,env,expr,**callable,List(operands.begin()+1,operands.end()));
            }
            return invoke_native_terminal(rt,env,expr,**target,operands);
        } catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
    };
    if (declaration_actions) {
        // Explicit source-level eval can publish a checked class/definition.
        // Generated bodies are compiled before they become callable. Do not
        // interpret a generated executable form or hoist an action across another.
        const auto publish=[&](auto& walk,const Value& source,unsigned depth,unsigned& count)->Value {
            if (depth>=8 || ++count>64 || !std::holds_alternative<Pair>(source.data) ||
                !is_list(source) || has_lexical_context(source))
                throw Error("compiled eval requires bounded generated declarations");
            Runtime::TraceScope trace(rt);
            trace.expression(source);
            try {
                if (has_call_transformer(rt,root,source))
                    throw Error("compiled declaration refuses an active transformer");
                const auto parts=list(source);
                if (parts[0]==Value(Symbol{"do"})) {
                    Value result=Unit{};
                    for (auto next=parts.begin()+1;next!=parts.end();++next)
                        result=walk(walk,*next,depth+1,count);
                    return result;
                }
                const auto initializer=laxis::native::artifact::module_initializer(source);
                if (parts[0]==Value(Symbol{"defclass"})) {
                    if (!initializer) throw Error("compiled eval requires a verified class declaration");
                } else {
                    if (initializer) throw Error("compiled eval requires a named definition");
                    laxis::native::artifact::require_named(source);
                    native_pair::require_unshadowed_managed_syntax(root,"defn",
                        "compiled eval requires unshadowed defn");
                }
                auto program=laxis::native::artifact::module_program({source,initializer});
                if (!initializer && (program.words.empty() || program.words.size()>laxis::native::artifact::word_limit))
                    throw Error("compiled eval exceeds native instruction limit");
                return activate_checked_artifacts(rt,{{source,std::move(program),initializer}});
            } catch (...) { raise_native_terminal(rt,root,std::current_exception()); }
        };
        for (const auto& action:declaration_actions->actions) {
            const auto parts=list(action);
            Runtime::TraceScope trace(rt);
            trace.expression(action);
            unsigned count=0;
            try {
                if (parts[0]==Value(Symbol{"defclass"})) {
                    (void)publish(publish,action,0,count);
                    continue;
                }
                const bool mapped=parts[0]==Value(Symbol{"map"});
                if (has_call_transformer(rt,root,action) || !native_pair::canonical_eval(root) ||
                    (mapped && !canonical_wiki_builtin(root,"map")))
                    throw Error("compiled declaration action requires canonical eval and map");
                const auto eval=root.get("eval");
                const auto& evaluator=*std::get<std::shared_ptr<Function>>(eval.data);
                const auto map=mapped ? std::get<std::shared_ptr<Function>>(root.get("map").data) : nullptr;
                auto data=invoke(invoke,root,parts.back());
                if (!mapped) {
                    enter_native_call(rt,evaluator,action);
                    (void)publish(publish,data,0,count);
                    continue;
                }
                enter_native_call(rt,*map,action);
                (void)native_pair::map_using(List{eval,data},[&](const List& args)->Value {
                    Value invocation=List{eval,Value(List{Symbol{"quote"},args.front()})};
                    invocation.origin=action.origin;
                    Runtime::TraceScope callback(rt);
                    callback.expression(invocation);
                    enter_native_call(rt,evaluator,invocation);
                    return publish(publish,args.front(),0,count);
                });
            } catch (...) { raise_native_terminal(rt,root,std::current_exception()); }
        }
        return invoke(invoke,root,call);
    }
    if (multi) {
        Runtime::TraceScope trace(rt);
        trace.expression(call);
        try {
            if (has_call_transformer(rt,root,call))
                throw Error("compiled let-values refuses an active transformer");
            const auto producer=invoke(invoke,root,multi->producer);
            const auto values=list(producer);
            if (values.size()!=multi->names.size()) throw Error("multiple value count mismatch");
            Runtime::ScopeChain frames(rt);
            auto& lexical=frames.push(&root);
            for (std::size_t i=0;i<values.size();++i)
                lexical.define(symbol(multi->names[i]),values[i]);
            trace.expression(multi->result);
            if (!native_pair::bindings_match(lexical,native_pair::mask(native_pair::Primitive::List)) ||
                has_call_transformer(rt,lexical,multi->result))
                throw Error("compiled let-values requires ordinary list projection");
            const auto list_binding=std::get<std::shared_ptr<Function>>(lexical.get("list").data);
            const auto projection=list(multi->result);
            List output;
            output.reserve(projection.size()-1);
            for (auto name=projection.begin()+1;name!=projection.end();++name)
                output.push_back(lexical.get(symbol(*name)));
            return invoke_native_terminal(rt,lexical,multi->result,*list_binding,output);
        } catch (...) { raise_native_terminal(rt,root,std::current_exception()); }
    }
    if (worker_driver) {
        Runtime::TraceScope trace(rt);
        trace.expression(call);
        if (has_call_transformer(rt,root,call)) throw Error("compiled worker driver refuses active let transformer");
        (void)invoke(invoke,root,driver_parts[2]);
        return invoke(invoke,root,driver_parts[3]);
    }
    if (!lexical) return invoke(invoke,root,call);

    // One scoped initializer, then the original short-circuit comparison.
    // The branch is native control flow, not a call to the Lisp evaluator.
    Runtime::TraceScope trace(rt);
    trace.expression(call);
    if (has_call_transformer(rt,root,call))
        throw Error("compiled module let refuses active transformer");
    Runtime::ScopeChain frames(rt);
    auto& local=frames.push(&root);
    local.define(symbol(lexical->binding),invoke(invoke,root,lexical->initializer));
    const auto compare=[&](Runtime::TraceScope& site,const Value& expression) -> Value {
        site.expression(expression);
        try {
            if (!native_pair::bindings_match(local,native_pair::mask(native_pair::Primitive::NumericEqual))
                || has_call_transformer(rt,local,expression))
                throw Error("compiled module comparison requires canonical =");
            const auto eq=std::get<std::shared_ptr<Function>>(local.get("=").data);
            const auto parts=list(expression);
            auto value=invoke(invoke,local,parts[1]);
            return invoke_native_terminal(rt,local,expression,*eq,List{std::move(value),parts[2]});
        } catch (...) { raise_native_terminal(rt,local,std::current_exception()); }
    };
    trace.expression(lexical->branch);
    bool selected=false;
    {
        Runtime::TraceScope test(rt);
        selected=truth(compare(test,lexical->test));
    }
    if (selected) return compare(trace,lexical->then_test);
    return lexical->otherwise;
}
