#include "bounded_queue.hpp"
#include "native-pair-bindings.hpp"
#include "advanced_collections.hpp"
#include <mutex>
#include <vector>

namespace lisp {
namespace {
constexpr std::size_t queue_limit = 1000000;
using Binder = std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>;
void arity(const List& args, std::size_t n) {
    if (args.size() != n) throw Error("incorrect argument count");
}
struct BoundedQueue final : AdvancedCollection {
    mutable std::mutex mutex;
    mutable std::vector<Value> slots;
    mutable std::size_t head = 0;
    mutable std::size_t count = 0;
    explicit BoundedQueue(std::size_t capacity) : AdvancedCollection("bounded-queue"), slots(capacity) {}
    std::size_t size() const override {
        std::lock_guard lock(mutex);
        return count;
    }
    bool parallel_immutable() const override { return false; }
    std::shared_ptr<const AdvancedCollection> parallel_clone() const override {
        std::lock_guard lock(mutex);
        auto copy = std::make_shared<BoundedQueue>(slots.size());
        copy->slots = slots;
        copy->head = head;
        copy->count = count;
        return copy;
    }
};
const BoundedQueue& bounded_queue(const Value& value) {
    auto ref = std::get_if<AdvancedCollectionRef>(&value.data);
    auto result = ref && *ref ? dynamic_cast<const BoundedQueue*>(ref->get()) : nullptr;
    if (!result) throw Error("expected bounded-queue");
    return *result;
}
}
namespace {
template<native_pair::FreshSyncCall Operation>
Value bounded_queue_native(const List& args) {
    using native_pair::FreshSyncCall;
    if constexpr (Operation==FreshSyncCall::QueueMake) {
        arity(args, 1);
        auto capacity = integer(args[0]);
        if (capacity < 1 || capacity > static_cast<std::int64_t>(queue_limit))
            throw Error("invalid bounded-queue capacity");
        return AdvancedCollectionRef(std::make_shared<BoundedQueue>(static_cast<std::size_t>(capacity)));
    }
    else if constexpr (Operation==FreshSyncCall::QueueEnqueue) {
        arity(args, 2);
        validate_collection_data(args[1]);
        const auto& queue = bounded_queue(args[0]);
        std::lock_guard lock(queue.mutex);
        if (queue.count == queue.slots.size()) return false;
        queue.slots[(queue.head + queue.count) % queue.slots.size()] = args[1];
        ++queue.count;
        return true;
    }
    else if constexpr (Operation==FreshSyncCall::QueueDequeue) {
        arity(args, 1);
        const auto& queue = bounded_queue(args[0]);
        std::lock_guard lock(queue.mutex);
        if (!queue.count) throw Error("empty collection");
        auto result = std::move(queue.slots[queue.head]);
        queue.slots[queue.head] = Unit{};
        queue.head = (queue.head + 1) % queue.slots.size();
        --queue.count;
        return result;
    }
}
}
template<>
Value native_pair::FreshSyncEntry<native_pair::FreshSyncCall::QueueMake>::operator()(Runtime&,Environment&,const List& args) const {
    return bounded_queue_native<FreshSyncCall::QueueMake>(args);
}
template<>
Value native_pair::FreshSyncEntry<native_pair::FreshSyncCall::QueueEnqueue>::operator()(Runtime&,Environment&,const List& args) const {
    return bounded_queue_native<FreshSyncCall::QueueEnqueue>(args);
}
template<>
Value native_pair::FreshSyncEntry<native_pair::FreshSyncCall::QueueDequeue>::operator()(Runtime&,Environment&,const List& args) const {
    return bounded_queue_native<FreshSyncCall::QueueDequeue>(args);
}
void install_bounded_queue(const Binder& bind) {
    bind("bounded-queue",native_pair::FreshSyncEntry<native_pair::FreshSyncCall::QueueMake>{});
    bind("bounded-queue-enqueue!",native_pair::FreshSyncEntry<native_pair::FreshSyncCall::QueueEnqueue>{});
    bind("bounded-queue-dequeue!",native_pair::FreshSyncEntry<native_pair::FreshSyncCall::QueueDequeue>{});
}
}
