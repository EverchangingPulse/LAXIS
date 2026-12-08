#include "managed-frame.hpp"
#include "managed-sink.hpp"
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"
#include "native-activation.hpp"
#include <algorithm>
#include <stdexcept>
#include <array>
#include <utility>
#include <bit>
namespace {
template<class Operation>
unsigned place(void* opaque, unsigned target, Operation operation) noexcept {
    auto& frame = *static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        frame.slots[target < frame.slots.size() ? target : throw std::out_of_range("native result slot")] =
            operation(frame.slots);
        return 0;
    } catch (...) {
        frame.failure_slot = target;
        frame.failure = std::current_exception();
        return 1;
    }
}
const lisp::Value& input(std::span<lisp::Value> slots, unsigned index) {
    if (index >= slots.size()) throw std::out_of_range("native input slot");
    return slots[index];
}
}
extern "C" unsigned laxis_rt_raise_literal_error_v1(void* frame,unsigned target,unsigned source) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        throw lisp::DeferredLiteralError{input(slots,source)};
    });
}
extern "C" unsigned laxis_rt_map_list_pair_v1(void* frame,unsigned target,unsigned lhs,unsigned rhs) noexcept {
    return place(frame,target,[=](auto slots) {
        return lisp::native_pair::map_list_pair(input(slots,lhs),input(slots,rhs));
    });
}
unsigned scoped_live_class_test(void* opaque,unsigned target,unsigned source,unsigned compare,
                                lisp::Environment& root) noexcept {
    return place(opaque,target,[=,&root](auto slots) -> lisp::Value {
        using namespace lisp;
        const auto& base=*static_cast<laxis::native::Frame*>(opaque);
        if (base.failure_slot!=laxis::native::verified_live_class_frame_marker ||
            !base.runtime || compare>1)
            throw Error("invalid verified live class test");
        const auto& frame=static_cast<const laxis::native::LiveClassFrame&>(base);
        auto& rt=*base.runtime;
        auto& diagnostic=*frame.diagnostic_env;
        const auto& object=input(slots,source);
        const auto guard=[&](native_pair::ObjectCall operation) {
            if (!native_pair::canonical_object_call(root,operation))
                throw Error(std::string("compiled class test requires canonical ")+
                            native_pair::object_call_name(operation)+" binding");
        };
        if (!compare) {
            try {
                guard(native_pair::ObjectCall::ObjectPredicate);
                return std::holds_alternative<ObjectRef>(object.data);
            } catch (...) {
                const std::array path{*frame.branch,*frame.object_test};
                NativePairTraceAccess::raise_native_multicall(rt,diagnostic,path,std::current_exception());
            }
        }
        try {
            // Resolve the outer operator before either operand, exactly as an
            // ordinary call would. The false branch never reaches this thunk.
            guard(native_pair::ObjectCall::Identity);
        } catch (...) {
            const std::array path{*frame.equality,car(*frame.equality)};
            NativePairTraceAccess::raise_native_multicall(rt,diagnostic,path,std::current_exception());
        }
        ClassRef actual;
        try {
            guard(native_pair::ObjectCall::Of);
            const auto* ref=std::get_if<ObjectRef>(&object.data);
            if (!ref || !*ref) throw Error("expected object");
            actual=(*ref)->type;
        } catch (...) {
            const std::array path{*frame.equality,*frame.class_of};
            NativePairTraceAccess::raise_native_multicall(rt,diagnostic,path,std::current_exception());
        }
        try {
            const auto expected=root.get(symbol(*frame.global));
            if (NativePairTraceAccess::has_call_transformer(rt,root,*frame.global))
                throw Error("compiled class test requires an ordinary global binding");
            return native_pair::identity_equal(Value(std::move(actual)),expected);
        } catch (...) {
            const std::array path{*frame.equality,*frame.global};
            NativePairTraceAccess::raise_native_multicall(rt,diagnostic,path,std::current_exception());
        }
    });
}
extern "C" unsigned laxis_rt_live_class_test_v1(void* opaque,unsigned target,unsigned source,unsigned compare) noexcept {
    const auto& base=*static_cast<laxis::native::Frame*>(opaque);
    if (!base.runtime) return place(opaque,target,[](auto)->lisp::Value {
        throw lisp::Error("invalid verified live class test");
    });
    return scoped_live_class_test(opaque,target,source,compare,
                                  lisp::NativePairTraceAccess::top_level(*base.runtime));
}
extern "C" unsigned laxis_rt_owned_predicate_v1(void* opaque,unsigned target) noexcept {
    return place(opaque,target,[=](auto) -> lisp::Value {
        const auto& base=*static_cast<laxis::native::Frame*>(opaque);
        if (base.failure_slot!=laxis::native::verified_owned_predicate_frame_marker || !base.runtime)
            throw lisp::Error("invalid owned predicate frame");
        const auto& frame=*static_cast<laxis::native::OwnedPredicateFrame*>(opaque);
        const auto predicate=std::find_if(frame.predicates.begin(),frame.predicates.end(),
            [target](const auto& child){ return child.slot==target; });
        auto& root=lisp::NativePairTraceAccess::top_level(*base.runtime);
        if (!frame.owner || frame.owner->closure!=&root ||
            predicate==frame.predicates.end() || (!predicate->invoke && !predicate->construct_nested))
            throw lisp::Error("invalid owned predicate source site");
        lisp::NativePairTraceAccess::require_native_context(*base.runtime);
        if (lisp::NativePairTraceAccess::has_call_transformer(*base.runtime,root,predicate->source))
            throw lisp::Error("owned predicate requires canonical fn syntax");
        if (predicate->construct_nested) return predicate->construct_nested(*base.runtime,root);
        return lisp::NativePairTraceAccess::make_owned_predicate(*base.runtime,root,
                                                                predicate->source,predicate->invoke);
    });
}
extern "C" unsigned laxis_rt_cons_v1(void* frame, unsigned target, unsigned a, unsigned b) noexcept {
    return place(frame, target, [=](auto slots) { return lisp::cons(input(slots, a), input(slots, b)); });
}
extern "C" unsigned laxis_rt_car_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) { return lisp::car(input(slots, a)); });
}
extern "C" unsigned laxis_rt_at_constant_v1(void* frame,unsigned target,unsigned source,std::int64_t index) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        return lisp::native_pair::list_at(input(slots,source),lisp::Value(index));
    });
}
extern "C" unsigned laxis_rt_cdr_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) { return lisp::cdr(input(slots, a)); });
}
extern "C" unsigned laxis_rt_scalar_v1(void* frame, unsigned target, unsigned kind, std::int64_t value) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        switch (kind) {
            case 0: return lisp::Nil{};
            case 1: return value;
            case 2: return bool(value);
            case 3: return lisp::Unit{};
            case 4: return std::bit_cast<double>(value);
            default: throw std::invalid_argument("invalid native scalar kind");
        }
    });
}
extern "C" unsigned laxis_rt_symbol_v1(void* frame, unsigned target, const char* name, unsigned length) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        return lisp::Symbol{std::string(name, length)};
    });
}
extern "C" unsigned laxis_rt_list_v1(void* frame, unsigned target, const unsigned char* slots, unsigned count) noexcept {
    return place(frame, target, [=](auto values) {
        if (count>64) throw std::out_of_range("native list element limit");
        return lisp::native_pair::list_from_slots(values, {slots,count});
    });
}
extern "C" unsigned laxis_rt_is_list_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::is_list(input(slots, a)); });
}
extern "C" unsigned laxis_rt_is_cons_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::native_pair::is_cons(input(slots, a)); });
}
extern "C" unsigned laxis_rt_length_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::native_pair::list_length(input(slots, a)); });
}
extern "C" unsigned laxis_rt_reverse_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::native_pair::list_reverse(input(slots, a)); });
}
extern "C" unsigned laxis_rt_template_v1(void* frame, unsigned target, const unsigned char* slots, unsigned count) noexcept {
    return place(frame, target, [=](auto values) {
        if (count>64) throw std::out_of_range("native template operand limit");
        return lisp::native_pair::template_from_slots(values, {slots,count});
    });
}
extern "C" unsigned laxis_rt_append_v1(void* frame, unsigned target, const unsigned char* slots, unsigned count) noexcept {
    return place(frame, target, [=](auto values) {
        if (count>64) throw std::out_of_range("native append operand limit");
        return lisp::native_pair::append_from_slots(values, {slots,count});
    });
}
extern "C" unsigned laxis_rt_identity_equal_v1(void* frame, unsigned target, unsigned a, unsigned b) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value {
        const auto& left = input(slots, a);
        const auto& right = input(slots, b);
        return lisp::native_pair::identity_equal(left, right);
    });
}
extern "C" unsigned laxis_rt_to_bigint_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value {
        return lisp::to_bigint(input(slots, a));
    });
}
extern "C" unsigned laxis_rt_is_string_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::native_pair::is_string(input(slots, a)); });
}
extern "C" unsigned laxis_rt_is_bigint_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::native_pair::is_bigint(input(slots, a)); });
}
extern "C" unsigned laxis_rt_text_v1(void* frame, unsigned target, const char* bytes, unsigned length) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        return lisp::Text{std::string(bytes, length)};
    });
}
extern "C" unsigned laxis_rt_is_symbol_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::native_pair::is_symbol(input(slots, a)); });
}
extern "C" unsigned laxis_rt_is_number_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::numeric(input(slots, a)); });
}
extern "C" unsigned laxis_rt_is_float_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::native_pair::is_float(input(slots, a)); });
}
extern "C" unsigned laxis_rt_is_integer_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::native_pair::is_integer(input(slots, a)); });
}
extern "C" unsigned laxis_rt_truth_v1(const void* frame, unsigned a) noexcept {
    const auto& slots=static_cast<const laxis::native::Frame*>(frame)->slots;
    return lisp::truth(slots[a]); // Generated operands have validated slot indices.
}
extern "C" unsigned laxis_rt_copy_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return input(slots, a); });
}
extern "C" unsigned laxis_rt_is_boolean_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::native_pair::is_boolean(input(slots, a)); });
}
extern "C" unsigned laxis_rt_logical_not_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::native_pair::logical_not(input(slots, a)); });
}
extern "C" unsigned laxis_rt_is_null_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::native_pair::is_null(input(slots, a)); });
}
extern "C" unsigned laxis_rt_numeric_equal_v1(void* frame, unsigned target, unsigned a, unsigned b) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::numeric_equal(input(slots, a), input(slots, b)); });
}
extern "C" unsigned laxis_rt_less_v1(void* frame, unsigned target, unsigned a, unsigned b) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::numeric_binary('<', input(slots, a), input(slots, b)); });
}
extern "C" unsigned laxis_rt_greater_v1(void* frame, unsigned target, unsigned a, unsigned b) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::numeric_binary('>', input(slots, a), input(slots, b)); });
}
extern "C" unsigned laxis_rt_divide_v1(void* frame, unsigned target, unsigned a, unsigned b) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::numeric_binary('/', input(slots, a), input(slots, b)); });
}
extern "C" unsigned laxis_rt_remainder_v1(void* frame, unsigned target, unsigned a, unsigned b) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::numeric_binary('%', input(slots, a), input(slots, b)); });
}
extern "C" unsigned laxis_rt_add_v1(void* frame, unsigned target, unsigned a, unsigned b) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::numeric_binary('+', input(slots, a), input(slots, b)); });
}
extern "C" unsigned laxis_rt_subtract_v1(void* frame, unsigned target, unsigned a, unsigned b) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::numeric_binary('-', input(slots, a), input(slots, b)); });
}
extern "C" unsigned laxis_rt_multiply_v1(void* frame, unsigned target, unsigned a, unsigned b) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::numeric_binary('*', input(slots, a), input(slots, b)); });
}
extern "C" unsigned laxis_rt_sqrt_v1(void* frame, unsigned target, unsigned a) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::native_pair::numeric_sqrt(input(slots, a)); });
}
extern "C" unsigned laxis_rt_real_pow_v1(void* frame, unsigned target, unsigned a, unsigned b) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value { return lisp::native_pair::real_power(input(slots, a), input(slots, b)); });
}

namespace {
lisp::Runtime& ordinary_runtime(void* opaque) {
    auto* runtime = static_cast<laxis::native::Frame*>(opaque)->runtime;
    if (!runtime) throw lisp::Error("standalone native definition requires a runtime");
    lisp::NativePairTraceAccess::require_native_context(*runtime);
    return *runtime;
}
lisp::Environment& top_level(void* opaque) {
    return lisp::NativePairTraceAccess::top_level(ordinary_runtime(opaque));
}
}
namespace {
template<bool TwoSite=false,class Operation>
unsigned on_self_tail(void* opaque,unsigned target,Operation operation) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (target>=frame.slots.size() ||
            (TwoSite ? frame.failure_slot!=laxis::native::verified_two_site_tail_marker :
             (frame.failure_slot!=laxis::native::self_tail_frame_marker &&
              frame.failure_slot!=laxis::native::verified_call_frame_marker)) || !frame.runtime)
            throw lisp::Error("invalid native self-tail activation");
        auto& self=static_cast<laxis::native::SelfTailFrame&>(frame);
        if constexpr (TwoSite) {
            auto& tail=static_cast<laxis::native::TwoSiteTailFrame&>(self);
            if (target!=tail.first && target!=tail.second) throw lisp::Error("invalid native self-tail site");
            operation(tail);
        } else operation(self);
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
void require_tail_owner(laxis::native::SelfTailFrame& self) {
    if (!self.owner) throw lisp::Error("invalid native self-tail owner");
    auto& root=lisp::NativePairTraceAccess::top_level(*self.runtime);
    const auto bound=root.bindings.find(self.owner->debug_name);
    const auto* function=bound==root.bindings.end() ? nullptr
        : std::get_if<std::shared_ptr<lisp::Function>>(&bound->second.data);
    if (!function || function->get()!=self.owner || self.owner->replacement || !self.owner->native
        || self.owner->macro || self.owner->operative || self.owner->symbol_macro)
        throw lisp::Error("compiled self-tail requires its live native binding");
}
void rebind_tail_arguments(laxis::native::SelfTailFrame& self,const unsigned char* slots,unsigned count) {
    if (!self.owner || !slots || !count || count!=self.owner->params.size() ||
        count>laxis::native::self_tail_max_arguments)
        throw lisp::Error("invalid native self-tail site");
    std::array<lisp::Value,laxis::native::self_tail_max_arguments> arguments;
    for (unsigned i=0;i<count;++i) {
        const auto& value=input(self.slots,slots[i]);
        const auto* callable=std::get_if<std::shared_ptr<lisp::Function>>(&value.data);
        if (callable && *callable && (*callable)->symbol_macro)
            throw lisp::Error("symbol macro arguments are outside managed native compilation");
        arguments[i]=value;
    }
    // Some new operands refer to old parameter slots, so none may be overwritten early.
    for (unsigned i=0;i<count;++i) self.slots[i]=std::move(arguments[i]);
}
}
extern "C" unsigned laxis_rt_require_self_tail_v1(void* opaque,unsigned target) noexcept {
    return on_self_tail(opaque,target,require_tail_owner);
}
extern "C" unsigned laxis_rt_tail_rebind_v1(void* opaque,unsigned target,const unsigned char* slots,unsigned count) noexcept {
    return on_self_tail(opaque,target,[=](auto& self) {
        if (self.successful_edges && self.edge_site!=target) throw lisp::Error("invalid native self-tail site");
        rebind_tail_arguments(self,slots,count);
        self.edge_site=target;
        ++self.successful_edges;
    });
}
unsigned laxis::native::require_two_site_tail(void* opaque,unsigned target) noexcept {
    return on_self_tail<true>(opaque,target,require_tail_owner);
}
unsigned laxis::native::require_two_site_tail_let(void* opaque,unsigned target) noexcept {
    if (target!=tail_let_guard_site) return require_two_site_tail(opaque,target);
    auto& frame=*static_cast<Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if (frame.failure_slot!=verified_two_site_tail_marker || !frame.runtime)
            throw lisp::Error("invalid native tail let activation");
        const auto& tail=static_cast<TwoSiteTailFrame&>(frame);
        if (tail.edge_site!=frame.slots.size()) throw lisp::Error("invalid native tail let site");
        lisp::native_pair::require_managed_let_syntax(top_level(opaque));
        return 0;
    } catch (...) {
        // The single let occupies the structural index after all value slots.
        frame.failure_slot=static_cast<unsigned>(frame.slots.size());
        frame.failure=std::current_exception();
        return 1;
    }
}
unsigned laxis::native::rebind_two_site_tail(void* opaque,unsigned target,const unsigned char* slots,unsigned count) noexcept {
    return on_self_tail<true>(opaque,target,[=](auto& self) {
        rebind_tail_arguments(self,slots,count);
        self.history=(self.history<<1)|(target==self.second);
        ++self.successful_edges;
    });
}
namespace {
using lisp::NativePairTraceAccess;
using laxis::native::CrossCallFrame;
using laxis::native::InitializerCallFrame;

template<class Operation>
unsigned on_multicall(void* opaque,unsigned target,unsigned arity,Operation operation) noexcept {
    return place(opaque,target,[&](auto) -> lisp::Value {
        const auto& base=*static_cast<laxis::native::Frame*>(opaque);
        if (base.failure_slot!=laxis::native::verified_multicall_frame_marker &&
            base.failure_slot!=laxis::native::verified_owned_predicate_frame_marker &&
            base.failure_slot!=laxis::native::verified_live_nested_class_frame_marker)
            throw lisp::Error("invalid verified native multi-call frame");
        auto& call=*static_cast<laxis::native::MultiCallFrame*>(opaque);
        if (!call.runtime || !call.diagnostic_env || target>=call.slots.size() ||
            !arity || arity>laxis::native::self_tail_max_arguments)
            throw lisp::Error("invalid verified native multi-call context");
        const auto site=std::find_if(call.calls.begin(),call.calls.end(),
                                    [=](const auto& entry) { return entry.slot==target; });
        if (site==call.calls.end() || site->arity!=arity || site->path.empty())
            throw lisp::Error("invalid verified native multi-call site");
        NativePairTraceAccess::require_native_context(*call.runtime);
        bool entered=false;
        try { return operation(call,*site,entered); }
        catch (...) {
            if (entered) throw;
            NativePairTraceAccess::raise_native_multicall(*call.runtime,*call.diagnostic_env,site->path,
                                                          std::current_exception());
        }
    });
}
bool is_initializer(const CrossCallFrame& call) {
    return call.failure_slot==laxis::native::verified_initializer_frame_marker;
}

void enter_terminal_expression(CrossCallFrame& call) {
    auto& runtime=*call.runtime;
    if (call.successful_edges) {
        NativePairTraceAccess::repeat_native_tail(runtime,*call.owner,*call.self_edge,call.successful_edges);
        call.successful_edges=0;
    }
    NativePairTraceAccess::native_failure_expression(runtime,*call.call_site);
}
lisp::Value resolve_verified(const CrossCallFrame& call,unsigned arity) {
    const auto head=lisp::car(*call.call_site);
    const auto& name=lisp::symbol(head);
    auto& root=NativePairTraceAccess::top_level(*call.runtime);
    auto value=root.get(name);
    const auto* fn=std::get_if<std::shared_ptr<lisp::Function>>(&value.data);
    if (!fn || !*fn || (*fn)->debug_name!=name ||
        !lisp::is_verified_untyped_pair_rank_below(**fn,root,arity,call.import_rank))
        throw lisp::Error("compiled call requires verified native binding: "+name);
    return value;
}
template<class Operation>
unsigned on_verified_call(void* opaque,unsigned target,Operation operation) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        if ((frame.failure_slot!=laxis::native::verified_call_frame_marker &&
             frame.failure_slot!=laxis::native::verified_initializer_frame_marker) || !frame.runtime)
            throw lisp::Error("invalid verified native call context");
        auto& call=static_cast<CrossCallFrame&>(frame);
        if (!call.owner || !call.call_site || !call.diagnostic_env || target!=call.call_slot ||
            target>=frame.slots.size() || (call.successful_edges && !call.self_edge))
            throw lisp::Error("invalid verified native call site");
        if (is_initializer(call) && !static_cast<const InitializerCallFrame&>(call).enclosing_let)
            throw lisp::Error("invalid verified native initializer site");
        NativePairTraceAccess::require_native_context(*call.runtime);
        bool entered=false;
        try {
            operation(call,entered);
        } catch (...) {
            if (is_initializer(call)) {
                if (entered) throw;
                NativePairTraceAccess::raise_native_initializer(*call.runtime,*call.diagnostic_env,
                    *static_cast<const InitializerCallFrame&>(call).enclosing_let,*call.call_site,
                    std::current_exception());
            }
            if (!entered) enter_terminal_expression(call);
            NativePairTraceAccess::raise_native_terminal(*call.runtime,*call.diagnostic_env,std::current_exception());
        }
        return 0;
    } catch (...) {
        frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
lisp::Value invoke_captured(CrossCallFrame& call,bool& entered,const lisp::Function& fn,
                             const lisp::List& arguments) {
    if (is_initializer(call)) {
        entered=true;
        return NativePairTraceAccess::invoke_native_initializer(*call.runtime,*call.diagnostic_env,
            *static_cast<const InitializerCallFrame&>(call).enclosing_let,*call.call_site,fn,arguments);
    }
    enter_terminal_expression(call);
    entered=true;
    return NativePairTraceAccess::invoke_native_terminal(
        *call.runtime,*call.diagnostic_env,*call.call_site,fn,arguments);
}
}
namespace {
template<class Operation>
unsigned on_local_predicate(void* opaque,unsigned target,Operation operation) noexcept {
    return place(opaque,target,[&](auto slots) -> lisp::Value {
        const auto& base=*static_cast<laxis::native::Frame*>(opaque);
        // This frame role shares the verified-call marker for the old
        // self-tail thunks, but only its private table can dispatch here.
        if (base.failure_slot!=laxis::native::verified_call_frame_marker)
            throw lisp::Error("invalid verified predicate frame");
        auto& call=*static_cast<laxis::native::LocalPredicateFrame*>(opaque);
        if (!call.runtime || !call.owner || !call.diagnostic_env || !call.self_edge ||
            call.predicate_path.empty() || target!=call.call_slot || target>=slots.size())
            throw lisp::Error("invalid verified predicate call site");
        auto& rt=*call.runtime;
        NativePairTraceAccess::require_native_context(rt);
        const auto restore_tail=[&] {
            if (!call.successful_edges) return;
            NativePairTraceAccess::repeat_native_tail(rt,*call.owner,*call.self_edge,call.successful_edges);
            call.successful_edges=0;
        };
        bool entered=false;
        try { return operation(call,slots,restore_tail,entered); }
        catch (...) {
            if (entered) throw;
            restore_tail();
            NativePairTraceAccess::raise_native_multicall(rt,*call.diagnostic_env,call.predicate_path,
                                                           std::current_exception());
        }
    });
}
}
extern "C" unsigned laxis_rt_capture_verified_local_predicate_v1(void* opaque,unsigned target,unsigned source) noexcept {
    return on_local_predicate(opaque,target,[=](auto&,auto slots,auto&,bool&) {
        if (source!=0) throw lisp::Error("invalid verified predicate operator slot");
        const auto& value=input(slots,source);
        const auto* binding=std::get_if<std::shared_ptr<lisp::Function>>(&value.data);
        if (binding && *binding && ((*binding)->macro || (*binding)->operative || (*binding)->symbol_macro))
            throw lisp::Error("compiled predicate call cannot invoke an interpreted transformer");
        return value;
    });
}
extern "C" unsigned laxis_rt_invoke_verified_local_predicate_v1(void* opaque,unsigned target,unsigned operand) noexcept {
    return on_local_predicate(opaque,target,[=](auto& call,auto slots,auto& restore_tail,bool& entered) -> lisp::Value {
        auto& rt=*call.runtime;
        auto& env=*call.diagnostic_env;
        const auto* binding=std::get_if<std::shared_ptr<lisp::Function>>(&input(slots,target).data);
        if (!binding || !*binding) throw lisp::TypedError(":type-error","expected function");
        const auto& fn=**binding;
        const auto& root=NativePairTraceAccess::top_level(rt);
        // Studio passes this exact pure platform predicate to sequence-all?.
        // Neither another checked host operation nor a Lisp replacement
        // inherits its authority, even when it uses the same symbol name.
        const bool studio_text=fn.debug_name=="host-text?" &&
            root.get("host-text?")==input(slots,target) &&
            lisp::native_pair::canonical_checked_host(root,"host-text?");
        const bool canonical=studio_text || lisp::native_pair::is_canonical_collection_callback(fn,1);
        if (!canonical && fn.params.size()!=1 && lisp::is_verified_pair_callable(fn,root)) {
            restore_tail();
            entered=true;
            NativePairTraceAccess::raise_native_callback_arity(rt,env,call.predicate_path,fn,1);
        }
        if (!canonical && !lisp::is_verified_untyped_unary_pair_callable(fn,root))
            throw lisp::Error("compiled predicate call requires verified native unary leaf");
        const auto& value=input(slots,operand);
        restore_tail();
        entered=true;
        return NativePairTraceAccess::invoke_native_multicall(rt,env,call.predicate_path,fn,lisp::List{value});
    });
}
extern "C" unsigned laxis_rt_invoke_verified_local_nullary_v1(void* opaque,unsigned target,unsigned source) noexcept {
    return place(opaque,target,[=](auto slots) -> lisp::Value {
        const auto& base=*static_cast<laxis::native::Frame*>(opaque);
        if (base.failure_slot!=laxis::native::verified_local_nullary_frame_marker)
            throw lisp::Error("invalid verified native local-call frame");
        auto& call=*static_cast<laxis::native::CrossCallFrame*>(opaque);
        if (!call.runtime || !call.diagnostic_env || !call.call_site ||
            source>=slots.size() || source+1!=target ||
            target!=call.call_slot || target>=slots.size())
            throw lisp::Error("invalid verified native local-call site");
        auto& rt=*call.runtime;
        auto& env=*call.diagnostic_env;
        NativePairTraceAccess::require_native_context(rt);
        NativePairTraceAccess::native_failure_expression(rt,*call.call_site);
        try {
            const auto* binding=std::get_if<std::shared_ptr<lisp::Function>>(&input(slots,source).data);
            if (!binding || !*binding) throw lisp::TypedError(":type-error","expected function");
            const auto& fn=**binding;
            const auto& root=NativePairTraceAccess::top_level(rt);
            if (lisp::is_verified_pair_callable(fn,root) && !fn.params.empty()) {
                NativePairTraceAccess::enter_native_call(rt,fn,*call.call_site);
                throw lisp::TypedError(":arity-error","incorrect argument count",lisp::List{
                    lisp::Symbol{"expected"},std::int64_t(fn.params.size()),lisp::Symbol{"actual"},std::int64_t(0)});
            }
            if (!lisp::is_verified_nullary_pair_leaf_callable(fn,root))
                throw lisp::Error("compiled local call requires verified native nullary leaf");
            return NativePairTraceAccess::invoke_native_terminal(rt,env,*call.call_site,fn,lisp::List{});
        } catch (...) {
            NativePairTraceAccess::raise_native_terminal(rt,env,std::current_exception());
        }
    });
}
extern "C" unsigned laxis_rt_invoke_verified_v1(void* opaque,unsigned target,unsigned source) noexcept {
    return on_verified_call(opaque,target,[=](auto& call,bool& entered) {
        if (source>=call.owner->params.size()) throw lisp::Error("invalid verified native argument site");
        const auto verified=resolve_verified(call,1);
        const auto& fn=*std::get<std::shared_ptr<lisp::Function>>(verified.data);
        call.slots[target]=invoke_captured(call,entered,fn,lisp::List{input(call.slots,source)});
    });
}
extern "C" unsigned laxis_rt_capture_verified_multicall_v1(void* opaque,unsigned target,unsigned count) noexcept {
    return on_multicall(opaque,target,count,[count](auto& call,const auto& site,bool&) {
        const auto head=lisp::car(site.path.back());
        const auto& name=lisp::symbol(head);
        auto& root=NativePairTraceAccess::top_level(*call.runtime);
        auto value=root.get(name);
        const auto* fn=std::get_if<std::shared_ptr<lisp::Function>>(&value.data);
        if (name=="make-promise" && count==1 && lisp::is_sequence_lazy_promise_site(*call.owner,site.path.back())) {
            if (NativePairTraceAccess::has_call_transformer(*call.runtime,root,site.path.back()))
                throw lisp::Error("compiled lazy-list refuses active make-promise transformer");
            (void)NativePairTraceAccess::link_bundled_promise_constructor(*call.runtime);
            return value;
        }
        if (!fn || !*fn || (*fn)->debug_name!=name ||
            !lisp::is_verified_untyped_pair_rank_below(**fn,root,count,call.import_rank))
            throw lisp::Error("compiled call requires verified native binding: "+name);
        return value;
    });
}
namespace {
bool verified_argument_count(const CrossCallFrame& call,unsigned count) noexcept {
    return (count>=2 || (count==1 && is_initializer(call))) &&
           count<=laxis::native::self_tail_max_arguments;
}
}
extern "C" unsigned laxis_rt_capture_verified_args_v1(void* opaque,unsigned target,unsigned count) noexcept {
    return on_verified_call(opaque,target,[=](auto& call,bool&) {
        if (!verified_argument_count(call,count))
            throw lisp::Error("invalid verified native argument count");
        // Resolve before any operand. Only the result slot is used to hold
        // this callable; the caller's live trace is untouched on success.
        if (count==2 && lisp::is_sequence_map_leaf_site(*call.owner,*call.call_site)) {
            auto& root=NativePairTraceAccess::top_level(*call.runtime);
            if (!lisp::native_pair::canonical_map(root) ||
                NativePairTraceAccess::has_call_transformer(*call.runtime,root,*call.call_site))
                throw lisp::Error("compiled map requires canonical map binding");
            call.slots[target]=root.get("map");
        } else call.slots[target]=resolve_verified(call,count);
    });
}
extern "C" unsigned laxis_rt_invoke_verified_multicall_v1(void* opaque,unsigned target,
                                                      const unsigned char* sources,unsigned count) noexcept {
    return on_multicall(opaque,target,count,[=](auto& call,const auto& site,bool& entered) {
        if (!sources) throw lisp::Error("invalid verified native argument sites");
        const auto* captured=std::get_if<std::shared_ptr<lisp::Function>>(&call.slots[target].data);
        if (!captured || !*captured || (*captured)->params.size()!=count)
            throw lisp::Error("invalid captured verified native function");
        lisp::List arguments;
        arguments.reserve(count);
        for (unsigned i=0;i<count;++i) arguments.push_back(input(call.slots,sources[i]));
        entered=true;
        if (count==1 && lisp::is_sequence_lazy_promise_site(*call.owner,site.path.back())) {
            const auto native=NativePairTraceAccess::link_bundled_promise_constructor(*call.runtime);
            return NativePairTraceAccess::invoke_scoped_native_multicall(*call.runtime,*call.diagnostic_env,
                                                                       site.path,**captured,native,arguments);
        }
        return NativePairTraceAccess::invoke_native_multicall(*call.runtime,*call.diagnostic_env,
                                                                site.path,**captured,arguments);
    });
}
extern "C" unsigned laxis_rt_invoke_verified_args_v1(void* opaque,unsigned target,
                                                      const unsigned char* sources,unsigned count) noexcept {
    return on_verified_call(opaque,target,[=](auto& call,bool& entered) {
        if (!sources || !verified_argument_count(call,count))
            throw lisp::Error("invalid verified native argument sites");
        const auto* captured=std::get_if<std::shared_ptr<lisp::Function>>(&call.slots[target].data);
        if (!captured || !*captured) throw lisp::Error("invalid captured verified native function");
        lisp::List arguments;
        arguments.reserve(count);
        for (unsigned i=0;i<count;++i) arguments.push_back(input(call.slots,sources[i]));
        if (count==2 && lisp::is_sequence_map_leaf_site(*call.owner,*call.call_site)) {
            auto& root=NativePairTraceAccess::top_level(*call.runtime);
            const auto* callback=std::get_if<std::shared_ptr<lisp::Function>>(&arguments[0].data);
            if (!callback || !*callback || !lisp::is_verified_untyped_unary_pair_callable(**callback,root))
                throw lisp::Error("compiled map requires verified native unary callback");
            entered=true;
            call.slots[target]=NativePairTraceAccess::map_native_unary(*call.runtime,*call.diagnostic_env,
                {call.call_site,1},**captured,arguments[0],arguments[1],true);
            return;
        }
        if ((*captured)->params.size()!=count) throw lisp::Error("invalid captured verified native function");
        call.slots[target]=invoke_captured(call,entered,**captured,arguments);
    });
}
extern "C" unsigned laxis_rt_require_named_let_v1(void* opaque) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        lisp::native_pair::require_managed_let_syntax(top_level(opaque));
        return 0;
    } catch (...) {
        frame.failure=std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_require_named_cond_v1(void* opaque) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        lisp::native_pair::require_managed_cond_syntax(top_level(opaque));
        return 0;
    } catch (...) {
        frame.failure=std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_require_named_do_v1(void* opaque) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        lisp::native_pair::require_managed_do_syntax(top_level(opaque));
        return 0;
    } catch (...) {
        frame.failure=std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_require_scoped_loop_v1(void* opaque, unsigned dependencies) noexcept {
    auto& frame = *static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        const auto& root=top_level(opaque);
        // Both forms have live transformer dispatch; the sole set target is a local i64.
        for (const auto* name : {"let","loop"}) {
            const auto binding=root.bindings.find(name);
            if (binding==root.bindings.end()) continue;
            const auto* fn=std::get_if<std::shared_ptr<lisp::Function>>(&binding->second.data);
            if (fn && *fn && ((*fn)->macro || (*fn)->operative) && !(*fn)->symbol_macro)
                throw lisp::Error("compiled loop requires unshadowed let and loop syntax");
        }
        if (!lisp::native_pair::bindings_match(root,dependencies))
            throw lisp::Error("compiled loop requires canonical primitive bindings");
        return 0;
    } catch (...) {
        frame.failure = std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_guarded_unit_predicate_v1(void* frame, unsigned target, unsigned result) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_unit_predicate(top_level(frame)))
            throw lisp::Error("compiled unit? requires canonical predicate binding");
        return result != 0;
    });
}
extern "C" unsigned laxis_rt_guarded_at_constant_v1(void* frame,unsigned target,unsigned source,std::int64_t index) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        if (!lisp::native_pair::canonical_at(top_level(frame)))
            throw lisp::Error("compiled named at requires canonical at binding");
        if (source==laxis::native::guard_at_source) return lisp::Unit{};
        return lisp::native_pair::list_at(input(slots,source),lisp::Value(index));
    });
}
extern "C" unsigned laxis_rt_guarded_type_symbol_v1(void* frame, unsigned target, const char* name, unsigned length) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_type_of(top_level(frame)))
            throw lisp::Error("compiled type-of requires canonical type-of binding");
        return lisp::Symbol{std::string(name, length)};
    });
}
extern "C" unsigned laxis_rt_guarded_text_length_v1(void* frame, unsigned target, std::int64_t count) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_text_length(top_level(frame)))
            throw lisp::Error("compiled text-length requires canonical text-length binding");
        return count;
    });
}
extern "C" unsigned laxis_rt_guarded_at_v1(void* frame, unsigned target, std::int64_t value) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_at(top_level(frame)))
            throw lisp::Error("compiled at requires canonical at binding");
        return value;
    });
}
extern "C" unsigned laxis_rt_guarded_text_codepoint_length_v1(void* frame, unsigned target, std::int64_t count) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_text_codepoint_length(top_level(frame)))
            throw lisp::Error("compiled text-codepoint-length requires canonical text-codepoint-length binding");
        return count;
    });
}
extern "C" unsigned laxis_rt_guarded_text_grapheme_length_v1(void* frame, unsigned target, std::int64_t count) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_text_grapheme_length(top_level(frame)))
            throw lisp::Error("compiled text-grapheme-length requires canonical text-grapheme-length binding");
        return count;
    });
}
extern "C" unsigned laxis_rt_guarded_text_grapheme_slice_v1(void* frame, unsigned target, const char* bytes, unsigned length) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_text_grapheme_slice(top_level(frame)))
            throw lisp::Error("compiled text-grapheme-slice requires canonical text-grapheme-slice binding");
        if (length>laxis::native::managed_payload_limit) throw lisp::Error("managed native payload size limit");
        return lisp::Text{std::string(bytes,length)};
    });
}
extern "C" unsigned laxis_rt_guarded_codepoints_to_text_v1(void* frame, unsigned target, const char* bytes, unsigned length) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_codepoints_to_text(top_level(frame)))
            throw lisp::Error("compiled codepoints->text requires canonical codepoints->text binding");
        if (length>laxis::native::managed_payload_limit) throw lisp::Error("managed native payload size limit");
        return lisp::Text{std::string(bytes,length)};
    });
}
extern "C" unsigned laxis_rt_guarded_named_codepoints_to_text_v1(void* frame,unsigned target,unsigned source) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        if (source==laxis::native::named_codepoints_guard_source) {
            if (!lisp::native_pair::canonical_codepoints_to_text(top_level(frame)))
                throw lisp::Error("compiled codepoints->text requires canonical codepoints->text binding");
            return lisp::Unit{};
        }
        // Only a lexical read, canonical reverse or singleton list runs before conversion.
        return lisp::Text{lisp::native_pair::codepoints_to_text(input(slots,source))};
    });
}
lisp::Value lisp::NativePairTraceAccess::reduce_native_primitive(Runtime& rt,Environment& env,std::span<const Value> path,
                                 const Function& reducer,const List& input) {
    return with_native_call_path(rt,path,[&] {
        enter_native_call(rt,reducer,path.back());
        try {
            const auto* callback=std::get_if<std::shared_ptr<Function>>(&input.at(0).data);
            if (!callback || !*callback || !native_pair::is_canonical_collection_callback(**callback,2))
                throw Error("compiled reduce requires its original native primitive");
            return native_pair::reduce_using(input,[&](const List& values) {
                try { return (*callback)->native(rt,env,values); }
                catch (...) {
                    List call{input[0]};
                    for (const auto& value:values) {
                        if (std::holds_alternative<std::int64_t>(value.data) || std::holds_alternative<bool>(value.data))
                            call.push_back(value);
                        else call.emplace_back(List{Symbol{"quote"},value});
                    }
                    Value invocation(std::move(call));
                    invocation.origin=path.back().origin;
                    Runtime::TraceScope nested(rt);
                    nested.expression(invocation);
                    nested.enter(**callback,invocation);
                    raise_native_terminal(rt,env,std::current_exception());
                }
            });
        } catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
    });
}
lisp::Value lisp::NativePairTraceAccess::reduce_native_verified(Runtime& rt,Environment& env,
    std::span<const Value> path,const Function& reducer,const List& input) {
    return with_native_call_path(rt,path,[&] {
        enter_native_call(rt,reducer,path.back());
        try {
            const auto* callback=std::get_if<std::shared_ptr<Function>>(&input.at(0).data);
            if (!callback || !*callback || !is_verified_untyped_pair_callable(**callback,top_level(rt),2))
                throw Error("compiled reduce requires a verified native callback");
            return native_pair::reduce_using(input,[&](const List& values) {
                // Establish the interpreter's callback trace but enter the
                // authenticated ARM64 closure directly, never evaluate a call AST.
                List call{input[0]};
                for (const auto& value:values) {
                    if (std::holds_alternative<std::int64_t>(value.data) || std::holds_alternative<bool>(value.data))
                        call.push_back(value);
                    else call.emplace_back(List{Symbol{"quote"},value});
                }
                Value invocation(std::move(call));
                invocation.origin=path.back().origin;
                Runtime::TraceScope nested(rt);
                nested.expression(invocation);
                try { return invoke_native_terminal(rt,env,invocation,**callback,values); }
                catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
            });
        } catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
    });
}
lisp::Value lisp::NativePairTraceAccess::filter_native_unary(Runtime& rt,Environment& env,std::span<const Value> path,
                                                            const Value& callback,const Value& input) {
    const auto filter=std::get<std::shared_ptr<Function>>(top_level(rt).get("filter").data);
    return filter_native_unary(rt,env,path,*filter,callback,input);
}
lisp::Value lisp::NativePairTraceAccess::filter_native_unary(Runtime& rt,Environment& env,std::span<const Value> path,
        const Function& filter,const Value& callback,const Value& input) {
    const auto& form=path.back();
    const auto fn=std::get<std::shared_ptr<Function>>(callback.data);
    return with_native_call_path(rt,path,[&] {
        enter_native_call(rt,filter,form);
        try {
            return native_pair::filter_using(List{callback,input},[&](const List& args) {
                const auto& argument=args.front();
                const bool scalar=std::holds_alternative<std::int64_t>(argument.data) ||
                                  std::holds_alternative<bool>(argument.data);
                Value call(List{callback,scalar ? argument : Value(List{Symbol{"quote"},argument})});
                call.origin=form.origin;
                Runtime::TraceScope nested(rt);
                nested.expression(call);
                try { return invoke_native_terminal(rt,env,call,*fn,args); }
                catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
            });
        } catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
    });
}
lisp::Value lisp::NativePairTraceAccess::map_native_unary(Runtime& rt,Environment& env,
    std::span<const Value> path,const Function& map,const Value& callback,const Value& input,bool trace_callback) {
    const auto& fn=*std::get<std::shared_ptr<Function>>(callback.data);
    return with_native_call_path(rt,path,[&] {
        enter_native_call(rt,map,path.back());
        try {
            return native_pair::map_using(List{callback,input},[&](const List& args) {
                if (trace_callback) {
                    const auto& arg=args.front();
                    Value operand=std::holds_alternative<std::int64_t>(arg.data) ||
                        std::holds_alternative<bool>(arg.data) ? arg : Value(List{Symbol{"quote"},arg});
                    Value invocation(List{callback,std::move(operand)});
                    invocation.origin=path.back().origin;
                    Runtime::TraceScope nested(rt);
                    nested.expression(invocation);
                    try { return invoke_native_terminal(rt,env,invocation,fn,args); }
                    catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
                }
                try { return fn.native(rt,env,args); }
                catch (...) {
                    // Mirror Runtime::invoke's trace without evaluating its synthetic call.
                    // Ordinary successful elements neither allocate that call nor add trace frames.
                    const auto& arg=args.front();
                    Value operand=std::holds_alternative<std::int64_t>(arg.data) ||
                        std::holds_alternative<bool>(arg.data) ? arg : Value(List{Symbol{"quote"},arg});
                    Value invocation(List{callback,std::move(operand)});
                    invocation.origin=path.back().origin;
                    Runtime::TraceScope nested(rt);
                    nested.expression(invocation);
                    nested.enter(fn,invocation);
                    raise_native_terminal(rt,env,std::current_exception());
                }
            });
        } catch (...) {
            raise_native_terminal(rt,env,std::current_exception());
        }
    });
}
lisp::Value lisp::NativePairTraceAccess::map_native_unary(Runtime& rt,Environment& env,const Value& outer,
                                       const Value& map,const Value& callback,const Value& input) {
        const std::array path{outer,map};
        return map_native_unary(rt,env,path,callback,input);
}
lisp::Value lisp::NativePairTraceAccess::map_native_unary(Runtime& rt,Environment& env,std::span<const Value> path,
                                       const Value& callback,const Value& input) {
        const auto& map=path.back();
        const auto map_fn=std::get<std::shared_ptr<Function>>(top_level(rt).get("map").data);
        const auto fn=std::get<std::shared_ptr<Function>>(callback.data);
        return with_native_call_path(rt,path,[&] {
            enter_native_call(rt,*map_fn,map);
            try {
                return native_pair::map_using(List{callback,input},[&](const List& args) {
                    // Match Runtime::invoke's call origin and argument shape
                    // without creating an interpreted invocation.
                    Value invocation(List{callback,args.front()});
                    invocation.origin=map.origin;
                    Runtime::TraceScope nested(rt);
                    nested.expression(invocation);
                    try {
                        return invoke_native_terminal(rt,env,invocation,*fn,args);
                    } catch (...) {
                        raise_native_terminal(rt,env,std::current_exception());
                    }
                });
            } catch (...) {
                raise_native_terminal(rt,env,std::current_exception());
            }
        });
    }
extern "C" unsigned laxis_rt_guarded_text_map_v1(void* opaque,unsigned target,unsigned operation,unsigned source) noexcept {
    return place(opaque,target,[=](auto slots) -> lisp::Value {
        using namespace lisp;
        using namespace laxis::native;
        const auto& base=*static_cast<Frame*>(opaque);
        if (base.failure_slot!=verified_text_map_frame_marker || !base.runtime)
            throw Error("invalid verified native text map frame");
        auto& frame=static_cast<TextMapFrame&>(*static_cast<Frame*>(opaque));
        auto& runtime=*frame.runtime;
        auto& root=top_level(opaque);
        switch (static_cast<TextMapStep>(operation)) {
        case TextMapStep::Capture: {
            if (target!=frame.arity+1) throw Error("invalid native map capture site");
            if (!native_pair::canonical_map(root))
                throw Error("compiled map requires canonical map binding");
            const auto callback=list(*frame.map)[1];
            if (NativePairTraceAccess::has_call_transformer(runtime,root,callback))
                throw Error("compiled map requires an ordinary native callback");
            auto binding=root.get(symbol(callback));
            const auto* fn=std::get_if<std::shared_ptr<Function>>(&binding.data);
            if (!fn || !*fn || (*fn)->debug_name!=symbol(callback) ||
                !is_verified_untyped_unary_pair_callable(**fn,root) ||
                !native_pair::bounded_codepoint_callback(**fn))
                throw Error("compiled map requires a verified native scalar callback");
            return binding;
        }
        case TextMapStep::Decode:
            if (target!=frame.arity || source>=frame.arity)
                throw Error("invalid native map decode site");
            if (!native_pair::canonical_text_to_codepoints(root))
                throw Error("compiled text->codepoints requires canonical text->codepoints binding");
            return native_pair::text_codepoint_list(input(slots,source));
        case TextMapStep::Map:
            if (target!=frame.arity+1 || source!=frame.arity)
                throw Error("invalid native map callback site");
            return NativePairTraceAccess::map_native_unary(runtime,*frame.diagnostic,*frame.outer,
                *frame.map,input(slots,target),input(slots,source));
        }
        throw Error("invalid native text map operation");
    });
}
extern "C" unsigned laxis_rt_guarded_text_to_codepoints_v1(void* frame, unsigned target, const unsigned char* bytes, unsigned length) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_text_to_codepoints(top_level(frame)))
            throw lisp::Error("compiled text->codepoints requires canonical text->codepoints binding");
        if (length>laxis::native::managed_payload_limit || length%4!=0)
            throw lisp::Error("invalid native codepoint literal payload");
        // Walk serialized scalars backwards, allocating exactly the fresh result spine.
        lisp::Value result=lisp::Nil{};
        for (auto i=length;i!=0;) {
            i-=4;
            const auto codepoint=std::int64_t(bytes[i]) | (std::int64_t(bytes[i+1])<<8)
                | (std::int64_t(bytes[i+2])<<16) | (std::int64_t(bytes[i+3])<<24);
            result=lisp::cons(codepoint,result);
        }
        return result;
    });
}
namespace {
template<lisp::native_pair::TextSliceKind Kind>
unsigned guarded_text_slice(void* frame, unsigned target, const char* bytes, unsigned length) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_text_slice(top_level(frame),Kind)) {
            if constexpr (Kind==lisp::native_pair::TextSliceKind::Bytes)
                throw lisp::Error("compiled text-slice requires canonical text-slice binding");
            else
                throw lisp::Error("compiled text-utf8-slice requires canonical text-utf8-slice binding");
        }
        if (length>laxis::native::managed_payload_limit) throw lisp::Error("managed native payload size limit");
        return lisp::Text{std::string(bytes,length)};
    });
}
}
extern "C" unsigned laxis_rt_guarded_text_slice_v1(void* frame, unsigned target, const char* bytes, unsigned length) noexcept {
    return guarded_text_slice<lisp::native_pair::TextSliceKind::Bytes>(frame,target,bytes,length);
}
extern "C" unsigned laxis_rt_guarded_text_utf8_slice_v1(void* frame, unsigned target, const char* bytes, unsigned length) noexcept {
    return guarded_text_slice<lisp::native_pair::TextSliceKind::Utf8>(frame,target,bytes,length);
}
extern "C" unsigned laxis_rt_guarded_text_valid_utf8_v1(void* frame, unsigned target, bool result) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_text_valid_utf8(top_level(frame)))
            throw lisp::Error("compiled text-valid-utf8? requires canonical text-valid-utf8? binding");
        return lisp::Value(result);
    });
}
extern "C" unsigned laxis_rt_guarded_text_codepoint_ref_v1(void* frame, unsigned target, std::int64_t result) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_text_codepoint_ref(top_level(frame)))
            throw lisp::Error("compiled text-codepoint-ref requires canonical text-codepoint-ref binding");
        return lisp::Value(result);
    });
}
extern "C" unsigned laxis_rt_guarded_text_codepoint_slice_v1(void* frame, unsigned target, const char* bytes, unsigned length) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_text_codepoint_slice(top_level(frame)))
            throw lisp::Error("compiled text-codepoint-slice requires canonical text-codepoint-slice binding");
        if (length>laxis::native::managed_payload_limit) throw lisp::Error("managed native payload size limit");
        return lisp::Text{std::string(bytes,length)};
    });
}
extern "C" unsigned laxis_rt_guarded_text_plus_v1(void* frame, unsigned target, const char* bytes, unsigned length) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        if (!lisp::native_pair::canonical_text_plus(top_level(frame)))
            throw lisp::Error("compiled text+ requires canonical text+ binding");
        if (length>laxis::native::managed_payload_limit) throw lisp::Error("managed native payload size limit");
        return lisp::Text{std::string(bytes,length)};
    });
}
extern "C" unsigned laxis_rt_guarded_array_size_v1(void* frame, unsigned target, std::int64_t value) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        const auto& env=top_level(frame);
        if (!lisp::native_pair::canonical_array_size(env))
            throw lisp::Error("compiled array-size requires canonical array-size binding");
        if (!lisp::native_pair::canonical_array(env))
            throw lisp::Error("compiled array-size requires canonical array binding");
        return value;
    });
}
extern "C" unsigned laxis_rt_guarded_sequence_projection_v1(void* frame, unsigned target, unsigned kind,
                                                            unsigned operation, unsigned from_list, std::int64_t value) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        const auto& env=top_level(frame);
        const auto collection=static_cast<ProjectedSequence>(kind);
        const auto projection=static_cast<SequenceProjection>(operation);
        SequenceBinding binding;
        switch (projection) {
            case SequenceProjection::List:
            case SequenceProjection::EmptyList: binding=SequenceBinding::ToList; break;
            case SequenceProjection::Predicate: binding=SequenceBinding::Predicate; break;
            case SequenceProjection::Size: binding=SequenceBinding::Size; break;
            default: throw lisp::Error("invalid native sequence projection");
        }
        if (!canonical_sequence_projection(env,collection,binding))
            throw lisp::Error("compiled sequence projection requires canonical observation binding");
        if (from_list>1 || !canonical_sequence_projection(env,collection,from_list?SequenceBinding::FromList:SequenceBinding::Construct))
            throw lisp::Error("compiled sequence projection requires canonical constructor binding");
        if (projection==SequenceProjection::EmptyList) return lisp::Nil{};
        if (projection==SequenceProjection::Predicate) return true;
        return value;
    });
}
extern "C" unsigned laxis_rt_guarded_tuple_v1(void* frame, unsigned target, unsigned operation,
                                                std::int64_t value, unsigned empty) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        const auto mode=static_cast<LiteralTuple>(operation);
        if (!canonical_literal_tuple(top_level(frame),mode))
            throw lisp::Error("compiled literal tuple requires canonical tuple bindings");
        if (mode==LiteralTuple::Predicate) return true;
        if (empty) return lisp::Nil{};
        return value;
    });
}
namespace {
void require_deque_calls(void* frame, unsigned outer, unsigned inner) {
    using namespace lisp::native_pair;
    const auto& env=top_level(frame);
    const auto op=static_cast<DequeCall>(outer);
    auto require=[&env](DequeCall call) {
        if (!canonical_deque_call(env,call)) throw lisp::Error(std::string("compiled deque expression requires canonical ")+deque_call_name(call)+" binding");
    };
    require(op);
    require(static_cast<DequeCall>(inner));
}
}
extern "C" unsigned laxis_rt_require_deque_calls_v1(void* opaque, unsigned outer, unsigned inner) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        require_deque_calls(opaque,outer,inner);
        return 0;
    } catch (...) {
        frame.failure=std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_guarded_deque_scalar_v1(void* frame, unsigned target, unsigned outer, unsigned inner, std::int64_t value) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        require_deque_calls(frame,outer,inner);
        if (outer==static_cast<unsigned>(lisp::native_pair::DequeCall::Size)) return value;
        return value!=0;
    });
}
extern "C" unsigned laxis_rt_guarded_queue_v1(void* frame, unsigned target, unsigned outer, unsigned constructor,
                                                    unsigned kind, std::int64_t value) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        using lisp::native_pair::QueueOperation;
        const auto& env=top_level(frame);
        if (!lisp::native_pair::canonical_queue(env,static_cast<QueueOperation>(outer))
            || !lisp::native_pair::canonical_queue(env,static_cast<QueueOperation>(constructor)))
            throw lisp::Error("compiled literal queue requires canonical bindings");
        switch (kind) {
            case 0: return lisp::Nil{};
            case 1: return value;
            case 2: return bool(value);
            default: throw lisp::Error("invalid native queue result kind");
        }
    });
}
extern "C" unsigned laxis_rt_guarded_literal_stack_v1(
    void* frame, unsigned target, unsigned outer, unsigned inner, std::int64_t value, unsigned empty) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        using lisp::native_pair::StackBinding;
        using lisp::native_pair::canonical_stack_binding;
        const auto& env=top_level(frame);
        const auto operation=static_cast<StackBinding>(outer);
        const auto constructor=static_cast<StackBinding>(inner);
        if (!canonical_stack_binding(env,operation) || !canonical_stack_binding(env,constructor))
            throw lisp::Error("compiled literal stack requires canonical bindings");
        if (operation==StackBinding::Predicate) return true;
        if (empty) return lisp::Nil{};
        return value;
    });
}
extern "C" unsigned laxis_rt_guarded_named_text_contains_v1(void* opaque,unsigned target,
                                                               unsigned haystack,unsigned needle) noexcept {
    return place(opaque,target,[=](auto slots) -> lisp::Value {
        using namespace lisp;
        using namespace lisp::native_pair;
        if (haystack==laxis::native::named_codepoints_guard_source) {
            if (!canonical_text_search(top_level(opaque),TextSearch::Contains))
                throw Error("compiled text-contains? requires canonical text-contains? binding");
            return Unit{};
        }
        const auto* text=std::get_if<Text>(&input(slots,haystack).data);
        const auto* key=std::get_if<Text>(&input(slots,needle).data);
        if (!text || !key) throw Error("expected text");
        return text_search_result(TextSearch::Contains,*text->storage,*key->storage)!=0;
    });
}
extern "C" unsigned laxis_rt_guarded_text_search_v1(void* frame, unsigned target, unsigned tag, std::int64_t result) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        const auto operation=static_cast<TextSearch>(tag);
        const auto* name=text_search_name(operation);
        if (!canonical_text_search(top_level(frame),operation))
            throw lisp::Error(std::string("compiled ")+name+" requires canonical "+name+" binding");
        if (operation==TextSearch::Find) return result;
        return result!=0;
    });
}
namespace {
unsigned require_sorted_tree_bindings(void* opaque,unsigned required,unsigned aliases) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        using namespace lisp::native_pair;
        const auto& env=top_level(opaque);
        const auto count=static_cast<unsigned>(SortedDictionary::Count);
        if (!(required|aliases) || (required|aliases)>>count)
            throw lisp::Error("invalid native sorted-dictionary dependencies");
        const auto check=[&](unsigned bits,bool red_black_alias) {
            while (bits) {
                const auto index=std::countr_zero(bits);
                if (!canonical_sorted_dictionary(env,static_cast<SortedDictionary>(index),red_black_alias)) {
                    const auto* name=red_black_alias ? red_black_tree_names[index] : sorted_dictionary_names[index];
                    throw lisp::Error(std::string("compiled sorted-dictionary requires canonical ")+name+" binding");
                }
                bits&=bits-1;
            }
        };
        check(required,false);
        check(aliases,true);
        return 0;
    } catch (...) {
        frame.failure=std::current_exception();
        return 1;
    }
}}
extern "C" unsigned laxis_rt_require_sorted_dictionary_v1(void* opaque,unsigned required) noexcept {
    return require_sorted_tree_bindings(opaque,required,0);
}
extern "C" unsigned laxis_rt_require_red_black_tree_v1(void* opaque,unsigned required,unsigned aliases) noexcept {
    return require_sorted_tree_bindings(opaque,required,aliases);
}

extern "C" unsigned laxis_rt_guarded_array_ref_v1(void* frame, unsigned target, std::int64_t value) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        const auto& env=top_level(frame);
        if (!lisp::native_pair::canonical_array_ref(env))
            throw lisp::Error("compiled array-ref requires canonical array-ref binding");
        if (!lisp::native_pair::canonical_array(env))
            throw lisp::Error("compiled array-ref requires canonical array binding");
        return value;
    });
}
extern "C" unsigned laxis_rt_guarded_array_empty_v1(void* frame, unsigned target, unsigned value) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        const auto& env=top_level(frame);
        const auto* closure=lisp::native_pair::canonical_empty_predicate(env,"array-empty?","array-size");
        if (!closure)
            throw lisp::Error("compiled array-empty? requires canonical Lisp predicate and = binding");
        if (!lisp::native_pair::canonical_array(env))
            throw lisp::Error("compiled array-empty? requires canonical array binding");
        if (!lisp::native_pair::canonical_array_size(*closure))
            throw lisp::Error("compiled array-empty? requires canonical array-size binding in its closure");
        return value != 0;
    });
}
extern "C" unsigned laxis_rt_guarded_sequence_empty_v1(void* frame, unsigned target, unsigned kind, unsigned empty) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        if (!canonical_empty_sequence(top_level(frame),static_cast<EmptySequence>(kind)))
            throw lisp::Error("compiled emptiness requires canonical sequence bindings");
        return empty != 0;
    });
}
extern "C" unsigned laxis_rt_guarded_indexed_literal_v1(void* frame, unsigned target, unsigned tag, unsigned flags, std::int64_t value) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        const auto operation=static_cast<LiteralIndexed>(tag);
        const auto* name=literal_indexed_name(operation);
        const bool scalar=literal_indexed_is_scalar(operation);
        const auto& env=top_level(frame);
        if (!scalar && !canonical_literal_indexed_observer(env,operation))
            throw lisp::Error(std::string("compiled ")+name+" requires canonical list observer");
        if (!canonical_literal_indexed(env,operation))
            throw lisp::Error(std::string("compiled ")+name+" requires canonical operation binding");
        if (!canonical_literal_indexed_constructor(env,operation,(flags&1)!=0))
            throw lisp::Error(std::string("compiled ")+name+" requires canonical constructor");
        if (flags&2) return lisp::Nil{};
        return value;
    });
}
extern "C" unsigned laxis_rt_guarded_linear_v1(void* frame, unsigned target, unsigned operation,
                                                unsigned kind, std::int64_t value) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using namespace lisp::native_pair;
        if (!canonical_linear(top_level(frame),static_cast<LinearOperation>(operation)))
            throw lisp::Error("compiled literal sequence requires canonical bindings");
        switch (kind) {
        case 0: return lisp::Nil{};
        case 1: return value;
        case 2: return bool(value);
        default: throw lisp::Error("invalid native sequence result kind");
        }
    });
}
extern "C" unsigned laxis_rt_require_graph_v1(void* opaque,unsigned required) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        using namespace lisp::native_pair;
        const auto& env=top_level(opaque);
        if (!required || required>>static_cast<unsigned>(GraphCall::Count))
            throw lisp::Error("invalid native graph dependencies");
        while (required) {
            const auto operation=std::countr_zero(required);
            if (!canonical_graph_call(env,static_cast<GraphCall>(operation)))
                throw lisp::Error(std::string("compiled graph requires canonical ")+graph_call_names[operation]+" binding");
            required&=required-1;
        }
        return 0;
    } catch (...) {
        frame.failure=std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_guarded_named_dictionary_get_v1(void* frame,unsigned target,unsigned map,
                                                               unsigned key,unsigned fallback) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        using namespace lisp;
        using namespace lisp::native_pair;
        if (fallback==laxis::native::dictionary_contains_mode) {
            if (!canonical_dictionary_call(top_level(frame),DictionaryCall::Contains))
                throw Error("compiled dictionary-contains? requires canonical binding");
            return dictionary_contains(input(slots,map),input(slots,key));
        }
        if (!canonical_dictionary_call(top_level(frame),DictionaryCall::Get))
            throw Error("compiled dictionary-get requires canonical binding");
        if (map==laxis::native::dictionary_lookup_guard_map) return lisp::Unit{};
        return dictionary_get(input(slots,map),input(slots,key),
            fallback==laxis::native::no_dictionary_fallback ? nullptr : &input(slots,fallback));
    });
}
extern "C" unsigned laxis_rt_guarded_named_text_length_v1(void* frame,unsigned target,unsigned source) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        using namespace lisp::native_pair;
        if (!canonical_text_length(top_level(frame)))
            throw lisp::Error("compiled text-length requires canonical binding");
        return text_byte_length(input(slots,source));
    });
}
extern "C" unsigned laxis_rt_guarded_named_text_plus_v1(void* frame,unsigned target,unsigned left,
                                                           unsigned right) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        using namespace lisp::native_pair;
        const auto& lexical=top_level(frame);
        if (right==laxis::native::text_plus_apply_mode) {
            if (!canonical_forwarding_call(lexical,ForwardingCall::Apply))
                throw lisp::Error("compiled apply requires canonical apply binding");
            // Ordinary apply resolves its argument value before validating the list,
            // but does not enter the selected callable until the whole tail is proper.
            const auto target=lexical.get("text+");
            const auto arguments=lisp::list(input(slots,left));
            if (!std::holds_alternative<std::shared_ptr<lisp::Function>>(target.data) ||
                !canonical_text_plus(lexical))
                throw lisp::Error("compiled apply requires canonical text+ target");
            return text_plus_values(arguments);
        }
        if (!canonical_text_plus(lexical))
            throw lisp::Error("compiled text+ requires canonical binding");
        return text_plus_pair(input(slots,left),input(slots,right));
    });
}
extern "C" unsigned laxis_rt_guarded_pair_accessor_v1(void* frame,unsigned target,unsigned source,
                                                         unsigned operation) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        using namespace lisp;
        using namespace native_pair;
        if (operation>1) throw Error("invalid pair accessor");
        const auto primitive=operation ? Primitive::Cdr : Primitive::Car;
        if (!bindings_match(top_level(frame),mask(primitive)))
            throw Error(operation ? "compiled cdr requires canonical binding" : "compiled car requires canonical binding");
        const auto& value=input(slots,source);
        return operation ? cdr(value) : car(value);
    });
}
extern "C" unsigned laxis_rt_guarded_named_dictionary_from_pairs_v1(void* frame,unsigned target,unsigned source) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        using namespace lisp::native_pair;
        if (!canonical_dictionary_call(top_level(frame),DictionaryCall::FromPairs))
            throw lisp::Error("compiled dictionary-from-pairs requires canonical binding");
        if (source==laxis::native::dictionary_constructor_guard_source) return lisp::Unit{};
        return dictionary_from_pairs(input(slots,source));
    });
}
extern "C" unsigned laxis_rt_guarded_literal_dictionary_v1(
    void* frame,unsigned target,unsigned dependencies) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        const auto& env=top_level(frame);
        for (auto rest=dependencies;rest;rest>>=8) {
            const auto operation=static_cast<lisp::native_pair::DictionaryCall>(rest&255u);
            if (!lisp::native_pair::canonical_dictionary_call(env,operation))
                throw lisp::Error("compiled literal dictionary requires canonical bindings");
        }
        return lisp::Nil{};
    });
}
extern "C" unsigned laxis_rt_guarded_circular_v1(void* frame, unsigned target, unsigned outer,
                                                   unsigned edit, unsigned make, std::int64_t value,
                                                   unsigned nil) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using namespace lisp::native_pair;
        const auto& env=top_level(frame);
        const auto op=static_cast<CircularCall>(outer);
        const auto intermediate=static_cast<CircularCall>(edit);
        if (!canonical_circular_call(env,op)
            || (intermediate!=CircularCall::None && !canonical_circular_call(env,intermediate))
            || !canonical_circular_call(env,static_cast<CircularCall>(make)))
            throw lisp::Error("compiled circular-list requires canonical bindings");
        if (op==CircularCall::Predicate || op==CircularCall::Empty) return value!=0;
        if (nil) return lisp::Nil{};
        return value;
    });
}
extern "C" unsigned laxis_rt_guarded_doubly_list_v1(void* frame, unsigned target, unsigned outer,
                                                      unsigned edit, unsigned constructor,
                                                      std::int64_t value, unsigned empty) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        const auto& env=top_level(frame);
        for (auto call: {outer,edit,constructor})
            if (!canonical_doubly_list(env,static_cast<DoublyListCall>(call)))
                throw lisp::Error(std::string("compiled doubly-linked-list expression requires canonical ")
                    +doubly_list_name(static_cast<DoublyListCall>(call))+" binding");
        const auto op=static_cast<DoublyListCall>(outer);
        if (op==DoublyListCall::Predicate || op==DoublyListCall::Empty) return value!=0;
        if (empty) return lisp::Nil{};
        return value;
    });
}
extern "C" unsigned laxis_rt_guarded_named_sorted_set_v1(void* frame,unsigned target,unsigned operation,
                                                            unsigned set,unsigned key) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        using namespace lisp;
        using namespace lisp::native_pair;
        const auto op=static_cast<SortedSetOperation>(operation);
        if (op!=SortedSetOperation::Contains && op!=SortedSetOperation::Add)
            throw Error("invalid named sorted set operation");
        if (!canonical_sorted_set(top_level(frame),op))
            throw Error(op==SortedSetOperation::Contains ?
                "compiled sorted-set-contains? requires canonical binding" :
                "compiled sorted-set-add requires canonical binding");
        return op==SortedSetOperation::Contains ? sorted_set_contains(input(slots,set),input(slots,key))
                                                : sorted_set_add(input(slots,set),input(slots,key));
    });
}
extern "C" unsigned laxis_rt_guarded_sorted_set_v1(void* frame, unsigned target, unsigned projection,
    unsigned constructor,unsigned modifier,unsigned kind,std::int64_t value) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using namespace lisp::native_pair;
        using Op=SortedSetOperation;
        const auto& env=top_level(frame);
        if (!canonical_sorted_set(env,static_cast<Op>(projection))
            || (static_cast<Op>(modifier)!=Op::None && !canonical_sorted_set(env,static_cast<Op>(modifier)))
            || !canonical_sorted_set(env,static_cast<Op>(constructor)))
            throw lisp::Error("compiled literal sorted-set requires canonical bindings");
        switch (kind) {
        case 0: return lisp::Nil{};
        case 1: return value;
        case 2: return bool(value);
        default: throw lisp::Error("invalid native sorted-set result kind");
        }
    });
}
extern "C" unsigned laxis_rt_require_literal_heap_v1(void* opaque,unsigned required) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        using namespace lisp::native_pair;
        const auto& env=top_level(opaque);
        for(unsigned i=0;i<static_cast<unsigned>(LiteralHeap::Count);++i) {
            const auto operation=static_cast<LiteralHeap>(i);
            if ((required&heap_mask(operation)) && !canonical_literal_heap(env,operation))
                throw lisp::Error(std::string("compiled priority-queue requires canonical ")+literal_heap_names[i]+" binding");
        }
        return 0;
    } catch (...) {
        frame.failure=std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_require_literal_trie_v1(void* opaque,unsigned required) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        using namespace lisp::native_pair;
        const auto& env=top_level(opaque);
        for(unsigned i=0;i<static_cast<unsigned>(LiteralTrie::Count);++i) {
            const auto operation=static_cast<LiteralTrie>(i);
            if ((required&trie_mask(operation)) && !canonical_literal_trie(env,operation))
                throw lisp::Error(std::string("compiled trie requires canonical ")+literal_trie_names[i]+" binding");
        }
        return 0;
    } catch (...) {
        frame.failure=std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_guarded_text_line_scalar_v1(void* frame, unsigned target, unsigned operation,
                                                         std::int64_t value) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using namespace lisp::native_pair;
        const auto id=static_cast<TextLineOperation>(operation);
        const auto& env=top_level(frame);
        if (!canonical_text_line(env,id) || !canonical_text_line(env,TextLineOperation::Make))
            throw lisp::Error("compiled literal text line requires canonical bindings");
        if (id==TextLineOperation::Predicate) return bool(value);
        if (id==TextLineOperation::Count) return value;
        throw lisp::Error("invalid native text line scalar result");
    });
}
extern "C" unsigned laxis_rt_guarded_text_line_at_v1(void* frame,unsigned target,const char* bytes,
                                                     unsigned length) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using namespace lisp::native_pair;
        const auto& env=top_level(frame);
        if (!canonical_text_line(env,TextLineOperation::At) || !canonical_text_line(env,TextLineOperation::Make))
            throw lisp::Error("compiled literal text line requires canonical bindings");
        if (length>laxis::native::managed_payload_limit) throw lisp::Error("managed native payload size limit");
        return lisp::Text{std::string(bytes,length)};
    });
}
extern "C" unsigned laxis_rt_guarded_layout_scalar_v1(void* frame,unsigned target,unsigned operation,
                                                       std::int64_t value) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using namespace lisp::native_pair;
        const auto id=static_cast<LayoutScalar>(operation);
        if (!canonical_layout_scalar(top_level(frame),id))
            throw lisp::Error("compiled literal layout scalar requires canonical binding");
        if (id==LayoutScalar::CanvasPredicate || id==LayoutScalar::WindowPredicate || id==LayoutScalar::SocketPredicate)
            return bool(value);
        return value;
    });
}
extern "C" unsigned laxis_rt_guarded_ordinary_set_v1(void* frame, unsigned target, unsigned outer,
                                                        unsigned edit, unsigned constructor,
                                                        unsigned right_constructor, std::int64_t value,
                                                        unsigned empty) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        const auto& env=top_level(frame);
        for (auto call: {outer,edit,constructor,right_constructor})
            if (!canonical_ordinary_set(env,static_cast<OrdinarySetCall>(call)))
                throw lisp::Error(std::string("compiled set expression requires canonical ")
                    +ordinary_set_name(static_cast<OrdinarySetCall>(call))+" binding");
        using Op=OrdinarySetCall;
        const auto op=static_cast<Op>(outer);
        if (op==Op::Contains || op==Op::Predicate || op==Op::Empty || op==Op::Subset || op==Op::SubsetStep)
            return value!=0;
        if (empty) return lisp::Nil{};
        return value;
    });
}
extern "C" unsigned laxis_rt_guarded_literal_array_list_v1(
    void* frame,unsigned target,unsigned outer,unsigned inner,std::int64_t value,unsigned empty) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        using lisp::native_pair::ArrayListCall;
        using lisp::native_pair::canonical_array_list_call;
        const auto& env=top_level(frame);
        const auto operation=static_cast<ArrayListCall>(outer);
        if (!canonical_array_list_call(env,operation) ||
            !canonical_array_list_call(env,static_cast<ArrayListCall>(inner)))
            throw lisp::Error("compiled literal array-list requires canonical bindings");
        if (operation==ArrayListCall::Predicate) return true;
        if (empty) return lisp::Nil{};
        return value;
    });
}
extern "C" unsigned laxis_rt_scoped_array_list_call_v1(
    void* frame,unsigned target,const unsigned char* slots,unsigned count,unsigned call) noexcept {
    return place(frame,target,[=](auto values) -> lisp::Value {
        using lisp::native_pair::ArrayListCall;
        const auto operation=static_cast<ArrayListCall>(call);
        if (!lisp::native_pair::canonical_array_list_call(top_level(frame),operation))
            throw lisp::Error("compiled scoped array-list requires canonical binding");
        if (count>64) throw std::out_of_range("native array-list operand limit");
        lisp::List args;
        args.reserve(count);
        for (unsigned i=0;i<count;++i) args.push_back(input(values,slots[i]));
        // Execute the same native primitive as the interpreter's binding, not Lisp evaluation.
        return lisp::native_pair::native_array_list_call(operation,args);
    });
}
extern "C" unsigned laxis_rt_guarded_literal_sequence_v1(
    void* frame,unsigned target,unsigned operation,std::int64_t first,unsigned empty,unsigned dependency) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using namespace lisp::native_pair;
        const auto call=static_cast<LiteralSequenceCall>(operation);
        const auto& env=top_level(frame);
        if (!canonical_literal_sequence(env,call) || !bindings_match(env,dependency))
            throw lisp::Error(std::string("compiled literal sequence requires canonical ")+literal_sequence_name(call)+" binding and primitive dependencies");
        if (empty) return lisp::Nil{};
        return first;
    });
}
extern "C" unsigned laxis_rt_headless_canvas_v1(void* frame, unsigned target, const unsigned char* slots, unsigned count, unsigned tag) noexcept {
    return place(frame,target,[=](auto values) -> lisp::Value {
        using namespace lisp::native_pair;
        if (tag>=static_cast<unsigned>(HeadlessCanvas::Count) || count>6)
            throw lisp::Error("invalid native headless canvas operands");
        auto& rt=ordinary_runtime(frame);
        auto& env=lisp::NativePairTraceAccess::top_level(rt);
        const auto operation=static_cast<HeadlessCanvas>(tag);
        if (!canonical_headless_canvas(env,operation))
            throw lisp::Error(std::string("compiled canvas expression requires canonical ")+headless_canvas_names[tag]+" binding");
        lisp::List args;
        args.reserve(count);
        for(unsigned i=0;i<count;++i) args.push_back(input(values,slots[i]));
        return call_headless_canvas(rt,env,operation,args);
    });
}
extern "C" unsigned laxis_rt_require_condition_calls_v1(void* opaque, unsigned count,
                                                         const unsigned char* operations) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        using namespace lisp::native_pair;
        const auto& env=top_level(opaque);
        if (!count || count>static_cast<unsigned>(ConditionCall::Count)) throw lisp::Error("invalid native condition guard");
        for (unsigned i=0;i<count;++i) {
            const auto operation=static_cast<ConditionCall>(operations[i]);
            if (!canonical_condition_call(env,operation))
                throw lisp::Error(std::string("compiled condition expression requires canonical ")
                                  +condition_call_name(operation)+" binding");
        }
        return 0;
    } catch (...) {
        frame.failure=std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_guarded_raw_set_slot_v1(void* frame,unsigned target,unsigned object,unsigned key,unsigned replacement) noexcept {
    return place(frame,target,[=](auto slots)->lisp::Value {
        using namespace lisp::native_pair;
        auto& rt=ordinary_runtime(frame);
        auto& root=lisp::NativePairTraceAccess::top_level(rt);
        if (!canonical_object_call(root,ObjectCall::RawSetSlot))
            throw lisp::Error("compiled raw-set-slot requires canonical binding");
        return ObjectRawSlotWriteEntry{}(rt,root,{input(slots,object),input(slots,key),input(slots,replacement)});
    });
}
extern "C" unsigned laxis_rt_guarded_raw_slot_v1(void* frame,unsigned target,unsigned object,unsigned key) noexcept {
    return place(frame,target,[=](auto slots)->lisp::Value {
        using namespace lisp::native_pair;
        auto& rt=ordinary_runtime(frame);
        auto& root=lisp::NativePairTraceAccess::top_level(rt);
        if (!canonical_object_call(root,ObjectCall::RawSlot))
            throw lisp::Error("compiled raw-slot requires canonical binding");
        return ObjectRawSlotReadEntry{}(rt,root,{input(slots,object),input(slots,key)});
    });
}
extern "C" unsigned laxis_rt_condition_call_v1(void* frame, unsigned target, const unsigned char* indices,
                                               unsigned count, unsigned operation) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        std::array<const lisp::Value*,4> args{};
        if (count>args.size() || operation>=static_cast<unsigned>(lisp::native_pair::ConditionCall::Count))
            throw lisp::Error("invalid native condition operands");
        for (unsigned i=0;i<count;++i) args[i]=&input(slots,indices[i]);
        return lisp::native_pair::native_condition_call(static_cast<lisp::native_pair::ConditionCall>(operation),
                                                        {args.data(),count});
    });
}
extern "C" unsigned laxis_rt_guarded_virtual_clock_v1(void* frame, unsigned target, unsigned operation,
                                                        std::int64_t operand) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using namespace lisp::native_pair;
        auto& runtime=ordinary_runtime(frame);
        const auto mode=static_cast<VirtualClock>(operation);
        if (!canonical_virtual_clock(lisp::NativePairTraceAccess::top_level(runtime),mode))
            throw lisp::Error("compiled virtual clock requires canonical bindings and unshadowed sequencing");
        if (mode==VirtualClock::AdvanceRead) AdvanceTimeEntry::advance_without_timers(runtime,operand);
        if (mode==VirtualClock::RunRead) RunForTimeEntry::run_checked(runtime,operand);
        const auto time=ClockEntry::read(runtime);
        if (mode==VirtualClock::Equal) return lisp::numeric_equal(time,operand);
        return time;
    });
}
extern "C" unsigned laxis_rt_shared_lazy_literal_v1(void* frame,unsigned target,unsigned source) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        const auto& env=top_level(frame);
        if (!lisp::native_pair::canonical_array_ref(env) || !lisp::native_pair::canonical_shared_lazy_array(env))
            throw lisp::Error("compiled literal shared-lazy-array requires canonical bindings");
        return lisp::native_pair::make_literal_shared_lazy_array(input(slots,source));
    });
}
extern "C" unsigned laxis_rt_shared_lazy_read_v1(void* frame,unsigned target,unsigned source,std::int64_t index) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        ordinary_runtime(frame);
        return lisp::native_pair::read_shared_lazy_array(input(slots,source),index);
    });
}
extern "C" unsigned laxis_rt_guarded_literal_read_v1(void* frame,unsigned target,unsigned operation,
                                                    const char* bytes,unsigned length) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using namespace lisp::native_pair;
        const auto id=static_cast<LiteralMeta>(operation);
        if (!canonical_literal_meta(top_level(frame),id))
            throw lisp::Error("compiled literal syntax requires canonical bindings");
        if (length>laxis::native::managed_payload_limit) throw lisp::Error("managed native payload size limit");
        using Op=LiteralMeta;
        const bool list_test=id==Op::ListLocation || id==Op::ListSourceMap;
        if (id!=Op::Read && id!=Op::Datum && id!=Op::Location && id!=Op::SourceMap && !list_test)
            throw lisp::Error("invalid native read projection");
        auto syntax=read_literal_syntax(std::string_view(bytes,length));
        // The metadata originates in this exact <read> invocation, not the
        // compilation frontend, and goes through the ordinary source accessors.
        if (id==Op::Read) return syntax;
        if (id==Op::Datum) return lisp::syntax_datum(syntax);
        auto metadata=syntax_metadata(id,syntax);
        if (list_test) return lisp::is_list(metadata);
        return metadata;
    });
}
extern "C" unsigned laxis_rt_guarded_literal_meta_value_v1(void* frame,unsigned target,unsigned operation,
                                                          std::int64_t value) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using namespace lisp::native_pair;
        const auto id=static_cast<LiteralMeta>(operation);
        auto& rt=ordinary_runtime(frame);
        if (!canonical_literal_meta(lisp::NativePairTraceAccess::top_level(rt),id))
            throw lisp::Error("compiled literal syntax requires canonical bindings");
        switch (id) {
        case LiteralMeta::SyntaxContext: return lisp::NativePairTraceAccess::current_syntax_context(rt);
        case LiteralMeta::SyntaxPredicate:
        case LiteralMeta::Contextual:
        case LiteralMeta::NotContextual: return bool(value);
        case LiteralMeta::FunctionPredicate:
            // Use the ordinary non-transformer closure allocation path, so heap
            // bookkeeping and collection are not silently elided.
            return function_value(lisp::NativePairTraceAccess::prepare_literal_lambda(rt,value));
        default: throw lisp::Error("invalid native syntax scalar projection");
        }
    });
}
extern "C" unsigned laxis_rt_guarded_literal_compile_time_v1(void* opaque,unsigned target,std::int64_t result) noexcept {
    return place(opaque,target,[=](auto)->lisp::Value {
        using namespace lisp::native_pair;
        if (!bindings_match(top_level(opaque),mask(Primitive::Add)))
            throw lisp::Error("compiled compile-time requires canonical + binding");
        return result;
    });
}
extern "C" unsigned laxis_rt_require_class_definition_v1(void* opaque) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        using namespace lisp::native_pair;
        const auto& env=top_level(opaque);
        for (const auto* name: {"do","defclass"}) {
            const auto binding=env.bindings.find(name);
            if (binding==env.bindings.end()) continue;
            const auto* fn=std::get_if<std::shared_ptr<lisp::Function>>(&binding->second.data);
            if (fn && *fn && ((*fn)->macro || (*fn)->operative) && !(*fn)->symbol_macro)
                throw lisp::Error("compiled class definition requires unshadowed do and defclass syntax");
        }
        return 0;
    } catch (...) {
        frame.failure=std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_require_object_let_v1(void* opaque) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        const auto& env=top_level(opaque);
        const auto binding=env.bindings.find("let");
        if (binding!=env.bindings.end()) {
            const auto* fn=std::get_if<std::shared_ptr<lisp::Function>>(&binding->second.data);
            if (fn && *fn && ((*fn)->macro || (*fn)->operative) && !(*fn)->symbol_macro)
                throw lisp::Error("compiled object expression requires unshadowed let syntax");
        }
        return 0;
    } catch (...) {
        frame.failure=std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_require_object_calls_v1(void* opaque,unsigned count,const unsigned char* operations) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        using namespace lisp::native_pair;
        const auto& env=top_level(opaque);
        if (!count || count>3) throw lisp::Error("invalid native object guard");
        for (unsigned i=0;i<count;++i) {
            const auto op=static_cast<ObjectCall>(operations[i]);
            if (!canonical_object_call(env,op))
                throw lisp::Error(std::string("compiled object expression requires canonical ")+object_call_name(op)+" binding");
        }
        return 0;
    } catch (...) {
        frame.failure=std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_object_call_v1(void* frame, unsigned target, const unsigned char* slots,
                                            unsigned count, unsigned operation) noexcept {
    return place(frame,target,[=](auto values) -> lisp::Value {
        using namespace lisp::native_pair;
        auto& rt=ordinary_runtime(frame);
        auto& env=lisp::NativePairTraceAccess::top_level(rt);
        const auto op=static_cast<ObjectCall>(operation);
        if (count>3) throw lisp::Error("invalid native object operands");
        lisp::List args;
        args.reserve(count);
        for (unsigned i=0;i<count;++i) args.push_back(input(values,slots[i]));
        return native_object_call(rt,env,op,args);
    });
}
extern "C" unsigned laxis_rt_fresh_sync_call_v1(
    void* frame,unsigned target,unsigned call,unsigned count,unsigned first,unsigned second) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        using lisp::native_pair::FreshSyncCall;
        auto& rt=ordinary_runtime(frame);
        auto& env=lisp::NativePairTraceAccess::top_level(rt);
        const auto operation=static_cast<FreshSyncCall>(call);
        if (!lisp::native_pair::canonical_fresh_sync_call(env,operation))
            throw lisp::Error("compiled fresh synchronization requires canonical binding");
        if (count==1) return lisp::native_pair::native_fresh_sync_call(operation,rt,env,{input(slots,first)});
        if (count==2) return lisp::native_pair::native_fresh_sync_call(operation,rt,env,{input(slots,first),input(slots,second)});
        throw std::out_of_range("invalid native fresh synchronization operand count");
    });
}
extern "C" unsigned laxis_rt_protected_region_v1(void* opaque,unsigned target,
    unsigned (*body)(void*),unsigned (*cleanup)(void*),bool attach_cause) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    auto run=[&](unsigned (*section)(void*)) {
        if (section(opaque)!=0 && !frame.failure) throw lisp::Error("invalid native protected region result");
    };
    try {
        auto& rt=ordinary_runtime(opaque);
        if (!body || !cleanup || target>=frame.slots.size()) throw lisp::Error("invalid native protected region");
        try { run(body); }
        catch (...) {
            frame.failure=std::current_exception();
            frame.failure_slot=target;
        }
        auto pending=std::exchange(frame.failure,{});
        auto pending_slot=std::exchange(frame.failure_slot,{});
        try {
            run(cleanup);
            if (frame.failure) std::rethrow_exception(frame.failure);
        } catch (...) {
            try { throw; }
            catch (const lisp::ConditionError& failure) {
                if (attach_cause) lisp::native_pair::rethrow_cleanup_condition(rt,failure,pending);
                throw;
            }
        }
        frame.failure=std::move(pending);
        frame.failure_slot=pending_slot;
        return frame.failure?1:0;
    } catch (...) {
        if (!frame.failure_slot) frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_guarded_keep_original_v1(void* frame,unsigned target) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        if (!lisp::native_pair::canonical_keep_original(top_level(frame)))
            throw lisp::Error("compiled keep-original requires canonical binding");
        return lisp::native_pair::keep_original();
    });
}
extern "C" unsigned laxis_rt_guarded_is_list_v1(void* frame,unsigned target,unsigned source) noexcept {
    return place(frame,target,[=](auto slots)->lisp::Value {
        using namespace lisp::native_pair;
        if (!bindings_match(top_level(frame),mask(Primitive::IsList)))
            throw lisp::Error("compiled condition trace predicate requires canonical list? binding");
        return lisp::is_list(input(slots,source));
    });
}
extern "C" unsigned laxis_rt_parallel_arithmetic_v1(void* frame,unsigned target,const char* data,unsigned size,
                                                        laxis_native_parallel_entry_v1 first,laxis_native_parallel_entry_v1 second) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using lisp::NativePairTraceAccess;
        if (!data || size!=34) throw lisp::Error("invalid compiled parallel operands");
        auto& rt=ordinary_runtime(frame);
        const auto word=[&](unsigned offset) {
            std::uint64_t bits=0;
            for (unsigned i=0;i<8;++i) bits|=std::uint64_t(static_cast<unsigned char>(data[offset+i]))<<(i*8);
            return std::bit_cast<std::int64_t>(bits);
        };
        const NativePairTraceAccess::ParallelArithmeticBranch branches[]{
            {data[0],word(1),word(9),first},{data[17],word(18),word(26),second}
        };
        return NativePairTraceAccess::run_parallel_arithmetic(rt,NativePairTraceAccess::top_level(rt),branches);
    });
}
extern "C" unsigned laxis_rt_checked_module_call_v1(void* opaque,unsigned target,const char* data,
                                                    unsigned length) noexcept {
    return place(opaque,target,[=](auto) {
        using namespace lisp;
        if (length>laxis::native::checked_module_payload_limit) throw Error("checked native module call payload limit");
        auto request=read_one(std::string(data,length));
        auto& rt=ordinary_runtime(opaque);
        return NativePairTraceAccess::load_and_call_checked_native_module(rt,request);
    });
}
extern "C" unsigned laxis_rt_load_checked_source_v1(void* opaque,unsigned target,const char* name,
                                                     unsigned length) noexcept {
    return place(opaque,target,[=](auto) {
        using namespace lisp;
        if (length>128) throw Error("compiled source load requires a local .lxs filename");
        auto& rt=ordinary_runtime(opaque);
        auto& env=NativePairTraceAccess::top_level(rt);
        const auto path=Value(std::string(name,length));
        if (NativePairTraceAccess::has_call_transformer(rt,env,Value(List{Symbol{"load"},path})))
            throw Error("compiled source load refuses active load transformer");
        return load_checked_native_source(rt,path);
    });
}
extern "C" unsigned laxis_rt_runtime_observation_v1(void* frame,unsigned target,const unsigned char* slots,unsigned count,unsigned tag,unsigned deps) noexcept {
    return place(frame,target,[=](auto values) -> lisp::Value {
        using namespace lisp::native_pair;
        if (tag>=static_cast<unsigned>(RuntimeObservation::Count) || count>2)
            throw lisp::Error("invalid native runtime observation operands");
        auto& rt=ordinary_runtime(frame);
        auto& env=lisp::NativePairTraceAccess::top_level(rt);
        const auto operation=static_cast<RuntimeObservation>(tag);
        if (!canonical_runtime_observation(env,operation))
            throw lisp::Error(std::string("compiled runtime observation requires canonical ")+runtime_observation_names[tag]+" binding");
        if (!bindings_match(env,deps))
            throw lisp::Error("compiled runtime observation requires canonical primitive bindings");
        if(operation==RuntimeObservation::AssertEqual) {
            const auto binding=env.bindings.find("do");
            if (binding!=env.bindings.end()) {
                const auto* fn=std::get_if<std::shared_ptr<lisp::Function>>(&binding->second.data);
                if (fn&&*fn&&((*fn)->macro||(*fn)->operative)&&!(*fn)->symbol_macro)
                    throw lisp::Error("compiled assertion requires unshadowed do syntax");
            }
        }
        lisp::List args;
        args.reserve(count);
        for(unsigned i=0;i<count;++i) args.push_back(input(values,slots[i]));
        return call_runtime_observation(rt,env,operation,args);
    });
}
extern "C" unsigned laxis_rt_guarded_context_observation_v1(void* frame, unsigned target, unsigned operation) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        auto& rt=ordinary_runtime(frame);
        auto& env=lisp::NativePairTraceAccess::top_level(rt);
        const auto op=static_cast<ContextCall>(operation);
        const auto predicate=op==ContextCall::Gensym ? Primitive::IsSymbol : Primitive::IsInteger;
        // The argument is effectful for gensym and lazily registers a thread ID
        // for worker-id. Do not speculatively execute it on declined bindings.
        if (!bindings_match(env,mask(predicate)))
            throw lisp::Error(op==ContextCall::Gensym?"compiled context observation requires canonical symbol? binding"
                                                    :"compiled context observation requires canonical integer? binding");
        if (!canonical_context_call(env,op))
            throw lisp::Error(std::string("compiled context observation requires canonical ")+context_call_name(op)+" binding");
        return native_context_observation(rt,env,op);
    });
}
extern "C" unsigned laxis_rt_scoped_random_v1(void* frame,unsigned target,const char* name,unsigned length,
                                               std::int64_t bound,std::int64_t expected) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        auto& rt=ordinary_runtime(frame);
        return lisp::native_pair::ScopedRandomEntry{}(rt,lisp::NativePairTraceAccess::top_level(rt),
                                                     std::string(name,length),bound,expected);
    });
}
extern "C" unsigned laxis_rt_guarded_native_ir_projection_v1(
    void* frame,unsigned target,unsigned emit,std::int64_t left,std::int64_t right) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using namespace lisp::native_pair;
        const auto& env=top_level(frame);
        if (!canonical_native_ir(env,false) || (emit && !canonical_native_ir(env,true))
            || !bindings_match(env,mask(emit ? Primitive::IsString : Primitive::Car)))
            throw lisp::Error("compiled literal IR projection requires canonical IR and projection bindings");
        // The only reconstructible source is an addition of two serialized i64 literals.
        // Re-run the actual reader and compiler; do not treat source data as runtime code.
        const auto source=lisp::read_one("(+ "+std::to_string(left)+" "+std::to_string(right)+")");
        const auto ir=lisp::native_ir(source);
        if (!emit) return lisp::car(ir);
        return is_string(lisp::Value(native_ir_assembly(ir)));
    });
}
extern "C" unsigned laxis_rt_guarded_runtime_metadata_v1(void* frame,unsigned target,unsigned operation,
                                                           std::int64_t value) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        auto& rt=ordinary_runtime(frame);
        auto& env=lisp::NativePairTraceAccess::top_level(rt);
        const auto op=static_cast<RuntimeMetadata>(operation);
        if (op==RuntimeMetadata::CollectThen || op==RuntimeMetadata::ParallelLimit) {
            const auto binding=env.bindings.find("do");
            if (binding!=env.bindings.end()) {
                const auto* fn=std::get_if<std::shared_ptr<lisp::Function>>(&binding->second.data);
                if (fn && *fn && ((*fn)->macro || (*fn)->operative) && !(*fn)->symbol_macro)
                    throw lisp::Error("compiled runtime metadata requires unshadowed do syntax");
            }
        } else if (!bindings_match(env,mask(Primitive::Length))) {
            throw lisp::Error("compiled runtime metadata requires canonical length binding");
        }
        if (!canonical_runtime_metadata(env,op))
            throw lisp::Error(std::string("compiled runtime metadata requires canonical ")+runtime_metadata_name(op)+" binding");
        return run_runtime_metadata(rt,env,op,value);
    });
}
extern "C" unsigned laxis_rt_guarded_identity_function_kind_v1(
    void* frame,unsigned target,const char* data,unsigned length) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        auto& rt=ordinary_runtime(frame);
        auto& env=lisp::NativePairTraceAccess::top_level(rt);
        if (!canonical_function_inspection(env,LiteralFunctionInspection::IdentityKind))
            throw lisp::Error("compiled identity function-info requires canonical bindings");
        if (length==0 || length>laxis::native::managed_payload_limit) throw lisp::Error("invalid native identity parameter payload");
        auto callable=lisp::NativePairTraceAccess::prepare_identity_lambda(rt,std::string(data,length));
        return lisp::car(FunctionInfoEntry{}(rt,env,{callable}));
    });
}
extern "C" unsigned laxis_rt_guarded_generic_function_v1(void* frame,unsigned target,std::int64_t arity) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        auto& rt=ordinary_runtime(frame);
        auto& env=lisp::NativePairTraceAccess::top_level(rt);
        if (!canonical_function_inspection(env,LiteralFunctionInspection::GenericPredicate))
            throw lisp::Error("compiled generic function predicate requires canonical bindings");
        return function_value(GenericEntry{}(rt,env,{arity}));
    });
}
extern "C" unsigned laxis_rt_require_eval_add_v1(void* opaque) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if(frame.failure) return 1;
    try {
        using namespace lisp::native_pair;
        const auto& env=top_level(opaque);
        if (!canonical_eval(env)) throw lisp::Error("compiled literal eval requires canonical eval binding");
        if (!bindings_match(env,mask(Primitive::Add)))
            throw lisp::Error("compiled literal eval requires canonical + binding");
        return 0;
    } catch(...) {
        frame.failure=std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_native_local_event_v1(void* frame,unsigned target,const char* data,unsigned length,
                                                    unsigned adds,std::int64_t increment,std::int64_t argument) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        auto& rt=ordinary_runtime(frame);
        std::string_view names(data,length);
        const auto first=names.find(char(0));
        const auto rest=first==std::string_view::npos ? std::string_view{} : names.substr(first+1);
        const auto second=rest.find(char(0));
        if (!first || second==std::string_view::npos || !second || adds>1)
            throw lisp::Error("invalid native local event operands");
        auto binder=std::string(rest.substr(second+1));
        return NativeEventEntry{}(rt,lisp::NativePairTraceAccess::top_level(rt),
            lisp::Symbol{std::string(names.substr(0,first))},lisp::Symbol{std::string(rest.substr(0,second))},
            binder,adds?std::optional<std::int64_t>(increment):std::nullopt,argument);
    });
}
extern "C" unsigned laxis_rt_syntax_context_scope_v1(void* opaque,unsigned target,unsigned source,
                                                     unsigned (*body)(void*,lisp::Environment*)) noexcept {
    auto& frame=*static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        auto& runtime=ordinary_runtime(opaque);
        if (!body || target>=frame.slots.size()) throw lisp::Error("invalid native syntax scope");
        const auto status=lisp::NativePairTraceAccess::run_syntax_context(runtime,
            lisp::NativePairTraceAccess::top_level(runtime),input(frame.slots,source),opaque,body);
        if (status && !frame.failure) throw lisp::Error("invalid native syntax scope result");
        return frame.failure?1:0;
    } catch (...) {
        if (!frame.failure_slot) frame.failure_slot=target;
        frame.failure=std::current_exception();
        return 1;
    }
}
namespace {
struct OwnedStandaloneLiteral final : lisp::AdvancedCollection {
    const lisp::Runtime* runtime;
    const std::int64_t* descriptor;
    unsigned words, flags;
    lisp::Value quote;
    OwnedStandaloneLiteral(lisp::Runtime& rt,std::span<const std::int64_t> source,unsigned shape,lisp::Value literal)
        : lisp::AdvancedCollection("native-literal-site"),runtime(&rt),descriptor(source.data()),
          words(static_cast<unsigned>(source.size())),flags(shape),quote(std::move(literal)) {}
    std::size_t size() const override { return 1; }
    bool parallel_immutable() const override { return false; }
    bool parallel_shareable() const override { return false; }
};
}
laxis::native::StandaloneLiteralSite::StandaloneLiteralSite(
    lisp::Runtime& runtime,std::span<const std::int64_t> descriptor,unsigned flags) {
    lisp::NativePairTraceAccess::require_native_context(runtime);
    if (flags>1 || descriptor.size()<1+flags || descriptor.size()>64)
        throw lisp::Error("invalid native literal site descriptor");
    auto index=descriptor.size();
    lisp::Value result=lisp::Nil{};
    if (flags) result=descriptor[--index];
    while(index>0) result=lisp::cons(descriptor[--index],std::move(result));
    storage_=std::make_shared<OwnedStandaloneLiteral>(runtime,descriptor,flags,std::move(result));
}
void laxis::native::StandaloneLiteralSite::seed(Frame& frame) const {
    const auto* literal=static_cast<const OwnedStandaloneLiteral*>(storage_.get());
    if (!literal || !frame.runtime || literal->runtime!=frame.runtime || frame.slots.empty() || frame.failure)
        throw lisp::Error("native literal site cannot seed this frame");
    frame.slots.front()=storage_;
}
extern "C" unsigned laxis_rt_owned_literal_v1(void* frame,unsigned target,const std::int64_t* descriptor,unsigned dependency,unsigned words,unsigned flags) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        using namespace lisp::native_pair;
        auto& rt=ordinary_runtime(frame);
        const auto* ref=std::get_if<lisp::AdvancedCollectionRef>(&input(slots,0).data);
        const auto* owner=ref&&*ref?dynamic_cast<const OwnedStandaloneLiteral*>(ref->get()):nullptr;
        if (!owner || owner->runtime!=&rt || owner->descriptor!=descriptor || owner->words!=words || owner->flags!=flags)
            throw lisp::Error("standalone native literal requires its activated source site");
        if (!dependency) return owner->quote;
        if ((dependency!=mask(Primitive::Cdr) && dependency!=mask(Primitive::Rest)) ||
            !bindings_match(lisp::NativePairTraceAccess::top_level(rt),dependency))
            throw lisp::Error("compiled quoted tail requires canonical selector binding");
        return lisp::cdr(owner->quote);
    });
}
extern "C" unsigned laxis_rt_native_virtual_timer_v1(void* frame,unsigned target,const char* data,unsigned length,
                                                       unsigned operation) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        auto& rt=ordinary_runtime(frame);
        if (length<34 || operation>static_cast<unsigned>(NativeTimerKind::Cancelled))
            throw lisp::Error("invalid native virtual timer operands");
        auto integer_at=[&](unsigned offset) {
            std::uint64_t bits=0;
            for (unsigned i=0;i<8;++i) bits|=static_cast<std::uint64_t>(static_cast<unsigned char>(data[offset+i]))<<(i*8);
            return std::bit_cast<std::int64_t>(bits);
        };
        std::string_view names(data+32,length-32);
        const auto first=names.find(char(0));
        if (first==std::string_view::npos || !first) throw lisp::Error("invalid native virtual timer names");
        const auto rest=names.substr(first+1);
        const auto second=rest.find(char(0));
        if (second==std::string_view::npos) throw lisp::Error("invalid native virtual timer names");
        return NativeTimerEntry{}(rt,lisp::NativePairTraceAccess::top_level(rt),static_cast<NativeTimerKind>(operation),
            lisp::Symbol{std::string(names.substr(0,first))},std::string(rest.substr(0,second)),std::string(rest.substr(second+1)),
            integer_at(0),integer_at(8),integer_at(16),integer_at(24));
    });
}
extern "C" unsigned laxis_rt_literal_defsymbol_v1(void* frame,unsigned target,const char* bytes,
                                                     unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_defsymbol_form(std::string_view(bytes,length));
        return lisp::NativePairTraceAccess::run_literal_defsymbol(rt,lisp::NativePairTraceAccess::top_level(rt),form);
    });
}
extern "C" unsigned laxis_rt_literal_compiler_macro_v1(void* frame,unsigned target,const char* bytes,
                                                     unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_compiler_macro_form(std::string_view(bytes,length));
        return lisp::NativePairTraceAccess::run_literal_compiler_macro(rt,lisp::NativePairTraceAccess::top_level(rt),form);
    });
}
extern "C" unsigned laxis_rt_literal_setter_v1(void* frame,unsigned target,const char* bytes,
                                                     unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_setter_form(std::string_view(bytes,length));
        return lisp::NativePairTraceAccess::run_literal_setter(rt,lisp::NativePairTraceAccess::top_level(rt),form);
    });
}
extern "C" unsigned laxis_rt_literal_lazy_builder_v1(void* frame,unsigned target,const char* data,unsigned size,
                                                       const char* artifact,unsigned artifact_size) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using lisp::NativePairTraceAccess;
        if (!data || size>4096 || !artifact || artifact_size>4096)
            throw lisp::Error("invalid native lazy builder operands");
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_literal_lazy_builder_form(std::string_view(data,size));
        return NativePairTraceAccess::run_literal_lazy_builder(rt,NativePairTraceAccess::top_level(rt),form,
                                                               std::string_view(artifact,artifact_size));
    });
}
extern "C" unsigned laxis_rt_literal_phase_module_v1(void* frame,unsigned target,const char* data,unsigned size,
                                                       const char* artifact,unsigned artifact_size) noexcept {
    return place(frame,target,[=](auto)->lisp::Value {
        using lisp::NativePairTraceAccess;
        if (!data || size>4096 || !artifact || artifact_size>4096)
            throw lisp::Error("invalid native phase module operands");
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_literal_phase_module_form(std::string_view(data,size));
        return NativePairTraceAccess::run_literal_phase_module(rt,NativePairTraceAccess::top_level(rt),form,
                                                               std::string_view(artifact,artifact_size));
    });
}
extern "C" unsigned laxis_rt_literal_operative_v1(void* frame,unsigned target,const char* bytes,
                                                     unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_operative_form(std::string_view(bytes,length));
        return lisp::NativePairTraceAccess::run_literal_operative(rt,lisp::NativePairTraceAccess::top_level(rt),form);
    });
}
extern "C" unsigned laxis_rt_literal_reader_dispatch_v1(void* frame,unsigned target,const char* bytes,
                                                     unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_reader_dispatch_form(std::string_view(bytes,length));
        return lisp::NativePairTraceAccess::run_literal_reader_dispatch(rt,lisp::NativePairTraceAccess::top_level(rt),form);
    });
}
extern "C" unsigned laxis_rt_literal_handler_restart_v1(void* frame,unsigned target,const char* bytes,
                                                     unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_handler_restart_form(std::string_view(bytes,length));
        return lisp::NativePairTraceAccess::run_literal_handler_restart(rt,lisp::NativePairTraceAccess::top_level(rt),form);
    });
}
extern "C" unsigned laxis_rt_literal_syntax_quote_v1(void* frame,unsigned target,const char* bytes,
                                                     unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        return lisp::native_pair::materialize_literal_syntax_quote(std::string_view(bytes,length));
    });
}
extern "C" unsigned laxis_rt_literal_macroexpand_v1(void* frame,unsigned target,const char* bytes,
                                                    unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        using namespace lisp::native_pair;
        auto& rt=ordinary_runtime(frame);
        auto& env=lisp::NativePairTraceAccess::top_level(rt);
        if (!canonical_macroexpand_all(env)) throw lisp::Error("compiled macroexpand-all requires canonical binding");
        auto form=materialize_literal_macroexpand(std::string_view(bytes,length));
        if (!lisp::NativePairTraceAccess::has_inert_expansion(rt,env,form))
            throw lisp::Error("compiled literal macroexpand refuses active transformer");
        return form;
    });
}
extern "C" unsigned laxis_rt_native_warning_signal_v1(void* frame,unsigned target,const char* text,
                                                        unsigned length,std::int64_t tail) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        auto& rt=ordinary_runtime(frame);
        return lisp::native_pair::SignalEntry::warning_then(rt,lisp::NativePairTraceAccess::top_level(rt),
                                                           lisp::Text{std::string(text,length)},tail);
    });
}
extern "C" unsigned laxis_rt_literal_throw_catch_v1(void* frame,unsigned target,const char* bytes,
                                                      unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_throw_catch_form(std::string_view(bytes,length));
        return lisp::NativePairTraceAccess::run_literal_throw_catch(rt,lisp::NativePairTraceAccess::top_level(rt),form);
    });
}
extern "C" unsigned laxis_rt_literal_macro_inspect_v1(void* frame,unsigned target,const char* bytes,
                                                       unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        using namespace lisp;
        using namespace lisp::native_pair;
        auto& rt=ordinary_runtime(frame);
        auto& env=NativePairTraceAccess::top_level(rt);
        auto form=materialize_macro_inspect_form(std::string_view(bytes,length));
        const auto seq=list(form);
        if (!canonical_macro_predicate(env) || NativePairTraceAccess::has_call_transformer(rt,env,form))
            throw Error("compiled macro inspection requires canonical sequence and predicate");
        NativePairTraceAccess::register_macro(rt,env,seq[1]);
        const auto query=list(seq[2]);
        return MacroPredicateEntry{}(rt,env,List{list(query[1])[1]});
    });
}
extern "C" unsigned laxis_rt_literal_active_macro_v1(void* frame,unsigned target,const char* bytes,
                                                      unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_active_macro_form(std::string_view(bytes,length));
        return lisp::NativePairTraceAccess::expand_local_macro(rt,lisp::NativePairTraceAccess::top_level(rt),form);
    });
}
extern "C" unsigned laxis_rt_literal_raw_macro_v1(void* frame,unsigned target,const char* bytes,
                                                   unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_raw_macro_form(std::string_view(bytes,length));
        return lisp::NativePairTraceAccess::transform_local_macro(rt,lisp::NativePairTraceAccess::top_level(rt),form);
    });
}
extern "C" unsigned laxis_rt_prepare_macro_add_v1(void* frame,unsigned target,const char* bytes,
                                                   unsigned length,std::int64_t* operands) noexcept {
    return place(frame,target,[=](auto) -> lisp::Value {
        if (!operands) throw lisp::Error("invalid native expanded addition output area");
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_macro_add_form(std::string_view(bytes,length));
        auto& root=lisp::NativePairTraceAccess::top_level(rt);
        const auto expanded=lisp::NativePairTraceAccess::expand_macro_addition(rt,root,form);
        const auto fields=lisp::list(expanded);
        const auto* head=fields.size()==3 ? std::get_if<lisp::Symbol>(&fields[0].data) : nullptr;
        if (!head || head->name()!="+" || (head->lexical_context && head->lexical_context->closure!=&root))
            throw lisp::Error("invalid native expanded addition");
        operands[0]=std::get<std::int64_t>(fields[1].data);
        operands[1]=std::get<std::int64_t>(fields[2].data);
        return lisp::Unit{};
    });
}
extern "C" unsigned laxis_rt_prepare_variadic_macro_v1(void* frame,unsigned target,const char* bytes,
                                                       unsigned length,unsigned second) noexcept {
    return place(frame,target,[=](auto slots) -> lisp::Value {
        using namespace lisp;
        auto& rt=ordinary_runtime(frame);
        const auto form=native_pair::materialize_variadic_macro_form(std::string_view(bytes,length));
        const auto expanded=NativePairTraceAccess::expand_variadic_macro(rt,NativePairTraceAccess::top_level(rt),form);
        if (second==native_pair::variadic_scalar_result_slot) {
            if (!std::holds_alternative<std::int64_t>(expanded.data)) throw Error("invalid compiled variadic macro scalar");
            return expanded;
        }
        const auto fields=list(expanded);
        if (second>=slots.size() || second==target || fields.size()!=3 || fields[0]!=Value(Symbol{"list"})
            || !std::holds_alternative<std::int64_t>(fields[1].data) || !std::holds_alternative<std::int64_t>(fields[2].data))
            throw Error("invalid compiled variadic macro list operands");
        slots[second]=fields[2];
        return fields[1];
    });
}
extern "C" unsigned laxis_rt_literal_restart_inspect_v1(void* frame,unsigned target,const char* bytes,
                                                         unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_restart_inspect_form(std::string_view(bytes,length));
        return lisp::NativePairTraceAccess::inspect_restart(rt,lisp::NativePairTraceAccess::top_level(rt),form);
    });
}
extern "C" unsigned laxis_rt_literal_restart_transfer_v1(void* frame,unsigned target,const char* bytes,
                                                          unsigned length) noexcept {
    return place(frame,target,[=](auto) {
        auto& rt=ordinary_runtime(frame);
        const auto form=lisp::native_pair::materialize_restart_transfer_form(std::string_view(bytes,length));
        return lisp::NativePairTraceAccess::transfer_restart(rt,lisp::NativePairTraceAccess::top_level(rt),form);
    });
}
extern "C" unsigned laxis_rt_saved_phase_v1(void* frame,unsigned target,const char* bytes,
                                            unsigned length,unsigned operation) noexcept {
    using namespace lisp;
    using laxis::native::SavedPhase;
    // The artifact verifier independently re-emits both operation and payload.
    // These are the same bounded phase helpers as the assembly backend.
    const auto kind=static_cast<SavedPhase>(operation);
    if (!bytes || length>4096)
        return place(frame,target,[](auto)->Value { throw Error("invalid saved phase payload"); });
    switch (kind) {
    case SavedPhase::Defsymbol: return laxis_rt_literal_defsymbol_v1(frame,target,bytes,length);
    case SavedPhase::CompilerMacro: return laxis_rt_literal_compiler_macro_v1(frame,target,bytes,length);
    case SavedPhase::Setter: return laxis_rt_literal_setter_v1(frame,target,bytes,length);
    case SavedPhase::Operative: return laxis_rt_literal_operative_v1(frame,target,bytes,length);
    case SavedPhase::Reader: return laxis_rt_literal_reader_dispatch_v1(frame,target,bytes,length);
    case SavedPhase::HandlerRestart: return laxis_rt_literal_handler_restart_v1(frame,target,bytes,length);
    case SavedPhase::SyntaxQuote: return laxis_rt_literal_syntax_quote_v1(frame,target,bytes,length);
    case SavedPhase::InertMacroexpand: return laxis_rt_literal_macroexpand_v1(frame,target,bytes,length);
    case SavedPhase::ThrowCatch: return laxis_rt_literal_throw_catch_v1(frame,target,bytes,length);
    case SavedPhase::MacroInspect: return laxis_rt_literal_macro_inspect_v1(frame,target,bytes,length);
    case SavedPhase::ActiveMacro: return laxis_rt_literal_active_macro_v1(frame,target,bytes,length);
    case SavedPhase::RawMacro: return laxis_rt_literal_raw_macro_v1(frame,target,bytes,length);
    case SavedPhase::RestartInspect: return laxis_rt_literal_restart_inspect_v1(frame,target,bytes,length);
    case SavedPhase::RestartTransfer: return laxis_rt_literal_restart_transfer_v1(frame,target,bytes,length);
    case SavedPhase::LoadSource:
        return laxis_rt_load_checked_source_v1(frame,target,bytes,length);
    case SavedPhase::CompileTime: return place(frame,target,[&](auto)->Value {
        const auto value=read_one(std::string(bytes,length));
        const auto& root=top_level(frame);
        if (!native_pair::bindings_match(root,native_pair::mask(native_pair::Primitive::Add)))
            throw Error("compiled compile-time requires canonical + binding");
        if (!std::holds_alternative<std::int64_t>(value.data)) throw Error("invalid saved compile-time result");
        return value;
    });
    case SavedPhase::ForListIdentity: return place(frame,target,[&](auto)->Value {
        auto& rt=ordinary_runtime(frame);
        const auto& root=NativePairTraceAccess::top_level(rt);
        if (!native_pair::canonical_literal_sequence(root,native_pair::LiteralSequenceCall::ForList))
            throw Error("compiled collection comprehension requires ordinary for/list syntax");
        return List(list(read_one(std::string(bytes,length))));
    });
    case SavedPhase::WarningSignal: return place(frame,target,[&](auto)->Value {
        auto& rt=ordinary_runtime(frame);
        const auto values=list(read_one(std::string(bytes,length)));
        const auto* message=values.size()==2 ? std::get_if<Text>(&values[0].data) : nullptr;
        const auto* tail=values.size()==2 ? std::get_if<std::int64_t>(&values[1].data) : nullptr;
        if (!message || !tail) throw Error("invalid saved warning payload");
        return native_pair::SignalEntry::warning_then(rt,NativePairTraceAccess::top_level(rt),values[0],*tail);
    });
    case SavedPhase::IdentityFunctionKind:
        return laxis_rt_guarded_identity_function_kind_v1(frame,target,bytes,length);
    case SavedPhase::SyntaxScope: return place(frame,target,[&](auto)->Value {
        auto& rt=ordinary_runtime(frame);
        auto& root=NativePairTraceAccess::top_level(rt);
        const auto parts=list(read_one(std::string(bytes,length)));
        if (parts.size()!=2) throw Error("invalid saved syntax scope");
        const auto form=List{Symbol{"with-syntax-context"},List{Symbol{"quote"},parts[0]},parts[1]};
        if (NativePairTraceAccess::has_call_transformer(rt,root,form))
            throw Error("compiled syntax scope requires ordinary syntax");
        NativePairTraceAccess::LexicalScopes scopes(rt);
        (void)NativePairTraceAccess::push_syntax_context(scopes,root,parts[0]);
        return parts[1];
    });
    case SavedPhase::LazyBuilder:
    case SavedPhase::PhaseModule: {
        if (length<2) return place(frame,target,[](auto)->Value { throw Error("missing saved phase child"); });
        const auto encoded=static_cast<unsigned char>(bytes[0])+256u*static_cast<unsigned char>(bytes[1]);
        if (!encoded || encoded>length-2) return place(frame,target,[](auto)->Value { throw Error("invalid saved phase origin length"); });
        const auto* child=bytes+2+encoded;
        const auto child_length=length-2-encoded;
        return kind==SavedPhase::LazyBuilder ? laxis_rt_literal_lazy_builder_v1(frame,target,bytes+2,encoded,child,child_length) :
            laxis_rt_literal_phase_module_v1(frame,target,bytes+2,encoded,child,child_length);
    }
    case SavedPhase::MacroAdd: {
        std::int64_t operands[2]{};
        if (const auto status=laxis_rt_prepare_macro_add_v1(frame,target,bytes,length,operands))
            return status;
        return place(frame,target,[&](auto)->Value {
            auto& rt=ordinary_runtime(frame);
            return native_pair::AddEntry{}(rt,NativePairTraceAccess::top_level(rt),List{operands[0],operands[1]});
        });
    }
    case SavedPhase::VariadicMacro: return place(frame,target,[&](auto)->Value {
        auto& rt=ordinary_runtime(frame);
        auto& root=NativePairTraceAccess::top_level(rt);
        const auto form=native_pair::materialize_variadic_macro_form(std::string_view(bytes,length));
        const auto expanded=NativePairTraceAccess::expand_variadic_macro(rt,root,form);
        if (std::holds_alternative<std::int64_t>(expanded.data)) return expanded;
        const auto fields=list(expanded);
        if (fields.size()!=3 || fields[0]!=Value(Symbol{"list"}) ||
            !std::holds_alternative<std::int64_t>(fields[1].data) ||
            !std::holds_alternative<std::int64_t>(fields[2].data) ||
            !native_pair::bindings_match(root,native_pair::mask(native_pair::Primitive::List)))
            throw Error("invalid compiled variadic macro list operands");
        return native_pair::list_entry(rt,root,List{fields[1],fields[2]});
    });
    }
    return place(frame,target,[](auto)->Value { throw Error("invalid saved phase operation"); });
}
extern "C" unsigned laxis_rt_guarded_forwarded_add_v1(void* frame, unsigned target, unsigned dispatcher, std::int64_t value) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        const auto& root=top_level(frame);
        if (!canonical_forwarding_call(root,static_cast<ForwardingCall>(dispatcher)))
            throw lisp::Error("compiled forwarding requires canonical dispatcher binding");
        if (!bindings_match(root,mask(Primitive::Add)))
            throw lisp::Error("compiled forwarding requires canonical + binding");
        return value;
    });
}
extern "C" unsigned laxis_rt_guarded_quoted_head_v1(void* frame, unsigned target, unsigned dependency, std::int64_t value) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        using namespace lisp::native_pair;
        if ((dependency!=mask(Primitive::Car) && dependency!=mask(Primitive::First)
             && dependency!=mask(Primitive::Length) && dependency!=mask(Primitive::Reverse)
             && dependency!=mask(Primitive::Append))
            || !bindings_match(top_level(frame), dependency))
            throw lisp::Error("compiled quoted head requires canonical selector binding");
        return value;
    });
}
extern "C" unsigned laxis_rt_require_values_v1(void* opaque, unsigned dependencies) noexcept {
    auto& frame = *static_cast<laxis::native::Frame*>(opaque);
    if (frame.failure) return 1;
    try {
        auto& root = top_level(opaque);
        if (!lisp::native_pair::canonical_values(root))
            throw lisp::Error("compiled let-values requires canonical values binding");
        if (!lisp::native_pair::bindings_match(root, dependencies))
            throw lisp::Error("compiled let-values requires canonical primitive bindings");
        return 0;
    } catch (...) {
        frame.failure = std::current_exception();
        return 1;
    }
}
extern "C" unsigned laxis_rt_define_top_level_v1(void* frame, unsigned target, const char* name, unsigned length, unsigned source) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value {
        if (target >= slots.size()) throw std::out_of_range("native result slot");
        return top_level(frame).define(std::string(name, length), input(slots, source));
    });
}
extern "C" unsigned laxis_rt_lookup_top_level_v1(void* frame, unsigned target, const char* name, unsigned length) noexcept {
    return place(frame, target, [=](auto) -> lisp::Value {
        return top_level(frame).get(std::string(name, length));
    });
}

extern "C" unsigned laxis_rt_assign_top_level_v1(void* frame, unsigned target, const char* name, unsigned length, unsigned source) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value {
        if (target >= slots.size()) throw std::out_of_range("native result slot");
        return top_level(frame).assign(std::string(name, length), input(slots, source));
    });
}

extern "C" unsigned laxis_rt_activate_top_level_v1(void* frame, unsigned target, const char* data, unsigned length) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value {
        if (target >= slots.size()) throw std::out_of_range("native result slot");
        return lisp::load_pair_compiler_artifact(ordinary_runtime(frame), std::string(data,length));
    });
}
extern "C" unsigned laxis_rt_call_native_top_level_v1(void* frame, unsigned target, unsigned function, unsigned argument) noexcept {
    return place(frame, target, [=](auto slots) -> lisp::Value {
        auto& runtime=ordinary_runtime(frame);
        auto& lexical=lisp::NativePairTraceAccess::top_level(runtime);
        const auto& binding=input(slots,function);
        const auto* fn=std::get_if<std::shared_ptr<lisp::Function>>(&binding.data);
        if (!fn || !*fn || !(*fn)->native || (*fn)->closure!=&lexical)
            throw lisp::Error("standalone native call requires a compiled top-level function");
        return runtime.invoke(binding,{input(slots,argument)},lexical);
    });
}
