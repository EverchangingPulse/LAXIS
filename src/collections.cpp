#include "lisp.hpp"
#include "advanced_collections.hpp"
#include <algorithm>

namespace lisp {
namespace {
bool references_runtime(const Value& v) {
    if (auto pair = std::get_if<Pair>(&v.data)) return (*pair)->managed;
    if(auto id=std::get_if<Symbol>(&v.data))return bool(id->lexical_context);
    if(auto collection=std::get_if<AdvancedCollectionRef>(&v.data))return *collection && !(*collection)->parallel_immutable();
    return std::holds_alternative<std::shared_ptr<NetworkSocket>>(v.data) || std::holds_alternative<ObjectRef>(v.data) || std::holds_alternative<std::shared_ptr<Function>>(v.data) || std::holds_alternative<std::shared_ptr<Canvas>>(v.data) || std::holds_alternative<std::shared_ptr<GraphicsWindow>>(v.data);
}
}
ConsCell::ConsCell(Value h, Value t) : head(std::move(h)), tail(std::move(t)), managed(references_runtime(head) || references_runtime(tail)) {}
Value::Value(List values) : data(Nil{}) {
    for (auto it = values.rbegin(); it != values.rend(); ++it) {
        Value tail;
        tail.data = std::move(data);
        data = std::make_shared<ConsCell>(std::move(*it), std::move(tail));
    }
}
ConsCell::~ConsCell() {
    auto* next = std::get_if<Pair>(&tail.data);
    while (next && *next && next->use_count() == 1) {
        auto owned = std::move(*next);
        tail = std::move(owned->tail);
        owned->tail = Unit{};
        owned.reset();
        next = std::get_if<Pair>(&tail.data);
    }
}
bool Value::operator==(const Value& other) const {
    std::vector<std::pair<const Value*, const Value*>> pending{{this, &other}};
    while (!pending.empty()) {
        auto [a,b] = pending.back(); pending.pop_back();
        if (a->data.index() != b->data.index()) return false;
        if (auto pair = std::get_if<Pair>(&a->data)) {
            auto& rhs = std::get<Pair>(b->data);
            if (*pair == rhs) continue;
            pending.emplace_back(&(*pair)->head, &rhs->head);
            pending.emplace_back(&(*pair)->tail, &rhs->tail);
        } else if (a->data != b->data) return false;
    }
    return true;
}
Value cons(const Value& head, const Value& tail) { return std::make_shared<ConsCell>(head, tail); }
Value car(const Value& value) {
    if (auto p = std::get_if<Pair>(&value.data)) return (*p)->head;
    if (std::holds_alternative<Nil>(value.data)) return Nil{};
    throw Error("car requires a list or pair");
}
Value cdr(const Value& value) {
    if (auto p = std::get_if<Pair>(&value.data)) return (*p)->tail;
    if (std::holds_alternative<Nil>(value.data)) return Nil{};
    throw Error("cdr requires a list or pair");
}
bool is_list(const Value& value) {
    auto* next = &value;
    while (auto p = std::get_if<Pair>(&next->data)) next = &(*p)->tail;
    return std::holds_alternative<Nil>(next->data);
}
List list(const Value& value) {
    List result;
    auto* next = &value;
    while (auto p = std::get_if<Pair>(&next->data)) { result.push_back((*p)->head); next = &(*p)->tail; }
    if (!std::holds_alternative<Nil>(next->data)) throw Error("expected proper list");
    return result;
}
namespace {
constexpr std::size_t collection_limit = 1000000;
constexpr std::size_t text_index_limit = 1024 * 1024;
std::string hash_key(const Value& key) {
    if (auto p = std::get_if<Symbol>(&key.data); p && !p->lexical_context) return "s" + p->name();
    if (auto p = std::get_if<Text>(&key.data)) return "t" + *p->storage;
    if (auto p = std::get_if<std::int64_t>(&key.data)) return "i" + std::to_string(*p);
    if (auto p = std::get_if<bool>(&key.data)) return *p ? "b1" : "b0";
    throw Error("dictionary key must be a plain symbol, string, i64 or Boolean");
}
void require_immutable_data(const Value& value) {
    if (references_runtime(value)) throw Error("collection values must contain only immutable data");
}
const HashMap& hash_map(const Value& value) {
    if (auto p = std::get_if<HashMapRef>(&value.data)) return **p;
    throw Error("expected dictionary");
}
void insert_entry(HashMap& map, const Value& key, const Value& value) {
    require_immutable_data(value);
    auto encoded = hash_key(key);
    if (map.entries.contains(encoded)) throw Error("duplicate dictionary key");
    if (map.entries.size() >= collection_limit) throw Error("dictionary size limit exceeded");
    map.entries.emplace(std::move(encoded), std::pair{key, value});
}
const TextLineIndex& line_index(const Value& value) {
    if (auto p = std::get_if<TextLineIndexRef>(&value.data)) return **p;
    throw Error("expected text-line-index");
}
void arity(const List& args, std::size_t n) { if (args.size() != n) throw Error("incorrect argument count"); }
void callable(const Value& value) { if (!std::holds_alternative<std::shared_ptr<Function>>(value.data)) throw Error("expected function"); }
}
void validate_collection_data(const Value& value) { require_immutable_data(value); }
void Runtime::install_collections(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind) {
    install_advanced_collections(bind);
    bind("dictionary", [](Runtime&, Environment&, const List& a) -> Value {
        if (a.size() % 2 != 0 || a.size() / 2 > collection_limit) throw Error("dictionary requires alternating keys and values");
        auto result = std::make_shared<HashMap>();
        result->entries.reserve(a.size() / 2);
        for (std::size_t i = 0; i < a.size(); i += 2) insert_entry(*result, a[i], a[i+1]);
        return HashMapRef(result);
    });
    bind("dictionary-from-pairs", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 1);
        auto result = std::make_shared<HashMap>();
        auto cursor = a[0];
        while (auto p = std::get_if<Pair>(&cursor.data)) {
            auto entry = (*p)->head;
            if (!std::holds_alternative<Pair>(entry.data)) throw Error("dictionary entry must be a cons pair");
            insert_entry(*result, car(entry), cdr(entry));
            auto next = (*p)->tail;
            cursor = std::move(next);
        }
        if (!std::holds_alternative<Nil>(cursor.data)) throw Error("dictionary-from-pairs requires a proper list");
        return HashMapRef(result);
    });
    bind("dictionary?", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 1); return std::holds_alternative<HashMapRef>(a[0].data);
    });
    bind("dictionary-get", [](Runtime&, Environment&, const List& a) -> Value {
        if (a.size() != 2 && a.size() != 3) throw Error("dictionary-get requires map, key and optional default");
        const auto& entries = hash_map(a[0]).entries;
        auto found = entries.find(hash_key(a[1]));
        if (found != entries.end()) return found->second.second;
        return a.size() == 3 ? a[2] : Value(Nil{});
    });
    bind("dictionary-contains?", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 2); return hash_map(a[0]).entries.contains(hash_key(a[1]));
    });
    bind("dictionary-size", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 1); return static_cast<std::int64_t>(hash_map(a[0]).entries.size());
    });
    bind("dictionary-items", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 1); List result;
        for (const auto& [key, entry] : hash_map(a[0]).entries) result.push_back(cons(entry.first, entry.second));
        return result;
    });
    bind("dictionary-set", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 3); require_immutable_data(a[2]);
        auto encoded = hash_key(a[1]);
        const auto& previous = hash_map(a[0]);
        if (previous.entries.size() >= collection_limit && !previous.entries.contains(encoded)) throw Error("dictionary size limit exceeded");
        auto result = std::make_shared<HashMap>(previous);
        result->entries.insert_or_assign(std::move(encoded), std::pair{a[1], a[2]});
        return HashMapRef(result);
    });
    bind("dictionary-remove", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 2); auto encoded = hash_key(a[1]);
        auto result = std::make_shared<HashMap>(hash_map(a[0]));
        result->entries.erase(encoded); return HashMapRef(result);
    });
    bind("text-line-index", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 1); auto text = std::get_if<Text>(&a[0].data);
        if (!text) throw Error("expected string");
        const auto& source = *text->storage;
        if (source.size() > text_index_limit) throw Error("text-line-index exceeds 1 MiB");
        auto result = std::make_shared<TextLineIndex>(TextLineIndex{*text, {}});
        if (!source.empty()) result->starts.push_back(0);
        for (std::size_t i = 0; i < source.size(); ++i)
            if (source[i] == '\n' && i + 1 < source.size()) result->starts.push_back(i + 1);
        return TextLineIndexRef(result);
    });
    bind("text-line-index?", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 1); return std::holds_alternative<TextLineIndexRef>(a[0].data);
    });
    bind("text-line-count", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 1); return static_cast<std::int64_t>(line_index(a[0]).starts.size());
    });
    bind("text-line-at", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 2); const auto& index = line_index(a[0]); auto line = integer(a[1]);
        if (line < 1 || static_cast<std::uint64_t>(line) > index.starts.size()) throw Error("line number out of bounds");
        auto offset = static_cast<std::size_t>(line - 1);
        const auto& source = *index.source.storage;
        auto start = index.starts[offset];
        auto end = offset + 1 < index.starts.size() ? index.starts[offset + 1] : source.size();
        if (end > start && source[end - 1] == '\n') --end;
        if (end > start && source[end - 1] == '\r') --end;
        return source.substr(start, end - start);
    });
    bind("cons", [](Runtime&, Environment&, const List& a) -> Value { arity(a, 2); return cons(a[0], a[1]); });
    bind("car", [](Runtime&, Environment&, const List& a) -> Value { arity(a, 1); return car(a[0]); });
    bind("cdr", [](Runtime&, Environment&, const List& a) -> Value { arity(a, 1); return cdr(a[0]); });
    bind("null?", [](Runtime&, Environment&, const List& a) -> Value { arity(a, 1); return std::holds_alternative<Nil>(a[0].data); });
    bind("cons?", [](Runtime&, Environment&, const List& a) -> Value { arity(a, 1); return std::holds_alternative<Pair>(a[0].data); });
    bind("list?", [](Runtime&, Environment&, const List& a) -> Value { arity(a, 1); return is_list(a[0]); });
    bind("eq?", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 2);
        if (auto p = std::get_if<Pair>(&a[0].data)) { auto q = std::get_if<Pair>(&a[1].data); return q && *p == *q; }
        return a[0] == a[1];
    });
    bind("length", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 1);
        std::int64_t size = 0;
        const Value* next = &a[0];
        while (auto pair = std::get_if<Pair>(&next->data)) { ++size; next = &(*pair)->tail; }
        if (!std::holds_alternative<Nil>(next->data)) throw Error("expected proper list");
        return size;
    });
    bind("append", [](Runtime&, Environment&, const List& a) -> Value {
        List result;
        for (const auto& value : a) { const auto& xs = list(value); result.insert(result.end(), xs.begin(), xs.end()); }
        return result;
    });
    bind("reverse", [](Runtime&, Environment&, const List& a) -> Value { arity(a, 1); auto xs = list(a[0]); std::reverse(xs.begin(), xs.end()); return xs; });
    bind("map", [](Runtime& rt, Environment& env, const List& a) -> Value {
        if (a.size() < 2) throw Error("map needs a function and at least one list");
        callable(a[0]);
        std::vector<List> inputs;
        for (std::size_t j = 1; j < a.size(); ++j) inputs.push_back(list(a[j]));
        std::size_t n = inputs[0].size();
        for (const auto& input : inputs) n = std::min(n, input.size());
        List result;
        result.reserve(n);
        List args(a.size() - 1);
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = 1; j < a.size(); ++j) args[j-1] = inputs[j-1][i];
            result.push_back(rt.invoke(a[0], args, env));
        }
        return result;
    });
    bind("filter", [](Runtime& rt, Environment& env, const List& a) -> Value {
        arity(a, 2); callable(a[0]); List result;
        for (const auto& value : list(a[1])) if (truth(rt.invoke(a[0], List{value}, env))) result.push_back(value);
        return result;
    });
    bind("reduce", [](Runtime& rt, Environment& env, const List& a) -> Value {
        if (a.size() != 2 && a.size() != 3) throw Error("reduce expects function, list and optional initial value");
        callable(a[0]); const auto& xs = list(a[1]);
        if (a.size() == 2 && xs.empty()) return rt.invoke(a[0], {}, env);
        Value result = a.size() == 3 ? a[2] : xs[0];
        for (std::size_t i = a.size() == 3 ? 0 : 1; i < xs.size(); ++i) result = rt.invoke(a[0], List{result, xs[i]}, env);
        return result;
    });
    bind("range", [](Runtime&, Environment&, const List& a) -> Value {
        if (a.empty() || a.size() > 3) throw Error("range expects end or start, end, optional step");
        auto start = a.size() == 1 ? 0 : integer(a[0]);
        auto end = integer(a[a.size() == 1 ? 0 : 1]);
        auto step = a.size() == 3 ? integer(a[2]) : 1;
        if (!step) throw Error("range step cannot be zero");
        List result;
        for (auto i = start; step > 0 ? i < end : i > end;) {
            if (result.size() >= 1000000) throw Error("range size limit exceeded");
            result.emplace_back(i);
            auto next = add(i, step);
            if (step > 0 ? next <= i : next >= i) break;
            i = next;
        }
        return result;
    });
}
}
