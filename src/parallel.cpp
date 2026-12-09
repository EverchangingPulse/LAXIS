#include "lisp.hpp"
#include <future>
#include <sstream>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

#include "native-pair-trace.hpp"
#include "native-pair-bindings.hpp"
#include <array>

namespace lisp {
class WorkerPool {
    using Job = std::function<void()>;
    ParallelState& state_;
    std::mutex mutex_;
    std::condition_variable ready_;
    std::vector<std::deque<Job>> queues_;
    std::vector<std::thread> threads_;
    std::size_t next_ = 0;
    std::size_t pending_ = 0;
    bool stopping_ = false;
    static thread_local WorkerPool* current_;
    static thread_local std::size_t index_;
    void run(std::size_t id) {
        current_ = this;
        index_ = id;
        for (;;) {
            Job job;
            {
                std::unique_lock lock(mutex_);
                ready_.wait(lock, [this] { return stopping_ || pending_; });
                if (stopping_ && !pending_) break;
                if (!queues_[id].empty()) {
                    job = std::move(queues_[id].back());
                    queues_[id].pop_back();
                } else {
                    for (std::size_t i = 1; i < queues_.size(); ++i) {
                        auto& queue = queues_[(id + i) % queues_.size()];
                        if (queue.empty()) continue;
                        job = std::move(queue.front());
                        queue.pop_front();
                        ++state_.steals;
                        break;
                    }
                }
                --pending_;
            }
            job();
        }
        current_ = nullptr;
    }
    void stop() {
        { std::lock_guard lock(mutex_); stopping_ = true; }
        ready_.notify_all();
        for (auto& thread : threads_) if (thread.joinable()) thread.join();
    }
public:
    WorkerPool(ParallelState& state, unsigned workers) : state_(state), queues_(workers) {
        threads_.reserve(workers);
        try { for (unsigned i = 0; i < workers; ++i) threads_.emplace_back([this, i] { run(i); }); }
        catch (...) { stop(); throw; }
    }
    ~WorkerPool() { stop(); }
    std::future<Value> submit(std::function<Value()> run) {
        auto task = std::make_shared<std::packaged_task<Value()>>(std::move(run));
        auto future = task->get_future();
        {
            std::lock_guard lock(mutex_);
            auto index = current_ == this ? index_ : next_++ % queues_.size();
            queues_[index].emplace_back([task] { (*task)(); });
            ++pending_;
        }
        ready_.notify_all();
        return future;
    }
};
thread_local WorkerPool* WorkerPool::current_ = nullptr;
thread_local std::size_t WorkerPool::index_ = 0;
ParallelState::ParallelState() = default;
ParallelState::~ParallelState() { pool.reset(); }
void ParallelState::configure(unsigned n) {
    if (limit != n) { pool.reset(); limit = n; }
    peak = 1;
    spawned = 0;
    steals = 0;
}
WorkerPool& ParallelState::scheduler() {
    if (!pool) pool = std::make_unique<WorkerPool>(*this, limit - 1);
    return *pool;
}
bool ParallelState::acquire() {
    auto count = active.load();
    while (count < limit) {
        if (active.compare_exchange_weak(count, count + 1)) {
            auto old = peak.load();
            while (old < count + 1 && !peak.compare_exchange_weak(old, count + 1)) {}
            return true;
        }
    }
    return false;
}
namespace {
struct Permit {
    ParallelState& state;
    ~Permit() { state.release(); }
};
void verify_data(const Value& value) {
    std::vector<const Value*> pending{&value};
    while (!pending.empty()) {
        auto* v = pending.back(); pending.pop_back();
        if(auto id=std::get_if<Symbol>(&v->data);id && id->lexical_context)throw Error("contextual syntax cannot leave parallel branches");
        if(auto collection=std::get_if<AdvancedCollectionRef>(&v->data);collection && *collection && !(*collection)->parallel_immutable() && !(*collection)->parallel_shareable())throw Error("parallel results must contain only immutable data or synchronization handles");
        if (std::holds_alternative<std::shared_ptr<NetworkSocket>>(v->data)) throw Error("socket handles cannot leave parallel branches");
        if (std::holds_alternative<std::shared_ptr<Canvas>>(v->data) || std::holds_alternative<std::shared_ptr<GraphicsWindow>>(v->data)) throw Error("graphics handles cannot leave parallel branches");
        if (std::holds_alternative<std::shared_ptr<Function>>(v->data) || std::holds_alternative<ObjectRef>(v->data)) throw Error("parallel results must contain only immutable data");
        if (auto p = std::get_if<Pair>(&v->data); p && (*p)->managed) { pending.push_back(&(*p)->head); pending.push_back(&(*p)->tail); }
    }
}
}
// Worker bindings, including the standard library, come from the parent snapshot.
Runtime::Runtime(std::istream& input, std::ostream& output, std::shared_ptr<ParallelState> parent_scheduler)
    : input_(&input), output_(&output), global_(nullptr), parallel_(std::move(parent_scheduler)), isolated_(true) {}

template<class Run> Value Runtime::isolated_run(const Value& form, Environment& env, Run&& run) {
    std::istringstream input;
    std::ostringstream output;
    Runtime worker(input, output, parallel_);
    worker.depth_ = depth_;
    std::unordered_map<const Environment*, Environment*> frames;
    std::unordered_map<const Function*, std::shared_ptr<Function>> functions;
    std::unordered_map<const ConsCell*, Pair> pairs;
    std::unordered_map<const Object*, ObjectRef> objects;
    std::unordered_map<const AdvancedCollection*, AdvancedCollectionRef> mutable_collections;
    std::function<Environment*(const Environment*)> clone_frame;
    std::function<Value(const Value&)> clone_value;
    clone_frame = [&](const Environment* original) -> Environment* {
        if (!original) return nullptr;
        if (auto it = frames.find(original); it != frames.end()) return it->second;
        auto frame = std::make_unique<Environment>();
        auto* address = frame.get();
        worker.scopes_.emplace(address, std::move(frame));
        frames.emplace(original, address);
        address->active = false;
        address->captured = original->captured;
        address->parent = clone_frame(original->parent);
        if (!original->bindings.empty()) address->bindings.reserve(original->bindings.size());
        for (const auto& [name, value] : original->bindings) address->bindings.emplace(name, clone_value(value));
        return address;
    };
    clone_value = [&](const Value& value) -> Value {
        if(auto id=std::get_if<Symbol>(&value.data);id && id->lexical_context)throw Error("contextual syntax cannot cross parallel branches");
        if(auto collection=std::get_if<AdvancedCollectionRef>(&value.data);collection && *collection && !(*collection)->parallel_immutable() && !(*collection)->parallel_shareable()) {
            if(auto existing=mutable_collections.find(collection->get());existing!=mutable_collections.end())return existing->second;
            auto copy=(*collection)->parallel_clone();
            if(!copy)throw Error("mutable collection cannot cross parallel branches");
            mutable_collections.emplace(collection->get(),copy);
            return copy;
        }
        if (std::holds_alternative<std::shared_ptr<NetworkSocket>>(value.data)) throw Error("socket handles cannot be shared with parallel branches");
        if (auto pair = std::get_if<Pair>(&value.data)) {
            if (!(*pair)->managed) return value;
            if (auto it = pairs.find(pair->get()); it != pairs.end()) return it->second;
            auto root = std::make_shared<ConsCell>(Value{}, Value{});
            auto copy = root;
            auto original = *pair;
            for (;;) {
                copy->managed = original->managed;
                pairs.emplace(original.get(), copy);
                copy->head = clone_value(original->head);
                auto tail = std::get_if<Pair>(&original->tail.data);
                if (!tail || !(*tail)->managed) { copy->tail = clone_value(original->tail); break; }
                if (auto it = pairs.find(tail->get()); it != pairs.end()) { copy->tail = it->second; break; }
                auto next = std::make_shared<ConsCell>(Value{}, Value{});
                copy->tail = next; copy = std::move(next); original = *tail;
            }
            return root;
        }
        if (auto obj = std::get_if<ObjectRef>(&value.data)) {
            if (auto it = objects.find(obj->get()); it != objects.end()) return it->second;
            auto copy = std::make_shared<Object>(); copy->type = (*obj)->type;
            objects.emplace(obj->get(), copy); worker.objects_.push_back(copy);
            for (const auto& [key, v] : (*obj)->slots) copy->slots.emplace(key, clone_value(v));
            return copy;
        }
        if (auto fn = std::get_if<std::shared_ptr<Function>>(&value.data)) {
            if (auto it = functions.find(fn->get()); it != functions.end()) return it->second;
            auto copy = std::make_shared<Function>();
            functions.emplace(fn->get(), copy);
            worker.functions_.push_back(copy);
            copy->native = (*fn)->native;
            copy->debug_name = (*fn)->debug_name;
            if((*fn)->replacement)copy->replacement=std::get<std::shared_ptr<Function>>(clone_value((*fn)->replacement).data);
            copy->generic = (*fn)->generic;
            copy->macro = (*fn)->macro;
            copy->definition_origin=(*fn)->definition_origin;
            copy->symbol_macro = (*fn)->symbol_macro;
            copy->operative = (*fn)->operative;
            copy->evaluates_in_closure = (*fn)->evaluates_in_closure;
            copy->caller_parameter = (*fn)->caller_parameter;
            copy->rest_parameter = (*fn)->rest_parameter;
            copy->generic_arity = (*fn)->generic_arity;
            copy->evaluates_code = (*fn)->evaluates_code;
            copy->applies_function = (*fn)->applies_function;
            copy->calls_function = (*fn)->calls_function;
            copy->params = (*fn)->params;
            copy->returned_parameter = (*fn)->returned_parameter;
            copy->types = (*fn)->types;
            copy->result_type = (*fn)->result_type;
            copy->closure = clone_frame((*fn)->closure);
            for (const auto& body : (*fn)->body) copy->body.push_back(clone_value(body));
            for (const auto& method : (*fn)->methods) copy->methods.push_back({method.types, std::get<std::shared_ptr<Function>>(clone_value(method.implementation).data)});
            return copy;
        }
        return value;
    };
    worker.has_transformers_ = has_transformers_;
    worker.global_ = clone_frame(global_);
    worker.promise_class_ = promise_class_;
    worker.promise_force_ = clone_value(promise_force_);
    worker.module_base_=clone_frame(module_base_);worker.module_base_->active=true;
    worker.global_->active = true;
    auto* local = clone_frame(&env);
    local->active = true;
    auto expression = clone_value(form);
    functions.clear();
    frames.clear();
    pairs.clear();
    objects.clear();
    try {
        auto result = run(worker, *local, expression);
        verify_data(result);
        return result;
    } catch (const ConditionError& failure) {
        try { verify_data(failure.condition()); }
        catch (const Error&) { throw Error(failure.what()); }
        throw;
    }
}
Value Runtime::isolated_eval(const Value& form, Environment& env) {
    return isolated_run(form,env,[](Runtime& worker,Environment& local,const Value& expression) {
        return worker.eval(expression,local);
    });
}
template<class Run> Value Runtime::parallel_run(std::size_t branches, Run&& branch) {
    std::vector<std::future<Value>> jobs;
    jobs.reserve(branches);
    List results(branches);
    std::vector<std::exception_ptr> errors(branches);
    if (branches > 1 && parallel_->limit > 1) parallel_->scheduler();
    try {
        for (std::size_t i = 0; i < branches; ++i) {
            auto run = [&branch,i] { return branch(i); };
            if (i + 1 < branches && parallel_->acquire()) {
                try {
                    auto* state = parallel_.get();
                    jobs.push_back(state->scheduler().submit([state, run] {
                        Permit permit{*state};
                        return run();
                    }));
                    ++state->spawned;
                } catch (...) {
                    parallel_->release();
                    throw;
                }
            } else jobs.push_back(std::async(std::launch::deferred, run));
        }
    } catch (...) {
        for (auto& job : jobs) { try { job.get(); } catch (...) {} }
        throw;
    }
    for (auto i = jobs.size(); i > 0; --i) {
        try { results[i - 1] = jobs[i - 1].get(); }
        catch (...) { errors[i - 1] = std::current_exception(); }
    }
    for (const auto& error : errors) if (error) std::rethrow_exception(error);
    return results;
}
Value Runtime::parallel_eval(const List& forms, Environment& env) {
    return parallel_run(forms.size()-1,[&](std::size_t index) {
        return isolated_eval(forms[index+1],env);
    });
}
Value Runtime::guest_parallel(const Value& callback, const List& forms, Environment& env) {
    return parallel_run(forms.size(),[&](std::size_t index) {
        return isolated_run(List{callback,forms[index]},env,
            [](Runtime& worker,Environment& scope,const Value& cloned) {
                const auto input=list(cloned);
                return worker.invoke(input[0],List{input[1]},scope);
            });
    });
}

Value NativePairTraceAccess::run_outlined_parallel(Runtime& rt,Environment& env,std::size_t branches,
        const Value& captures,const IsolatedBranchEntry& entry,const Runtime* isolated_owner) {
    if (isolated_owner) require_isolated_native_leaf(rt,isolated_owner);
    else require_native_context(rt);
    return rt.parallel_run(branches,[&](std::size_t i) {
        return rt.isolated_run(captures,env,[&](Runtime& worker,Environment& scope,const Value& cloned) {
            return entry(i,worker,scope,cloned);
        });
    });
}

Value NativePairTraceAccess::run_parallel_arithmetic(Runtime& rt,Environment& env,
                                                     std::span<const ParallelArithmeticBranch> branches) {
    using namespace native_pair;
    if (branches.size()!=2) throw Error("invalid compiled parallel branches");
    List forms{Symbol{"parallel"}};
    std::array<Primitive,2> bindings;
    for (std::size_t i=0;i<branches.size();++i) {
        const auto& branch=branches[i];
        if (!branch.entry) throw Error("missing compiled parallel arithmetic entry");
        switch (branch.operation) {
        case '+': bindings[i]=Primitive::Add; break;
        case '-': bindings[i]=Primitive::Subtract; break;
        case '*': bindings[i]=Primitive::Multiply; break;
        default: throw Error("invalid compiled parallel arithmetic operation");
        }
        forms.emplace_back(List{Symbol{std::string(1,branch.operation)},branch.left,branch.right});
    }
    if (rt.macro_binding(Value(forms),env)) throw Error("compiled parallel requires unshadowed parallel syntax");
    return rt.parallel_run(branches.size(),[&](std::size_t i) {
        const auto& branch=branches[i];
        return rt.isolated_run(forms[i+1],env,[&](Runtime& worker,Environment& local,const Value& expr) -> Value {
            if (!has_inert_expansion(worker,local,expr) || !bindings_match(local,mask(bindings[i])))
                throw Error(std::string("compiled parallel branch requires canonical ")+branch.operation+" binding");
            return branch.entry(branch.left,branch.right);
        });
    });
}

}
