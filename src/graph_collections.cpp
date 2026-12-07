#include "graph_collections.hpp"
#include "advanced_collections.hpp"
#include "native-pair-bindings.hpp"
#include <algorithm>
#include <unordered_map>

namespace lisp {
namespace {
constexpr std::size_t graph_limit = 1000000;
using Binder = std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>;
void arity(const List& args, std::size_t n) {
    if (args.size() != n) throw Error("incorrect argument count");
}
std::string vertex_key(const Value& value) {
    validate_collection_data(value);
    if (auto p = std::get_if<Symbol>(&value.data); p && !p->lexical_context) return "s" + p->name();
    if (auto p = std::get_if<Text>(&value.data)) return "t" + *p->storage;
    if (auto p = std::get_if<std::int64_t>(&value.data)) return "i" + std::to_string(*p);
    if (auto p = std::get_if<bool>(&value.data)) return *p ? "b1" : "b0";
    throw Error("graph vertex must be a plain symbol, string, i64 or Boolean");
}
struct Vertex {
    Value value;
    std::vector<std::string> outgoing;
};
struct Graph final : AdvancedCollection {
    std::unordered_map<std::string, Vertex> vertices;
    std::size_t edges = 0;
    Graph() : AdvancedCollection("graph") {}
    std::size_t size() const override { return vertices.size(); }
};
const Graph& graph(const Value& value) {
    auto ref = std::get_if<AdvancedCollectionRef>(&value.data);
    auto result = ref && *ref ? dynamic_cast<const Graph*>(ref->get()) : nullptr;
    if (!result) throw Error("expected graph");
    return *result;
}
void ensure_vertex(Graph& graph, const std::string& key, const Value& value) {
    if (graph.vertices.contains(key)) return;
    if (graph.vertices.size() >= graph_limit) throw Error("graph vertex limit exceeded");
    graph.vertices.emplace(key, Vertex{value, {}});
}
Value boxed(std::shared_ptr<Graph> value) {
    return AdvancedCollectionRef(std::move(value));
}
using native_pair::GraphCall;
template<GraphCall Operation>
Value graph_call(const List& args) {
    if constexpr (Operation==GraphCall::Make) {
        arity(args, 0);
        return boxed(std::make_shared<Graph>());
    } else if constexpr (Operation==GraphCall::AddVertex) {
        arity(args, 2);
        auto key = vertex_key(args[1]);
        auto next = std::make_shared<Graph>(graph(args[0]));
        ensure_vertex(*next, key, args[1]);
        return boxed(std::move(next));
    } else if constexpr (Operation==GraphCall::AddEdge) {
        arity(args, 3);
        auto from = vertex_key(args[1]);
        auto to = vertex_key(args[2]);
        auto next = std::make_shared<Graph>(graph(args[0]));
        ensure_vertex(*next, from, args[1]);
        ensure_vertex(*next, to, args[2]);
        auto& outgoing = next->vertices.at(from).outgoing;
        if (std::find(outgoing.begin(), outgoing.end(), to) == outgoing.end()) {
            if (next->edges >= graph_limit) throw Error("graph edge limit exceeded");
            outgoing.push_back(std::move(to));
            ++next->edges;
        }
        return boxed(std::move(next));
    } else {
        static_assert(Operation==GraphCall::Neighbors);
        arity(args, 2);
        auto key = vertex_key(args[1]);
        const auto& current = graph(args[0]);
        auto found = current.vertices.find(key);
        if (found == current.vertices.end()) return Nil{};
        List result;
        result.reserve(found->second.outgoing.size());
        for (const auto& target : found->second.outgoing) result.push_back(current.vertices.at(target).value);
        return result;
    }
}
}
template<GraphCall Operation>
Value native_pair::GraphEntry<Operation>::operator()(Runtime&, Environment&, const List& args) const {
    return graph_call<Operation>(args);
}
Value native_pair::fold_graph_call(GraphCall operation,const List& args) {
    switch (operation) {
        case GraphCall::Make: return graph_call<GraphCall::Make>(args);
        case GraphCall::AddVertex: return graph_call<GraphCall::AddVertex>(args);
        case GraphCall::AddEdge: return graph_call<GraphCall::AddEdge>(args);
        case GraphCall::Neighbors: return graph_call<GraphCall::Neighbors>(args);
        case GraphCall::Collection: arity(args,1); return std::holds_alternative<AdvancedCollectionRef>(args[0].data);
        case GraphCall::Count: break;
    }
    throw Error("invalid graph literal operation");
}
void install_graph_collections(const Binder& bind) {
    using native_pair::GraphEntry;
    bind("graph",GraphEntry<GraphCall::Make>{});
    bind("graph-add-vertex",GraphEntry<GraphCall::AddVertex>{});
    bind("graph-add-edge",GraphEntry<GraphCall::AddEdge>{});
    bind("graph-neighbors",GraphEntry<GraphCall::Neighbors>{});
}
}
