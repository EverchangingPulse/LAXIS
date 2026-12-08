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
                if (sites[parent].pare1 || slot>=program.slots ||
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
                continusites(fn.body.front(),sites);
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
                NativePairTraceAccess::require_nativ                        laxis::native::SelfTailFrame{laxis::native::Frame{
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
                if ((dynamic && (frame.failure_slot==result || (frame.self_ed }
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
        ba,unsigned target) noexcept {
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
    auto table=thu