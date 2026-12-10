// Android-only value, lock, and storage adapter for compiled collection policy.
extern "C" int64_t laxis_reader_queue_capacity_allowed(int64_t);
extern "C" int64_t laxis_reader_queue_enqueue_index(int64_t,int64_t,int64_t);
extern "C" int64_t laxis_reader_queue_next_head(int64_t,int64_t,int64_t);
extern "C" int64_t laxis_reader_graph_insert_mode(int64_t,int64_t);
extern "C" int64_t laxis_reader_graph_edge_mode(const std::vector<std::string>*,const std::string*,int64_t,int64_t);
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_graph_edge_equal(
        const std::vector<std::string>* edges,const std::string* key,int64_t at) noexcept {
    return (*edges)[at]==*key;
}
namespace {
using android_Binder = std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>;
void android_arity(const List& args, std::size_t n) {
    if (args.size() != n) throw Error("incorrect argument count");
}
struct android_BoundedQueue final : AdvancedCollection {
    mutable std::mutex mutex;
    mutable std::vector<Value> slots;
    mutable std::size_t head = 0;
    mutable std::size_t count = 0;
    explicit android_BoundedQueue(std::size_t capacity) : AdvancedCollection("bounded-queue"), slots(capacity) {}
    std::size_t size() const override {
        std::lock_guard lock(mutex);
        return count;
    }
    bool parallel_immutable() const override { return false; }
    std::shared_ptr<const AdvancedCollection> parallel_clone() const override {
        std::lock_guard lock(mutex);
        auto copy = std::make_shared<android_BoundedQueue>(slots.size());
        copy->slots = slots;
        copy->head = head;
        copy->count = count;
        return copy;
    }
};
const android_BoundedQueue& android_bounded_queue(const Value& value) {
    auto ref = std::get_if<AdvancedCollectionRef>(&value.data);
    auto result = ref && *ref ? dynamic_cast<const android_BoundedQueue*>(ref->get()) : nullptr;
    if (!result) throw Error("expected bounded-queue");
    return *result;
}
}
namespace {
template<native_pair::FreshSyncCall Operation>
Value android_bounded_queue_native(const List& args) {
    using native_pair::FreshSyncCall;
    if constexpr (Operation==FreshSyncCall::QueueMake) {
        android_arity(args, 1);
        auto capacity = integer(args[0]);
        if (!laxis_reader_queue_capacity_allowed(capacity))
            throw Error("invalid bounded-queue capacity");
        return AdvancedCollectionRef(std::make_shared<android_BoundedQueue>(static_cast<std::size_t>(capacity)));
    }
    else if constexpr (Operation==FreshSyncCall::QueueEnqueue) {
        android_arity(args, 2);
        validate_collection_data(args[1]);
        const auto& queue = android_bounded_queue(args[0]);
        std::lock_guard lock(queue.mutex);
        const auto index=laxis_reader_queue_enqueue_index(queue.head,queue.count,queue.slots.size());
        if (index<0) return false;
        queue.slots[index] = args[1];
        ++queue.count;
        return true;
    }
    else if constexpr (Operation==FreshSyncCall::QueueDequeue) {
        android_arity(args, 1);
        const auto& queue = android_bounded_queue(args[0]);
        std::lock_guard lock(queue.mutex);
        const auto head=laxis_reader_queue_next_head(queue.head,queue.count,queue.slots.size());
        if (head<0) throw Error("empty collection");
        auto result = std::move(queue.slots[queue.head]);
        queue.slots[queue.head] = Unit{};
        queue.head = head;
        --queue.count;
        return result;
    }
}
}
template<>
Value native_pair::FreshSyncEntry<native_pair::FreshSyncCall::QueueMake>::operator()(Runtime&,Environment&,const List& args) const {
    return android_bounded_queue_native<FreshSyncCall::QueueMake>(args);
}
template<>
Value native_pair::FreshSyncEntry<native_pair::FreshSyncCall::QueueEnqueue>::operator()(Runtime&,Environment&,const List& args) const {
    return android_bounded_queue_native<FreshSyncCall::QueueEnqueue>(args);
}
template<>
Value native_pair::FreshSyncEntry<native_pair::FreshSyncCall::QueueDequeue>::operator()(Runtime&,Environment&,const List& args) const {
    return android_bounded_queue_native<FreshSyncCall::QueueDequeue>(args);
}
void install_bounded_queue(const android_Binder& bind) {
    bind("bounded-queue",native_pair::FreshSyncEntry<native_pair::FreshSyncCall::QueueMake>{});
    bind("bounded-queue-enqueue!",native_pair::FreshSyncEntry<native_pair::FreshSyncCall::QueueEnqueue>{});
    bind("bounded-queue-dequeue!",native_pair::FreshSyncEntry<native_pair::FreshSyncCall::QueueDequeue>{});
}

namespace {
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
    const auto mode=laxis_reader_graph_insert_mode(graph.vertices.contains(key),graph.vertices.size());
    if (mode==0) return;
    if (mode<0) throw Error("graph vertex limit exceeded");
    graph.vertices.emplace(key, Vertex{value, {}});
}
Value boxed(std::shared_ptr<Graph> value) {
    return AdvancedCollectionRef(std::move(value));
}
struct GraphNeighborProjection {
    const Graph& graph;
    const std::vector<std::string>& edges;
    List values;
    std::exception_ptr failure;
};
extern "C" int64_t laxis_reader_graph_neighbors_project(GraphNeighborProjection*,int64_t,int64_t);
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_graph_emit_neighbor(
        GraphNeighborProjection* out,int64_t at) noexcept {
    try {
        out->values.push_back(out->graph.vertices.at(out->edges[at]).value);
        return 0;
    } catch (...) {
        out->failure=std::current_exception();
        return -1;
    }
}
using native_pair::GraphCall;
template<GraphCall Operation>
Value graph_call(const List& args) {
    if constexpr (Operation==GraphCall::Make) {
        android_arity(args, 0);
        return boxed(std::make_shared<Graph>());
    } else if constexpr (Operation==GraphCall::AddVertex) {
        android_arity(args, 2);
        auto key = vertex_key(args[1]);
        auto next = std::make_shared<Graph>(graph(args[0]));
        ensure_vertex(*next, key, args[1]);
        return boxed(std::move(next));
    } else if constexpr (Operation==GraphCall::AddEdge) {
        android_arity(args, 3);
        auto from = vertex_key(args[1]);
        auto to = vertex_key(args[2]);
        auto next = std::make_shared<Graph>(graph(args[0]));
        ensure_vertex(*next, from, args[1]);
        ensure_vertex(*next, to, args[2]);
        auto& outgoing = next->vertices.at(from).outgoing;
        const auto mode=laxis_reader_graph_edge_mode(&outgoing,&to,outgoing.size(),next->edges);
        if (mode<0) throw Error("graph edge limit exceeded");
        if (mode>0) {
            outgoing.push_back(std::move(to));
            ++next->edges;
        }
        return boxed(std::move(next));
    } else {
        static_assert(Operation==GraphCall::Neighbors);
        android_arity(args, 2);
        auto key = vertex_key(args[1]);
        const auto& current = graph(args[0]);
        auto found = current.vertices.find(key);
        if (found == current.vertices.end()) return Nil{};
        GraphNeighborProjection result{current,found->second.outgoing,{},{}};
        result.values.reserve(result.edges.size());
        if (laxis_reader_graph_neighbors_project(&result,0,result.edges.size())) {
            if (result.failure) std::rethrow_exception(result.failure);
            throw Error("could not project graph neighbors");
        }
        return std::move(result.values);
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
        case GraphCall::Collection: android_arity(args,1); return std::holds_alternative<AdvancedCollectionRef>(args[0].data);
        case GraphCall::Count: break;
    }
    throw Error("invalid graph literal operation");
}
void install_graph_collections(const android_Binder& bind) {
    using native_pair::GraphEntry;
    bind("graph",GraphEntry<GraphCall::Make>{});
    bind("graph-add-vertex",GraphEntry<GraphCall::AddVertex>{});
    bind("graph-add-edge",GraphEntry<GraphCall::AddEdge>{});
    bind("graph-neighbors",GraphEntry<GraphCall::Neighbors>{});
}

namespace {
struct TrieNode {
    std::map<unsigned char, std::size_t> children;
    std::optional<Value> value;
};
struct Trie final : AdvancedCollection {
    std::vector<TrieNode> nodes{1};
    std::size_t entries = 0;
    Trie() : AdvancedCollection("trie") {}
    std::size_t size() const override { return entries; }
};
const Trie& android_trie_trie(const Value& value) {
    auto ref=std::get_if<AdvancedCollectionRef>(&value.data);
    auto found=ref && *ref ? dynamic_cast<const Trie*>(ref->get()) : nullptr;
    if (!found) throw Error("expected trie");
    return *found;
}
const std::string& android_trie_key(const Value& value) {
    auto text=std::get_if<Text>(&value.data);
    if (!text) throw Error("trie key must be text");
    return *text->storage;
}
extern "C" int64_t laxis_reader_trie_find_node(const Trie*,const char*,int64_t,int64_t,int64_t);
extern "C" int64_t laxis_reader_trie_insert_node(Trie*,const char*,int64_t,int64_t,int64_t);
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_trie_child(
        const Trie* tree,int64_t node,int64_t byte) noexcept {
    const auto& children=tree->nodes[node].children;
    const auto child=children.find(static_cast<unsigned char>(byte));
    return child==children.end() ? -1 : static_cast<int64_t>(child->second);
}
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_trie_nodes(const Trie* tree) noexcept {
    return tree->nodes.size();
}
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_trie_add_child(
        Trie* tree,int64_t node,int64_t byte) noexcept {
    try {
        const auto next=tree->nodes.size();
        tree->nodes[node].children.emplace(static_cast<unsigned char>(byte),next);
        tree->nodes.emplace_back();
        return next;
    } catch (...) { return -1; }
}
std::optional<std::size_t> android_trie_find(const Trie& t,std::string_view text) {
    const auto node=laxis_reader_trie_find_node(&t,text.data(),0,text.size(),0);
    if (node<0) return std::nullopt;
    return static_cast<std::size_t>(node);
}
Value android_trie_insert(const Trie& original,const std::string& text,const Value& value) {
    validate_collection_data(value);
    auto result=std::make_shared<Trie>(original);
    const auto node=laxis_reader_trie_insert_node(result.get(),text.data(),0,text.size(),0);
    if (node==-1) throw Error("trie node limit exceeded");
    if (node<0) throw Error("could not allocate trie node");
    if (!result->nodes[node].value) ++result->entries;
    result->nodes[node].value=value;
    return AdvancedCollectionRef(result);
}
struct TriePrefixTransport {
    using Iter=std::map<unsigned char,std::size_t>::const_iterator;
    struct Frame { std::size_t node; Iter next,end; bool emitted; };
    const Trie& tree;
    std::vector<Frame> stack;
    std::string current;
    List values;
    std::exception_ptr failure;
    Frame frame(std::size_t node) const {
        const auto& children=tree.nodes[node].children;
        return {node,children.begin(),children.end(),false};
    }
};
extern "C" int64_t laxis_reader_trie_prefix_walk(TriePrefixTransport*);
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_trie_prefix_state(
        const TriePrefixTransport* context) noexcept {
    if (context->stack.empty()) return 0;
    const auto& top=context->stack.back();
    return 8+top.emitted+2*(top.next!=top.end)+4*context->tree.nodes[top.node].value.has_value();
}
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_trie_prefix_step(
        TriePrefixTransport* context,int64_t mode) noexcept {
    try {
        auto& top=context->stack.back();
        if (mode==0 || mode==1) {
            top.emitted=true;
            if (mode==1) context->values.emplace_back(context->current);
        } else if (mode==2) {
            auto [byte,node]=*top.next++;
            context->current.push_back(static_cast<char>(byte));
            context->stack.push_back(context->frame(node));
        } else {
            context->stack.pop_back();
            if (!context->stack.empty()) context->current.pop_back();
        }
        return 0;
    } catch (...) {
        context->failure=std::current_exception();
        return -1;
    }
}
Value android_trie_prefix(const Trie& t,const std::string& start) {
    const auto found=android_trie_find(t,start);
    if (!found) return List{};
    TriePrefixTransport projected{t,{},start,{},{}};
    projected.stack.push_back(projected.frame(*found));
    if (laxis_reader_trie_prefix_walk(&projected)) {
        if (projected.failure) std::rethrow_exception(projected.failure);
        throw Error("could not project trie prefix");
    }
    return std::move(projected.values);
}
Value android_trie_lookup(const Trie& t,const Value& item,const Value& fallback) {
    auto found=android_trie_find(t,android_trie_key(item));
    if (found && t.nodes[*found].value) return *t.nodes[*found].value;
    return fallback;
}
}
template<native_pair::LiteralTrie Operation>
Value native_pair::LiteralTrieEntry<Operation>::operator()(Runtime&,Environment&,const List& args) const {
    if constexpr (Operation==LiteralTrie::Make) {
        android_arity(args,0);
        return AdvancedCollectionRef(std::make_shared<Trie>());
    } else if constexpr (Operation==LiteralTrie::Insert) {
        android_arity(args,3);
        return android_trie_insert(android_trie_trie(args[0]),android_trie_key(args[1]),args[2]);
    } else if constexpr (Operation==LiteralTrie::Lookup) {
        if (args.size()!=2 && args.size()!=3) throw Error("expected trie, key and optional default");
        return android_trie_lookup(android_trie_trie(args[0]),args[1],args.size()==3 ? args[2] : Value(Nil{}));
    } else if constexpr (Operation==LiteralTrie::Prefix) {
        android_arity(args,2);
        return android_trie_prefix(android_trie_trie(args[0]),android_trie_key(args[1]));
    }
}
Value native_pair::fold_literal_trie(LiteralTrie observer,const Value& stored_key,const Value& stored_value,const List& query) {
    if (observer==LiteralTrie::Collection) return true;
    const auto value=android_trie_insert(Trie{},android_trie_key(stored_key),stored_value);
    const auto& t=android_trie_trie(value);
    if (observer==LiteralTrie::Lookup)
        return android_trie_lookup(t,query[0],query.size()==2?query[1]:Value(Nil{}));
    if (observer==LiteralTrie::Prefix) return android_trie_prefix(t,android_trie_key(query[0]));
    throw Error("invalid literal trie observer");
}
void install_trie(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind) {
    using namespace native_pair;
    bind("trie",LiteralTrieEntry<LiteralTrie::Make>{});
    bind("trie-insert",LiteralTrieEntry<LiteralTrie::Insert>{});
    bind("trie-lookup",LiteralTrieEntry<LiteralTrie::Lookup>{});
    bind("trie-prefix",LiteralTrieEntry<LiteralTrie::Prefix>{});
}
