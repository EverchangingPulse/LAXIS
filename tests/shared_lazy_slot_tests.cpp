#include "shared_lazy_slot.hpp"
#include <atomic>
#include <barrier>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <iostream>
#include <stdexcept>
#include <thread>

int main() {
    try {
        lisp::SharedLazySlot same;
        std::atomic<int> calls{0};
        std::barrier start(3);
        lisp::Value first, second;
        auto demand = [&](lisp::Value& output) {
            start.arrive_and_wait();
            output = same.get([&] { ++calls; return lisp::Value(lisp::Nil{}); });
        };
        std::thread a(demand,std::ref(first)), b(demand,std::ref(second));
        start.arrive_and_wait(); a.join(); b.join();
        if (calls != 1 || !std::holds_alternative<lisp::Nil>(first.data) || !(first == second))
            throw std::runtime_error("shared slot did not publish one nil result");
        lisp::SharedLazySlot left, right;
        std::barrier overlap(2);
        lisp::Value lv, rv;
        std::thread c([&] { lv=left.get([&] { overlap.arrive_and_wait(); return lisp::Value(std::int64_t{1}); }); });
        std::thread d([&] { rv=right.get([&] { overlap.arrive_and_wait(); return lisp::Value(std::int64_t{2}); }); });
        c.join(); d.join();
        if (std::get<std::int64_t>(lv.data)!=1 || std::get<std::int64_t>(rv.data)!=2)
            throw std::runtime_error("independent slots failed");
        lisp::SharedLazySlot retry;
        try { retry.get([]() -> lisp::Value { throw std::runtime_error("first attempt"); });
              throw std::runtime_error("failure did not propagate"); }
        catch (const std::runtime_error& e) { if (std::string(e.what())!="first attempt") throw; }
        if (std::get<std::int64_t>(retry.get([] { return lisp::Value(std::int64_t{7}); }).data)!=7)
            throw std::runtime_error("retry failed");
        lisp::SharedLazySlot failed_with_waiter;
        std::mutex gate_mutex;
        std::condition_variable gate_changed;
        bool entered=false, release=false;
        std::atomic<int> failure_calls{0};
        lisp::Value recovered;
        std::thread failing([&] {
            try {
                failed_with_waiter.get([&]() -> lisp::Value {
                    ++failure_calls;
                    std::unique_lock gate(gate_mutex);
                    entered=true; gate_changed.notify_all();
                    gate_changed.wait(gate,[&] { return release; });
                    throw std::runtime_error("expected failure");
                });
            } catch (const std::runtime_error&) {}
        });
        {
            std::unique_lock gate(gate_mutex);
            gate_changed.wait(gate,[&] { return entered; });
        }
        std::thread waiter([&] { recovered=failed_with_waiter.get([&] { ++failure_calls; return lisp::Value(std::int64_t{8}); }); });
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        {
            std::lock_guard gate(gate_mutex);
            release=true;
        }
        gate_changed.notify_all();
        failing.join(); waiter.join();
        if (failure_calls!=2 || std::get<std::int64_t>(recovered.data)!=8)
            throw std::runtime_error("waiter did not retry after failure");
        std::cout << "shared slot publication, overlap and retry passed\n";
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
