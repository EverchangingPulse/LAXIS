#pragma once
#include "lisp.hpp"
#include <condition_variable>
#include <mutex>

namespace lisp {
// Each instance is private to an explicitly shared lazy slot.
class SharedLazySlot {
    enum class State { pending, running, ready };
    mutable std::mutex mutex_;
    mutable std::condition_variable changed_;
    mutable State state_ = State::pending;
    mutable Value value_;
public:
    template<class Compute> Value get(Compute&& compute) const {
        std::unique_lock lock(mutex_);
        changed_.wait(lock, [&] { return state_ != State::running; });
        if (state_ == State::ready) return value_;
        state_ = State::running;
        lock.unlock();
        try {
            Value result = compute();
            lock.lock();
            value_ = result;
            state_ = State::ready;
            lock.unlock();
            changed_.notify_all();
            return result;
        } catch (...) {
            if (!lock.owns_lock()) lock.lock();
            state_ = State::pending;
            lock.unlock();
            changed_.notify_all();
            throw;
        }
    }
};
}
