#include "lisp.hpp"
#include <chrono>
#include <limits>
#include <thread>
namespace lisp {
namespace {
using Clock = std::chrono::steady_clock;
void arity(const List& a, std::size_t n) { if (a.size() != n) throw Error("incorrect argument count"); }
std::int64_t checked_time(std::int64_t a, std::int64_t b) {
    if (b < 0 || a > std::numeric_limits<std::int64_t>::max() - b) throw Error("clock overflow");
    return a + b;
}
struct TickGuard { bool& running; ~TickGuard() { running = false; } };
}
Value Runtime::advance(std::int64_t duration, bool wall_clock) {
    if (isolated_) throw Error("timers are not allowed in parallel branches");
    if (ticking_) throw Error("nested clock advancement");
    if (duration < 0 || duration > 3600000) throw Error("duration must be 0..3600000 milliseconds");
    auto origin = clock_, target = checked_time(clock_, duration);
    auto start = Clock::now();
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
        if (next->second.period) next->second.due = checked_time(due, next->second.period);
        else timers_.erase(next);
        if (wall_clock) std::this_thread::sleep_until(start + std::chrono::milliseconds(due-origin));
        clock_ = due;
        invoke(callback, List{due}, *global_);
        ++count;
    }
    if (wall_clock) std::this_thread::sleep_until(start + std::chrono::milliseconds(duration));
    clock_ = target;
    return count;
}
void Runtime::install_timers(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind) {
    for (bool periodic : {false,true}) bind(periodic ? "every-ms" : "after-ms", [periodic](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a,2);
        if (rt.isolated_) throw Error("timers are not allowed in parallel branches");
        auto delay = integer(a[0]);
        if (delay < 1 || delay > 3600000) throw Error("timer interval must be 1..3600000 milliseconds");
        if (!std::holds_alternative<std::shared_ptr<Function>>(a[1].data)) throw Error("expected timer callback");
        if (rt.timers_.size() >= 10000) throw Error("timer limit exceeded");
        if (rt.next_timer_ == std::numeric_limits<std::int64_t>::max()) throw Error("timer identifier exhausted");
        auto id = rt.next_timer_++;
        rt.timers_.emplace(id, Timer{checked_time(rt.clock_, delay), periodic ? delay : 0, a[1]});
        return id;
    });
    bind("cancel-timer", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a,1); if (rt.isolated_) throw Error("timers are not allowed in parallel branches"); return rt.timers_.erase(integer(a[0])) != 0;
    });
    bind("on-event", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a,2); if (rt.isolated_) throw Error("events are not allowed in parallel branches");
        auto name = symbol(a[0]);
        if (!std::holds_alternative<std::shared_ptr<Function>>(a[1].data)) throw Error("expected event callback");
        if (rt.subscriptions_.size() >= 10000 || rt.next_subscription_ == std::numeric_limits<std::int64_t>::max()) throw Error("event subscription limit exceeded");
        auto id = rt.next_subscription_++;
        rt.subscriptions_.emplace(id, Subscription{name, a[1]}); return id;
    });
    bind("off-event", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a,1); if (rt.isolated_) throw Error("events are not allowed in parallel branches"); return rt.subscriptions_.erase(integer(a[0])) != 0;
    });
    bind("emit-event", [](Runtime& rt, Environment& env, const List& a) -> Value {
        arity(a,2); if (rt.isolated_) throw Error("events are not allowed in parallel branches");
        auto name = symbol(a[0]);
        std::vector<std::int64_t> ids;
        for (const auto& [id, subscription] : rt.subscriptions_) if (subscription.event == name) ids.push_back(id);
        List results;
        for (auto id : ids) if (auto it = rt.subscriptions_.find(id); it != rt.subscriptions_.end()) {
            auto callback = it->second.callback;
            results.push_back(rt.invoke(callback, List{a[1]}, env));
        }
        return results;
    });
    bind("clock-ms", [](Runtime& rt, Environment&, const List& a) -> Value { arity(a,0); if (rt.isolated_) throw Error("clock unavailable inside parallel branch"); return rt.clock_; });
    bind("advance-time-ms", [](Runtime& rt, Environment&, const List& a) -> Value { arity(a,1); return rt.advance(integer(a[0]), false); });
    bind("run-for-ms", [](Runtime& rt, Environment&, const List& a) -> Value { arity(a,1); return rt.advance(integer(a[0]), true); });
}
}
