#include "lisp.hpp"
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"
#include "native-activation.hpp"
#include <chrono>
#include <limits>
#include <thread>
namespace lisp {
namespace {
using Clock = std::chrono::steady_clock;
// Share one monotonic origin, not the Runtime's virtual clock or timer queue.
// The LAXIS evaluator owns scheduling and calls only these platform kernels.
Clock::time_point interpreter_timer_origin() {
    static const auto origin = Clock::now();
    return origin;
}
std::int64_t interpreter_timer_elapsed() {
    const auto origin = interpreter_timer_origin();
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-origin).count();
}

void arity(const List& a, std::size_t n) { if (a.size() != n) throw Error("incorrect argument count"); }
std::int64_t checked_time(std::int64_t a, std::int64_t b) {
    if (b < 0 || a > std::numeric_limits<std::int64_t>::max() - b) throw Error("clock overflow");
    return a + b;
}
bool verified_single_input_callback(const Runtime& runtime,const Value& value) {
    const auto* callable=std::get_if<std::shared_ptr<Function>>(&value.data);
    return callable && *callable && (*callable)->params.size()==1 &&
        is_verified_pair_callable(**callable,NativePairTraceAccess::top_level(runtime));
}
struct TickGuard { bool& running; ~TickGuard() { running = false; } };
}
Value Runtime::advance(std::int64_t duration, bool wall_clock, bool native_callbacks) {
    if (isolated_) throw Error("timers are not allowed in parallel branches");
    if (ticking_) throw Error("nested clock advancement");
    if (duration < 0 || duration > 3600000) throw Error("duration must be 0..3600000 milliseconds");
    auto origin = clock_, target = checked_time(clock_, duration);
    auto start = wall_clock ? Clock::now() : Clock::time_point{};
    ticking_ = true;
    TickGuard guard{ticking_};
    std::int64_t count = 0;
    for (;;) {
        auto next = timers_.end();
        for (auto it = timers_.begin(); it != timers_.end(); ++it) {
            if (it->second.due <= target && (next == timers_.end() || it->second.due < next->second.due)) next = it;
        }
        if (next == timers_.end()) break;
        if (count >= 100000) throw Error("timer callback budget exceeded");
        auto due = next->second.due;
        auto callback = next->second.callback;
        const auto compiled=native_callbacks ? next->second.native : nullptr;
        if (native_callbacks && !compiled && !verified_single_input_callback(*this,callback))
            throw Error("native virtual tick requires supported due callbacks");
        if (next->second.period) next->second.due = checked_time(due, next->second.period);
        else timers_.erase(next);
        if (wall_clock) std::this_thread::sleep_until(start + std::chrono::milliseconds(due-origin));
        clock_ = due;
        if (compiled) {
            native_pair::NativeTimerEntry::invoke(*this,std::get<std::shared_ptr<Function>>(callback.data),due,
                                                  compiled->target,compiled->increment);
        } else if (native_callbacks) {
            const auto& fn=*std::get<std::shared_ptr<Function>>(callback.data);
            (void)fn.native(*this,*global_,List{due});
        } else invoke(callback,List{due},*global_);
        ++count;
    }
    if (wall_clock) std::this_thread::sleep_until(start + std::chrono::milliseconds(duration));
    clock_ = target;
    return count;
}
std::int64_t native_pair::ClockEntry::read(const Runtime& runtime) {
    if (runtime.isolated_) throw Error("clock unavailable inside parallel branch");
    return runtime.clock_;
}
Value native_pair::ClockEntry::operator()(Runtime& runtime, Environment&, const List& args) const {
    arity(args,0);
    return read(runtime);
}
Value native_pair::AdvanceTimeEntry::operator()(Runtime& runtime, Environment&, const List& args) const {
    arity(args,1);
    return runtime.advance(integer(args[0]),false);
}
Value native_pair::AdvanceTimeEntry::advance_checked(Runtime& runtime,std::int64_t duration,bool wall_clock) {
    if (!runtime.isolated_ && !runtime.ticking_ && duration>=0 && duration<=3600000) {
        (void)checked_time(runtime.clock_,duration);
        NativeTimerEntry::validate(runtime,duration);
    }
    return runtime.advance(duration,wall_clock,true);
}
void native_pair::AdvanceTimeEntry::advance_without_timers(Runtime& runtime, std::int64_t duration) {
    // This two-form native path cannot call a callback that can replace the later clock binding.
    if (!runtime.timers_.empty()) throw Error("native clock advancement requires no pending timers");
    runtime.advance(duration,false);
}
Value native_pair::EventOnEntry::operator()(Runtime& rt,Environment&,const List& a) const {
    arity(a,2);
    if (rt.isolated_) throw Error("events are not allowed in parallel branches");
    auto name=symbol(a[0]);
    if (!std::holds_alternative<std::shared_ptr<Function>>(a[1].data)) throw Error("expected event callback");
    if (rt.subscriptions_.size()>=10000 || rt.next_subscription_==std::numeric_limits<std::int64_t>::max())
        throw Error("event subscription limit exceeded");
    const auto id=rt.next_subscription_++;
    rt.subscriptions_.emplace(id,Runtime::Subscription{std::move(name),a[1],std::nullopt});
    return id;
}
Value native_pair::EventOffEntry::operator()(Runtime& rt,Environment&,const List& a) const {
    arity(a,1);
    if (rt.isolated_) throw Error("events are not allowed in parallel branches");
    return rt.subscriptions_.erase(integer(a[0]))!=0;
}
Value native_pair::EventEmitEntry::dispatch(Runtime& rt,Environment& env,const std::string& name,const Value& argument,bool native) {
    std::vector<std::int64_t> ids;
    for (const auto& [id,subscription] : rt.subscriptions_) if (subscription.event==name) ids.push_back(id);
    List results;
    for (const auto id:ids) if (auto it=rt.subscriptions_.find(id); it!=rt.subscriptions_.end()) {
        auto callback=it->second.callback;
        if (native) {
            if (it->second.native)
                results.push_back(NativeEventEntry::invoke(rt,env,std::get<std::shared_ptr<Function>>(callback.data),argument,
                                                           it->second.native->increment));
            else {
                if (!verified_single_input_callback(rt,callback)) throw Error("native emit-event requires supported callbacks");
                const auto& fn=*std::get<std::shared_ptr<Function>>(callback.data);
                results.push_back(fn.native(rt,env,List{argument}));
            }
        } else {
            // Ordinary emissions continue to use their original Lisp Function.
            results.push_back(rt.invoke(callback,List{argument},env));
        }
    }
    return results;
}
Value native_pair::EventEmitEntry::operator()(Runtime& rt,Environment& env,const List& a) const {
    arity(a,2);
    if (rt.isolated_) throw Error("events are not allowed in parallel branches");
    return dispatch(rt,env,symbol(a[0]),a[1],false);
}
void native_pair::NativeEventEntry::validate(const Runtime& rt,const std::string& name) {
    for (const auto& [id,subscription]:rt.subscriptions_) {
        if (subscription.event!=name || verified_single_input_callback(rt,subscription.callback)) continue;
        const auto* entry=std::get_if<std::shared_ptr<Function>>(&subscription.callback.data);
        if (!subscription.native || !entry || !*entry || (*entry)->replacement || !(*entry)->closure
            || (*entry)->params.size()!=1 || (*entry)->body.size()!=1)
            throw Error("native emit-event requires supported callbacks");
        if (subscription.native->increment && !bindings_match(*(*entry)->closure,mask(Primitive::Add)))
            throw Error("native event callback requires canonical captured + binding");
    }
}
Value native_pair::NativeEventEntry::invoke(Runtime& rt,Environment&,const std::shared_ptr<Function>& fn,
                                             const Value& argument,std::optional<std::int64_t> increment) {
    if (!increment) return argument;
    if (!bindings_match(*fn->closure,mask(Primitive::Add)))
        throw Error("native event callback requires canonical captured + binding");
    Runtime::ScopeChain scopes(rt);
    auto& local=scopes.push(fn->closure);
    const auto& param=fn->params.front();
    local.define(param,argument);
    return AddEntry{}(rt,local,List{local.get(param),*increment});
}
Value native_pair::NativeEventEntry::operator()(Runtime& rt,Environment& env,const Symbol& name,const Symbol& param,
                                                const std::string& local_id,std::optional<std::int64_t> increment,
                                                std::int64_t argument) const {
    const bool remove=!local_id.empty();
    if (rt.has_transformers_) {
        for (const auto* key:{remove?"let":"do","fn"}) {
            const auto transformer=rt.lookup_transformer(key,env);
            if (transformer && !transformer->symbol_macro)
                throw Error("native event expression requires unshadowed sequencing and fn syntax");
        }
    }
    using Call=LocalEventCall;
    for (const auto call:{Call::On,remove?Call::Off:Call::On,Call::Emit})
        if (!canonical_local_event(env,call))
            throw Error(std::string("compiled event expression requires canonical ")+local_event_name(call)+" binding");
    if (increment && !bindings_match(env,mask(Primitive::Add)))
        throw Error("native event callback requires canonical captured + binding");
    // All callbacks that could run must be supported before a subscription or
    // unsubscription can change the registry or advance its ID counter.
    validate(rt,name.name());
    const auto body=increment ? Value(List{Symbol{"+"},param,*increment}) : Value(param);
    const auto parameters=Value(List{param});
    auto subscribe=[&]() {
        auto callback=rt.make_function(parameters,List{body},0,env);
        const auto id=EventOnEntry{}(rt,env,List{name,callback});
        rt.subscriptions_.at(integer(id)).native=Runtime::NativeEventCallback{increment};
        return id;
    };
    if (remove) {
        Runtime::ScopeChain scopes(rt);
        auto& local=scopes.push(&env);
        local.define(local_id,subscribe());
        EventOffEntry{}(rt,local,List{local.get(local_id)});
        return EventEmitEntry::dispatch(rt,local,name.name(),Value(argument),true);
    }
    subscribe();
    return EventEmitEntry::dispatch(rt,env,name.name(),Value(argument),true);
}
template<bool Periodic>
Value native_pair::TimerScheduleEntry<Periodic>::operator()(Runtime& rt,Environment&,const List& a) const {
    arity(a,2);
    if (rt.isolated_) throw Error("timers are not allowed in parallel branches");
    const auto delay=integer(a[0]);
    if (delay<1 || delay>3600000) throw Error("timer interval must be 1..3600000 milliseconds");
    if (!std::holds_alternative<std::shared_ptr<Function>>(a[1].data)) throw Error("expected timer callback");
    if (rt.timers_.size()>=10000) throw Error("timer limit exceeded");
    if (rt.next_timer_==std::numeric_limits<std::int64_t>::max()) throw Error("timer identifier exhausted");
    const auto id=rt.next_timer_++;
    rt.timers_.emplace(id,Runtime::Timer{checked_time(rt.clock_,delay),Periodic?delay:0,a[1],nullptr});
    return id;
}
Value native_pair::TimerCancelEntry::operator()(Runtime& rt,Environment&,const List& a) const {
    arity(a,1);
    if (rt.isolated_) throw Error("timers are not allowed in parallel branches");
    return rt.timers_.erase(integer(a[0]))!=0;
}
namespace {
void require_lisp_timer_callback(const Environment& env,const std::string& target) {
    using namespace native_pair;
    if (!bindings_match(env,mask(Primitive::Add)))
        throw Error("native timer callback requires canonical captured + binding");
    const auto setter=env.bindings.find("set");
    if (setter!=env.bindings.end()) {
        const auto* fn=std::get_if<std::shared_ptr<Function>>(&setter->second.data);
        if (fn && *fn && ((*fn)->macro || (*fn)->operative) && !(*fn)->symbol_macro)
            throw Error("native timer callback requires unshadowed set syntax");
    }
    const auto binding=env.bindings.find(target);
    if (binding!=env.bindings.end()) {
        const auto* fn=std::get_if<std::shared_ptr<Function>>(&binding->second.data);
        if (fn && *fn && ((*fn)->macro || (*fn)->operative) && (*fn)->symbol_macro)
            throw Error("native timer callback requires an ordinary target binding");
    }
}
}
void native_pair::NativeTimerEntry::validate(Runtime& rt,std::int64_t duration) {
    const auto deadline=duration>std::numeric_limits<std::int64_t>::max()-rt.clock_
        ? std::numeric_limits<std::int64_t>::max() : rt.clock_+duration;
    for (const auto& [id,timer]:rt.timers_) {
        if (timer.due>deadline) continue;
        if (verified_single_input_callback(rt,timer.callback)) continue;
        const auto* entry=std::get_if<std::shared_ptr<Function>>(&timer.callback.data);
        if (!timer.native || !entry || !*entry || (*entry)->replacement || !(*entry)->closure
            || (*entry)->params.size()!=1 || (*entry)->body.size()!=1)
            throw Error("native virtual tick requires supported due callbacks");
        require_lisp_timer_callback(*(*entry)->closure,timer.native->target);
    }
}
void native_pair::NativeTimerEntry::invoke(Runtime& rt,const std::shared_ptr<Function>& fn,std::int64_t due,
                                          const std::string& target,std::int64_t increment) {
    require_lisp_timer_callback(*fn->closure,target);
    Runtime::ScopeChain scopes(rt);
    auto& local=scopes.push(fn->closure);
    local.define(fn->params.front(),due);
    const auto result=AddEntry{}(rt,local,List{local.get(target),increment});
    local.assign(target,result);
}
Value native_pair::NativeTimerEntry::operator()(Runtime& rt,Environment& env,NativeTimerKind kind,const Symbol& target,
                                                 const std::string& parameter,const std::string& binder,
                                                 std::int64_t initial,std::int64_t operand,std::int64_t delay,
                                                 std::int64_t duration) const {
    using Call=LocalTimerCall;
    const bool cancel=kind==NativeTimerKind::Cancelled;
    const bool periodic=kind==NativeTimerKind::Periodic;
    if (rt.has_transformers_) {
        for (const auto* key: {"do","def","fn"}) {
            const auto fn=rt.lookup_transformer(key,env);
            if (fn && !fn->symbol_macro)
                throw Error("native timer expression requires unshadowed sequencing and definition syntax");
        }
        if (cancel) {
            const auto fn=rt.lookup_transformer("let",env);
            if (fn && !fn->symbol_macro) throw Error("native timer expression requires unshadowed let syntax");
        }
    }
    auto require=[&](Call call) {
        if (!canonical_local_timer(env,call))
            throw Error(std::string("compiled timer expression requires canonical ")+local_timer_name(call)+" binding");
    };
    require(periodic?Call::Every:Call::After);
    if (cancel) require(Call::Cancel);
    require(Call::Advance);
    if (rt.ticking_) throw Error("native timer expression requires an idle virtual clock");
    if (!cancel) require_lisp_timer_callback(env,target.name());
    // Refuse an unsupported pending job before defining the target, allocating
    // callbacks, consuming an ID, or advancing the clock.
    validate(rt,duration);
    env.define(target.name(),initial);
    const auto body=Value(List{Symbol{"set"},target,cancel?Value(operand):Value(List{Symbol{"+"},target,operand})});
    const auto params=parameter.empty()?Value(Nil{}):Value(List{Symbol{parameter}});
    auto schedule=[&]() {
        auto callback=rt.make_function(params,List{body},0,env);
        const List arguments{delay,callback};
        const auto id=periodic?TimerScheduleEntry<true>{}(rt,env,arguments):TimerScheduleEntry<false>{}(rt,env,arguments);
        if (!cancel) rt.timers_.at(integer(id)).native=std::make_shared<const Runtime::NativeTimerCallback>(
            Runtime::NativeTimerCallback{target.name(),operand});
        return id;
    };
    if (cancel) {
        Runtime::ScopeChain scopes(rt);
        auto& local=scopes.push(&env);
        local.define(binder,schedule());
        TimerCancelEntry{}(rt,local,List{local.get(binder)});
    } else schedule();
    // Use the canonical scheduler. A callback failure leaves its due time and
    // any removal/rescheduling exactly where ordinary advance leaves them.
    rt.advance(duration,false,true);
    return env.get(target.name());
}
Value native_pair::RunForTimeEntry::operator()(Runtime& runtime,Environment&,const List& args) const {
    arity(args,1);
    return runtime.advance(integer(args[0]),true);
}
void native_pair::RunForTimeEntry::run_checked(Runtime& runtime,std::int64_t duration) {
    (void)AdvanceTimeEntry::advance_checked(runtime,duration,true);
}
void Runtime::install_timers(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind) {
    bind("after-ms",native_pair::TimerScheduleEntry<false>{});
    bind("every-ms",native_pair::TimerScheduleEntry<true>{});
    bind("cancel-timer",native_pair::TimerCancelEntry{});
    bind("on-event",native_pair::EventOnEntry{});
    bind("off-event",native_pair::EventOffEntry{});
    bind("emit-event",native_pair::EventEmitEntry{});
    bind("clock-ms",native_pair::ClockEntry{});
    bind("advance-time-ms",native_pair::AdvanceTimeEntry{});
    bind("run-for-ms",native_pair::RunForTimeEntry{});
    bind("%timer-monotonic-ms",[](Runtime& rt,Environment&,const List& args)->Value {
        arity(args,0);
        if (rt.isolated_) throw Error("clock unavailable inside parallel branch");
        return interpreter_timer_elapsed();
    });
    bind("%timer-wait-until-ms",[](Runtime& rt,Environment&,const List& args)->Value {
        arity(args,1);
        if (rt.isolated_) throw Error("timers are not allowed in parallel branches");
        const auto deadline=integer(args[0]);
        const auto now=interpreter_timer_elapsed();
        if (deadline<0 || (deadline>now && deadline-now>3600000))
            throw Error("wall-clock wait exceeds its permitted interval");
        if (deadline>now)
            std::this_thread::sleep_until(interpreter_timer_origin()+std::chrono::milliseconds(deadline));
        return Unit{};
    });
}
}
