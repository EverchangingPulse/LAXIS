#include "lisp.hpp"
#include <algorithm>
#include <unordered_set>
namespace lisp {
namespace {
using FunctionRef = std::shared_ptr<Function>;
using NodeRef = std::variant<Pair, ObjectRef, FunctionRef>;
struct Record { NodeRef ref; std::size_t incoming = 0; bool marked = false; };
class HeapGraph {
    std::unordered_map<const void*, Record> nodes_;
    std::vector<const void*> pending_, mark_work_;
    std::unordered_set<Environment*> frames_;
    std::vector<Environment*> frame_work_;
    template<class T> void add(const std::shared_ptr<T>& p, bool edge) {
        if (!p) return;
        auto [it, fresh] = nodes_.try_emplace(p.get(), Record{p});
        if (fresh) pending_.push_back(p.get());
        if (edge) ++it->second.incoming;
    }
    void edge(const Value& v) {
        if(auto id=std::get_if<Symbol>(&v.data);id && id->lexical_context)add(id->lexical_context,true);
        if (auto p = std::get_if<Pair>(&v.data); p && (*p)->managed) add(*p, true);
        if (auto p = std::get_if<ObjectRef>(&v.data)) add(*p, true);
        if (auto p = std::get_if<FunctionRef>(&v.data)) add(*p, true);
    }
    template<class V, class F> static void children(const NodeRef& node, V value, F function) {
        std::visit([&](const auto& ptr) {
            using T = typename std::decay_t<decltype(ptr)>::element_type;
            if constexpr (std::is_same_v<T, ConsCell>) { value(ptr->head); value(ptr->tail); }
            else if constexpr (std::is_same_v<T, Object>) { for (const auto& [key, val] : ptr->slots) value(val); }
            else { if(ptr->replacement)function(ptr->replacement); for (const auto& val : ptr->body) value(val); for (const auto& method : ptr->methods) function(method.implementation); }
        }, node);
    }
    void mark(const void* ptr) {
        auto it = nodes_.find(ptr);
        if (it == nodes_.end() || it->second.marked) return;
        it->second.marked = true; mark_work_.push_back(ptr);
    }
    void mark_value(const Value& v) {
        if(auto id=std::get_if<Symbol>(&v.data);id && id->lexical_context)mark(id->lexical_context.get());
        if (auto p = std::get_if<Pair>(&v.data)) mark(p->get());
        if (auto p = std::get_if<ObjectRef>(&v.data)) mark(p->get());
        if (auto p = std::get_if<FunctionRef>(&v.data)) mark(p->get());
    }
public:
    template<class T> void track(const std::weak_ptr<T>& p) { if (auto ref = p.lock()) add(ref, false); }
    void inspect(const Environment& env) { for (const auto& [key, val] : env.bindings) edge(val); }
    void frame(Environment* env) { if (env && frames_.insert(env).second) frame_work_.push_back(env); }
    void trace() {
        while (!pending_.empty()) {
            auto ptr = pending_.back(); pending_.pop_back();
            children(nodes_.at(ptr).ref, [this](const Value& v) { edge(v); }, [this](const FunctionRef& f) { add(f, true); });
        }
        for (const auto& [ptr, record] : nodes_) {
            auto refs = std::visit([](const auto& p) { return static_cast<std::size_t>(p.use_count()); }, record.ref);
            if (refs > record.incoming + 1) mark(ptr);
        }
        while (!frame_work_.empty() || !mark_work_.empty()) {
            if (!frame_work_.empty()) {
                auto env = frame_work_.back(); frame_work_.pop_back();
                frame(env->parent);
                for (const auto& [key, val] : env->bindings) mark_value(val);
            } else {
                auto ptr = mark_work_.back(); mark_work_.pop_back();
                const auto& node = nodes_.at(ptr).ref;
                if (auto fn = std::get_if<FunctionRef>(&node)) frame((*fn)->closure);
                children(node, [this](const Value& v) { mark_value(v); }, [this](const FunctionRef& f) { mark(f.get()); });
            }
        }
    }
    bool contains(Environment* env) const { return frames_.contains(env); }
    void break_cycles() {
        for (auto& [ptr, record] : nodes_) {
            if (record.marked) continue;
            if (auto obj = std::get_if<ObjectRef>(&record.ref)) (*obj)->slots.clear();
            if (auto fn = std::get_if<FunctionRef>(&record.ref)) { (*fn)->replacement.reset(); (*fn)->methods.clear(); (*fn)->body.clear(); }
        }
    }
};
}
std::size_t Runtime::collect() {
    auto before = scopes_.size();
    {
        HeapGraph graph;
        for (const auto& fn : functions_) graph.track(fn);
        for (const auto& obj : objects_) graph.track(obj);
        for (const auto& [ptr, env] : scopes_) { graph.inspect(*env); if (env->active) graph.frame(ptr); }
        graph.trace(); graph.break_cycles();
        std::erase_if(scopes_, [&graph](const auto& entry) { return !graph.contains(entry.first); });
    }
    std::erase_if(functions_, [](const auto& weak) { return weak.expired(); });
    std::erase_if(objects_, [](const auto& weak) { return weak.expired(); });
    scope_limit_ = std::max<std::size_t>(256, scopes_.size() * 2 + 64);
    function_limit_ = std::max<std::size_t>(256, functions_.size() * 2 + 64);
    object_limit_ = std::max<std::size_t>(256, objects_.size() * 2 + 64);
    return before - scopes_.size();
}
std::size_t Runtime::object_count() const { return std::count_if(objects_.begin(), objects_.end(), [](const auto& weak) { return !weak.expired(); }); }
Runtime::~Runtime() {
    for (auto& weak : objects_) if (auto obj = weak.lock()) obj->slots.clear();
    for (auto& weak : functions_) if (auto fn = weak.lock()) {fn->replacement.reset();fn->methods.clear();}
}
}
