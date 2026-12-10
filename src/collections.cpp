#include "lisp.hpp"
#include "native-pair-bindings.hpp"
#include "managed-frame.hpp"
#include "advanced_collections.hpp"
#include "graph_collections.hpp"
#include "trie.hpp"
#include "bounded_queue.hpp"
#include <algorithm>
#ifdef LAXIS_COMPILED_COLLECTION_POLICY
#include <exception>
#include <map>
#include <mutex>
#include <unordered_map>
#endif

namespace lisp {
#ifdef LAXIS_COMPILED_COLLECTION_POLICY
#include "android-collection-transport.inc"
#endif
namespace {
bool references_runtime(const Value& v) {
    if (auto pair = std::get_if<Pair>(&v.data)) return (*pair)->managed;
    if(auto id=std::get_if<Symbol>(&v.data))return bool(id->lexical_context);
    if(auto collection=std::get_if<AdvancedCollectionRef>(&v.data))return *collection && !(*collection)->parallel_immutable();
    return std::holds_alternative<std::shared_ptr<NetworkSocket>>(v.data) || std::holds_alternative<ObjectRef>(v.data) || std::holds_alternative<std::shared_ptr<Function>>(v.data) || std::holds_alternative<std::shared_ptr<Canvas>>(v.data) || std::holds_alternative<std::shared_ptr<GraphicsWindow>>(v.data);
}
}
ConsCell::ConsCell(Value h, Value t) : head(std::move(h)), tail(std::move(t)), managed(references_runtime(head) || references_runtime(tail)) {}
namespace {
template<class Element>
Value make_list(std::size_t count, Element element) {
    Value result{Nil{}};
    while (count != 0) {
        auto head = element(--count);
        Value tail;
        tail.data = std::move(result.data);
        result.data = std::make_shared<ConsCell>(std::move(head), std::move(tail));
    }
    return result;
}
}
Value::Value(List values) : Value(make_list(values.size(), [&](auto i) { return std::move(values[i]); })) {}
Value native_pair::list_from_slots(std::span<const Value> slots, std::span<const unsigned char> indices) {
    return make_list(indices.size(), [&](auto i) {
        const auto ref=indices[i];
        if (ref>=slots.size()) throw Error("invalid native list element slot");
        return slots[ref];
    });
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
namespace {
void append_list_elements(List& result,const Value& value) {
    const auto* next = &value;
    while (const auto* p = std::get_if<Pair>(&next->data)) {
        result.push_back((*p)->head);
        next = &(*p)->tail;
    }
    if (!std::holds_alternative<Nil>(next->data)) throw Error("expected proper list");
}
}
List list(const Value& value) {
    List result;
    append_list_elements(result,value);
    return result;
}
Value native_pair::append_from_slots(std::span<const Value> slots, std::span<const unsigned char> indices) {
    List result;
    for (auto index:indices) {
        if (index>=slots.size()) throw Error("invalid native append operand slot");
        append_list_elements(result,slots[index]);
    }
    return result;
}
Value native_pair::template_from_slots(std::span<const Value> slots, std::span<const unsigned char> indices) {
    List result;
    result.reserve(indices.size());
    for (auto index:indices) {
        const auto slot=static_cast<unsigned char>(index & ~template_splice_flag);
        if (slot>=slots.size()) throw Error("invalid native template operand slot");
        if (index & template_splice_flag) append_list_elements(result,slots[slot]);
        else result.push_back(slots[slot]);
    }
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
TextLineIndex build_line_index(const Value& value) {
    const auto* text=std::get_if<Text>(&value.data);
    if (!text) throw Error("expected string");
    const auto& source=*text->storage;
    if (source.size()>text_index_limit) throw Error("text-line-index exceeds 1 MiB");
    TextLineIndex result{*text,{}};
    if (!source.empty()) result.starts.push_back(0);
    for (std::size_t i=0;i<source.size();++i)
        if (source[i]=='\n' && i+1<source.size()) result.starts.push_back(i+1);
    return result;
}
std::string text_line_at(const TextLineIndex& index,const Value& argument) {
    const auto line=integer(argument);
    if (line<1 || static_cast<std::uint64_t>(line)>index.starts.size())
        throw Error("line number out of bounds");
    const auto offset=static_cast<std::size_t>(line-1);
    const auto& source=*index.source.storage;
    const auto start=index.starts[offset];
    auto end=offset+1<index.starts.size() ? index.starts[offset+1] : source.size();
    if (end>start && source[end-1]=='\n') --end;
    if (end>start && source[end-1]=='\r') --end;
    return source.substr(start,end-start);
}
const TextLineIndex& line_index(const Value& value) {
    if (auto p = std::get_if<TextLineIndexRef>(&value.data)) return **p;
    throw Error("expected text-line-index");
}
void arity(const List& args, std::size_t n) { if (args.size() != n) throw Error("incorrect argument count"); }

template<native_pair::DictionaryCall Operation>
Value dictionary_eager(const List& a) {
    if constexpr (Operation==native_pair::DictionaryCall::Make) {
        if (a.size() % 2 != 0 || a.size() / 2 > collection_limit) throw Error("dictionary requires alternating keys and values");
        auto result = std::make_shared<HashMap>();
        result->entries.reserve(a.size() / 2);
        for (std::size_t i = 0; i < a.size(); i += 2) insert_entry(*result, a[i], a[i+1]);
        return HashMapRef(result);
    }
    else if constexpr (Operation==native_pair::DictionaryCall::FromPairs) {
        arity(a, 1);
        return native_pair::dictionary_from_pairs(a[0]);
    }
    else if constexpr (Operation==native_pair::DictionaryCall::Predicate) {
        arity(a, 1); return std::holds_alternative<HashMapRef>(a[0].data);
    }
    else if constexpr (Operation==native_pair::DictionaryCall::Get) {
        if (a.size() != 2 && a.size() != 3) throw Error("dictionary-get requires map, key and optional default");
        return native_pair::dictionary_get(a[0],a[1],a.size()==3 ? &a[2] : nullptr);
    }
    else if constexpr (Operation==native_pair::DictionaryCall::Contains) {
        arity(a, 2); return native_pair::dictionary_contains(a[0],a[1]);
    }
    else if constexpr (Operation==native_pair::DictionaryCall::Size) {
        arity(a, 1); return static_cast<std::int64_t>(hash_map(a[0]).entries.size());
    }
    else if constexpr (Operation==native_pair::DictionaryCall::Items) {
        arity(a, 1); List result;
        for (const auto& [key, entry] : hash_map(a[0]).entries) result.push_back(cons(entry.first, entry.second));
        return result;
    }
    else if constexpr (Operation==native_pair::DictionaryCall::Set) {
        arity(a, 3); require_immutable_data(a[2]);
        auto encoded = hash_key(a[1]);
        const auto& previous = hash_map(a[0]);
        if (previous.entries.size() >= collection_limit && !previous.entries.contains(encoded)) throw Error("dictionary size limit exceeded");
        auto result = std::make_shared<HashMap>(previous);
        result->entries.insert_or_assign(std::move(encoded), std::pair{a[1], a[2]});
        return HashMapRef(result);
    }
    else if constexpr (Operation==native_pair::DictionaryCall::Remove) {
        arity(a, 2); auto encoded = hash_key(a[1]);
        auto result = std::make_shared<HashMap>(hash_map(a[0]));
        result->entries.erase(encoded); return HashMapRef(result);
    }
}
template<native_pair::DictionaryCall Operation> struct DictionaryEntry {
    Value operator()(Runtime&, Environment&, const List& a) const { return dictionary_eager<Operation>(a); }
};
void callable(const Value&);
template<class Apply>
Value map_values(const List& a,Apply&& apply) {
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
        result.push_back(apply(args));
    }
    return result;
}
struct MapEntry {
    Value operator()(Runtime& rt,Environment& env,const List& a) const {
        return map_values(a,[&](const List& args){return rt.invoke(a[0],args,env);});
    }
};
template<class Apply>
Value filter_values(const List& a,Apply&& apply) {
    arity(a, 2); callable(a[0]); List result;
    // Validate the entire input before a predicate can produce side effects.
    if (!is_list(a[1])) throw Error("expected proper list");
    const Value* next = &a[1];
    while (const auto* pair = std::get_if<Pair>(&next->data)) {
        const auto& value = (*pair)->head;
        if (truth(apply(List{value}))) result.push_back(value);
        next = &(*pair)->tail;
    }
    return result;
}
struct FilterEntry {
    Value operator()(Runtime& rt,Environment& env,const List& a) const {
        return filter_values(a,[&](const List& args){return rt.invoke(a[0],args,env);});
    }
};
template<class Apply>
Value reduce_values(const List& a,Apply&& apply) {
    if (a.size() != 2 && a.size() != 3) throw Error("reduce expects function, list and optional initial value");
    callable(a[0]);
    if (!is_list(a[1])) throw Error("expected proper list");
    const Value* next = &a[1];
    Value result;
    if (a.size() == 3) {
        result = a[2];
    } else {
        const auto* first = std::get_if<Pair>(&next->data);
        if (!first) return apply({});
        result = (*first)->head;
        next = &(*first)->tail;
    }
    while (const auto* pair = std::get_if<Pair>(&next->data)) {
        result = apply(List{result,(*pair)->head});
        next = &(*pair)->tail;
    }
    return result;
}
struct ReduceEntry {
    Value operator()(Runtime& rt,Environment& env,const List& a) const {
        return reduce_values(a,[&](const List& args){return rt.invoke(a[0],args,env);});
    }
};
constexpr auto cons_entry = [](Runtime&, Environment&, const List& args) -> Value {
    arity(args, 2); return cons(args[0], args[1]);
};
constexpr auto car_entry = [](Runtime&, Environment&, const List& args) -> Value {
    arity(args, 1); return car(args[0]);
};
constexpr auto cdr_entry = [](Runtime&, Environment&, const List& args) -> Value {
    arity(args, 1); return cdr(args[0]);
};
constexpr auto is_cons_entry = [](Runtime&, Environment&, const List& args) -> Value {
    arity(args, 1); return native_pair::is_cons(args[0]);
};
constexpr auto is_null_entry = [](Runtime&, Environment&, const List& args) -> Value {
    arity(args, 1); return native_pair::is_null(args[0]);
};
constexpr auto is_list_entry = [](Runtime&, Environment&, const List& args) -> Value {
    arity(args, 1); return is_list(args[0]);
};
constexpr auto length_entry = [](Runtime&, Environment&, const List& args) -> Value {
    arity(args, 1); return native_pair::list_length(args[0]);
};
constexpr auto reverse_entry = [](Runtime&, Environment&, const List& args) -> Value {
    arity(args, 1); return native_pair::list_reverse(args[0]);
};
constexpr auto append_entry = [](Runtime&, Environment&, const List& args) -> Value {
    List result;
    for (const auto& value:args) append_list_elements(result,value);
    return result;
};
constexpr auto identity_equal_entry = [](Runtime&, Environment&, const List& args) -> Value {
    arity(args, 2);
    return native_pair::identity_equal(args[0],args[1]);
};
template<class Entry, bool Applies=false, bool Calls=false, bool Evaluates=false, class... OtherEntries>
bool contains_pair_entry(const Environment& env, const char* name, Entry, OtherEntries...) {
    for (auto scope=&env; scope; scope=scope->parent) {
        const auto bound=scope->bindings.find(name);
        if (bound==scope->bindings.end()) continue;
        const auto fn=std::get_if<std::shared_ptr<Function>>(&bound->second.data);
        if (!fn || !*fn || (*fn)->replacement || (*fn)->generic || (*fn)->macro || (*fn)->operative
                || (*fn)->evaluates_code!=Evaluates || (*fn)->evaluates_in_closure || (*fn)->applies_function!=Applies
                || (*fn)->calls_function!=Calls || (*fn)->symbol_macro) return false;
        return (*fn)->native.target<Entry>() != nullptr
            || (( (*fn)->native.target<OtherEntries>() != nullptr) || ...);
    }
    return false;
}
void callable(const Value& value) { if (!std::holds_alternative<std::shared_ptr<Function>>(value.data)) throw Error("expected function"); }
}
bool native_pair::canonical_filter(const Environment& env) {
    return contains_pair_entry(env,"filter",FilterEntry{});
}
Value native_pair::filter_using(const List& args,const std::function<Value(const List&)>& apply) {
    return filter_values(args,apply);
}
bool native_pair::is_canonical_append(const Function& fn) {
    return fn.native.target<std::decay_t<decltype(append_entry)>>() && !fn.replacement && !fn.generic &&
        !fn.macro && !fn.operative && !fn.symbol_macro && !fn.evaluates_code &&
        !fn.evaluates_in_closure && !fn.applies_function && !fn.calls_function;
}
bool native_pair::is_canonical_collection_callback(const Function& fn,unsigned arity) {
    // Authenticate the captured function value itself: later rebinding a
    // global name must not change the identity of an already selected callback.
    if (fn.replacement || fn.generic || fn.macro || fn.operative || fn.symbol_macro ||
        fn.evaluates_code || fn.evaluates_in_closure || fn.applies_function || fn.calls_function) return false;
    if (arity==1)
        return fn.native.target<std::decay_t<decltype(car_entry)>>() ||
               fn.native.target<std::decay_t<decltype(cdr_entry)>>() ||
               fn.native.target<std::decay_t<decltype(is_null_entry)>>() ||
               fn.native.target<NumberEntry>() || fn.native.target<StringEntry>() ||
               fn.native.target<SymbolEntry>();
    if (arity==2)
        return fn.native.target<std::decay_t<decltype(append_entry)>>() ||
               fn.native.target<TextPlusEntry>() || fn.native.target<AddEntry>() ||
               fn.native.target<SubtractEntry>() || fn.native.target<MultiplyEntry>();
    return false;
}
Value native_pair::reduce_using(const List& args,const std::function<Value(const List&)>& apply) {
    return reduce_values(args,apply);
}
bool native_pair::canonical_map(const Environment& env) {
    return contains_pair_entry(env,"map",MapEntry{});
}
Value native_pair::map_using(const List& args,const std::function<Value(const List&)>& apply) {
    return map_values(args,apply);
}
bool native_pair::canonical_map_list_pair(const Environment& env) {
    return contains_pair_entry(env,"map",MapEntry{}) && contains_pair_entry(env,"list",list_entry);
}
Value native_pair::map_list_pair(const Value& left,const Value& right) {
    // Public map first validates all inputs left-to-right, even unused tails.
    const auto left_size=list_length(left);
    const auto right_size=list_length(right);
    const auto rows=std::min(left_size,right_size);
    List result;
    result.reserve(static_cast<std::size_t>(rows));
    auto* a=&left;
    auto* b=&right;
    for (std::int64_t i=0;i<rows;++i) {
        const auto& lhs=*std::get<Pair>(a->data);
        const auto& rhs=*std::get<Pair>(b->data);
        // Share values, never cons-cell identity; the standard list
        // constructor propagates managed-value reachability.
        result.emplace_back(cons(lhs.head,cons(rhs.head,Nil{})));
        a=&lhs.tail;
        b=&rhs.tail;
    }
    return result;
}
void validate_collection_data(const Value& value) { require_immutable_data(value); }
std::int64_t native_pair::list_length(const Value& value) {
    std::int64_t size = 0;
    const auto* next = &value;
    while (const auto* pair = std::get_if<Pair>(&next->data)) {
        ++size;
        next = &(*pair)->tail;
    }
    if (!std::holds_alternative<Nil>(next->data)) throw Error("expected proper list");
    return size;
}
Value native_pair::list_reverse(const Value& value) {
    Value result = Nil{};
    const auto* next = &value;
    while (const auto* pair = std::get_if<Pair>(&next->data)) {
        result = cons((*pair)->head, result);
        next = &(*pair)->tail;
    }
    if (!std::holds_alternative<Nil>(next->data)) throw Error("expected proper list");
    return result;
}
bool native_pair::canonical_text_length(const Environment& env) {
    return contains_pair_entry(env, "text-length", TextLengthEntry{});
}
bool native_pair::canonical_text_codepoint_length(const Environment& env) {
    return contains_pair_entry(env, "text-codepoint-length", TextCodepointLengthEntry{});
}
bool native_pair::canonical_text_grapheme_length(const Environment& env) {
    return contains_pair_entry(env, "text-grapheme-length", TextGraphemeLengthEntry{});
}
bool native_pair::canonical_text_grapheme_slice(const Environment& env) {
    return contains_pair_entry(env, "text-grapheme-slice", TextGraphemeSliceEntry{});
}
bool native_pair::canonical_text_to_codepoints(const Environment& env) {
    return contains_pair_entry(env, "text->codepoints", TextToCodepointsEntry{});
}
bool native_pair::canonical_codepoints_to_text(const Environment& env) {
    return contains_pair_entry(env, "codepoints->text", CodepointsToTextEntry{});
}
bool native_pair::canonical_text_slice(const Environment& env, TextSliceKind kind) {
    return kind==TextSliceKind::Bytes
        ? contains_pair_entry(env, "text-slice", TextSliceEntry{})
        : contains_pair_entry(env, "text-utf8-slice", TextUtf8SliceEntry{});
}
bool native_pair::canonical_text_valid_utf8(const Environment& env) {
    return contains_pair_entry(env, "text-valid-utf8?", TextValidUtf8Entry{});
}
bool native_pair::canonical_text_codepoint_ref(const Environment& env) {
    return contains_pair_entry(env, "text-codepoint-ref", TextCodepointRefEntry{});
}
bool native_pair::canonical_text_codepoint_slice(const Environment& env) {
    return contains_pair_entry(env, "text-codepoint-slice", TextCodepointSliceEntry{});
}
bool native_pair::canonical_native_ir(const Environment& env,bool emit) {
    return emit ? contains_pair_entry(env,"native-emit-ir",NativeEmitIrEntry{})
                : contains_pair_entry(env,"native-ir",NativeIrEntry{});
}
bool native_pair::canonical_text_plus(const Environment& env) {
    return contains_pair_entry(env, "text+", TextPlusEntry{});
}
bool native_pair::canonical_text_search(const Environment& env, TextSearch operation) {
    const auto* name=text_search_name(operation);
    switch (operation) {
    case TextSearch::Find: return contains_pair_entry(env,name,TextSearchEntry<TextSearch::Find>{});
    case TextSearch::Contains:
        return contains_pair_entry(env,name,TextSearchEntry<TextSearch::Contains>{},TextSearchEntry<TextSearch::Contains,true>{});
    case TextSearch::Prefix:
        return contains_pair_entry(env,name,TextSearchEntry<TextSearch::Prefix>{},TextSearchEntry<TextSearch::Prefix,true>{});
    }
    return false;
}
bool native_pair::canonical_unit_predicate(const Environment& env) {
    return contains_pair_entry(env, "unit?", UnitEntry{});
}
const Value& native_pair::list_at(const Value& value, const Value& index_value) {
    auto index = std::get_if<std::int64_t>(&index_value.data);
    const Value* found = nullptr;
    const Value* next = &value;
    std::uint64_t position = 0;
    while (auto pair = std::get_if<Pair>(&next->data)) {
        if (index && *index >= 0 && position == static_cast<std::uint64_t>(*index)) found = &(*pair)->head;
        ++position;
        next = &(*pair)->tail;
    }
    if (!std::holds_alternative<Nil>(next->data)) throw Error("expected proper list");
    auto i = integer(index_value);
    if (i < 0 || !found) throw Error("index out of range");
    return *found;
}
const char* native_pair::literal_sequence_name(LiteralSequenceCall call) {
    switch (call) {
    case LiteralSequenceCall::WithAt: return "with-at";
    case LiteralSequenceCall::Range: return "range";
    case LiteralSequenceCall::Map: return "map";
    case LiteralSequenceCall::Mapcar: return "mapcar";
    case LiteralSequenceCall::Filter: return "filter";
    case LiteralSequenceCall::RemoveIfNot: return "remove-if-not";
    case LiteralSequenceCall::Reduce: return "reduce";
    case LiteralSequenceCall::ForList: return "for/list";
    }
    return "invalid sequence call";
}
bool native_pair::canonical_literal_sequence(const Environment& env,LiteralSequenceCall call) {
    const auto unshadowed_syntax=[&env](const char* name) {
        for (auto scope=&env;scope;scope=scope->parent) {
            const auto binding=scope->bindings.find(name);
            if (binding==scope->bindings.end()) continue;
            const auto* fn=std::get_if<std::shared_ptr<Function>>(&binding->second.data);
            return !fn || !*fn || !((*fn)->macro || (*fn)->operative) || (*fn)->symbol_macro;
        }
        return true;
    };
    switch (call) {
    case LiteralSequenceCall::WithAt: return contains_pair_entry(env,"with-at",WithAtEntry{});
    case LiteralSequenceCall::Range: return contains_pair_entry(env,"range",RangeEntry{});
    case LiteralSequenceCall::Map:
    case LiteralSequenceCall::Mapcar:
        return contains_pair_entry(env,literal_sequence_name(call),MapEntry{}) && unshadowed_syntax("fn");
    case LiteralSequenceCall::Filter:
    case LiteralSequenceCall::RemoveIfNot:
        return contains_pair_entry(env,literal_sequence_name(call),FilterEntry{}) && unshadowed_syntax("fn");
    case LiteralSequenceCall::Reduce: return contains_pair_entry(env,"reduce",ReduceEntry{});
    case LiteralSequenceCall::ForList: return unshadowed_syntax("for/list");
    }
    return false;
}
List native_pair::range_values(const List& a,std::size_t limit) {
    if (a.empty() || a.size() > 3) throw Error("range expects end or start, end, optional step");
    auto start = a.size() == 1 ? 0 : integer(a[0]);
    auto end = integer(a[a.size() == 1 ? 0 : 1]);
    auto step = a.size() == 3 ? integer(a[2]) : 1;
    if (!step) throw Error("range step cannot be zero");
    List result;
    for (auto i = start; step > 0 ? i < end : i > end;) {
        if (result.size() >= limit)
            throw Error(limit==1000000 ? "range size limit exceeded" : "native range result limit exceeded");
        result.emplace_back(i);
        auto next = add(i, step);
        if (step > 0 ? next <= i : next >= i) break;
        i = next;
    }
    return result;
}
Value native_pair::RangeEntry::operator()(Runtime&,Environment&,const List& args) const {
    return range_values(args);
}
bool native_pair::canonical_at(const Environment& env) {
    return contains_pair_entry(env, "at", AtEntry{});
}
bool native_pair::canonical_array(const Environment& env) {
    return contains_pair_entry(env, "array", ArrayEntry{});
}
bool native_pair::canonical_array_size(const Environment& env) {
    return contains_pair_entry(env, "array-size", ArraySizeEntry{});
}
bool native_pair::canonical_sequence_projection(const Environment& env, ProjectedSequence kind, SequenceBinding binding) {
    const auto matches=[&]<ProjectedSequence Kind>() {
        constexpr bool array=Kind==ProjectedSequence::Array;
        switch (binding) {
            case SequenceBinding::Construct:
                if constexpr (array) return canonical_array(env);
                else return contains_pair_entry(env,"vector",ProjectedSequenceEntry<Kind,SequenceBinding::Construct>{});
            case SequenceBinding::FromList:
                return contains_pair_entry(env,array?"list->array":"list->vector",ProjectedSequenceEntry<Kind,SequenceBinding::FromList>{});
            case SequenceBinding::ToList:
                return contains_pair_entry(env,array?"array->list":"vector->list",ProjectedSequenceEntry<Kind,SequenceBinding::ToList>{});
            case SequenceBinding::Predicate:
                return contains_pair_entry(env,array?"array?":"vector?",ProjectedSequenceEntry<Kind,SequenceBinding::Predicate>{});
            case SequenceBinding::Size:
                if constexpr (array) return canonical_array_size(env);
                else return contains_pair_entry(env,"vector-size",ProjectedSequenceEntry<Kind,SequenceBinding::Size>{});
        }
        return false;
    };
    switch (kind) {
        case ProjectedSequence::Array: return matches.template operator()<ProjectedSequence::Array>();
        case ProjectedSequence::Vector: return matches.template operator()<ProjectedSequence::Vector>();
    }
    return false;
}
bool native_pair::canonical_literal_tuple(const Environment& env, LiteralTuple operation) {
    const auto constructor=[&] {
        return contains_pair_entry(env,"tuple",TupleEntry<TupleBinding::Constructor>{});
    };
    switch (operation) {
        case LiteralTuple::ToList:
            return contains_pair_entry(env,"tuple->list",TupleEntry<TupleBinding::ToList>{}) && constructor();
        case LiteralTuple::QuotedToList:
            return contains_pair_entry(env,"tuple->list",TupleEntry<TupleBinding::ToList>{})
                && contains_pair_entry(env,"list->tuple",TupleEntry<TupleBinding::FromList>{});
        case LiteralTuple::Predicate:
            return contains_pair_entry(env,"tuple?",TupleEntry<TupleBinding::IsTuple>{}) && constructor();
        case LiteralTuple::Size:
            return contains_pair_entry(env,"tuple-size",TupleEntry<TupleBinding::Size>{}) && constructor();
    }
    return false;
}
const char* native_pair::deque_call_name(DequeCall call) {
    switch (call) {
    case DequeCall::Make: return "deque";
    case DequeCall::FromList: return "list->deque";
    case DequeCall::ToList: return "deque->list";
    case DequeCall::IsDeque: return "deque?";
    case DequeCall::Size: return "deque-size";
    case DequeCall::Back: return "deque-back";
    case DequeCall::Empty: return "deque-empty?";
    }
    throw Error("invalid native deque call");
}
bool native_pair::canonical_deque_call(const Environment& env, DequeCall call) {
    const auto* name=deque_call_name(call);
    switch (call) {
    case DequeCall::Make: return contains_pair_entry(env,name,DequeEntry<DequeCall::Make>{});
    case DequeCall::FromList: return contains_pair_entry(env,name,DequeEntry<DequeCall::FromList>{});
    case DequeCall::ToList: return contains_pair_entry(env,name,DequeEntry<DequeCall::ToList>{});
    case DequeCall::IsDeque: return contains_pair_entry(env,name,DequeEntry<DequeCall::IsDeque>{});
    case DequeCall::Size: return contains_pair_entry(env,name,DequeEntry<DequeCall::Size>{});
    case DequeCall::Back: return contains_pair_entry(env,name,DequeEntry<DequeCall::Back>{});
    case DequeCall::Empty: {
        const auto* closure=canonical_empty_predicate(env,name,"deque-size");
        return closure && canonical_deque_call(*closure,DequeCall::Size);
    }
    }
    return false;
}
bool native_pair::canonical_queue(const Environment& env, QueueOperation operation) {
    switch (operation) {
        case QueueOperation::Make: return contains_pair_entry(env,"queue",QueueEntry<QueueOperation::Make>{});
        case QueueOperation::FromList: return contains_pair_entry(env,"list->queue",QueueEntry<QueueOperation::FromList>{});
        case QueueOperation::ToList: return contains_pair_entry(env,"queue->list",QueueEntry<QueueOperation::ToList>{});
        case QueueOperation::Predicate: return contains_pair_entry(env,"queue?",QueueEntry<QueueOperation::Predicate>{});
        case QueueOperation::Size: return contains_pair_entry(env,"queue-size",QueueEntry<QueueOperation::Size>{});
        case QueueOperation::Enqueue: return contains_pair_entry(env,"queue-enqueue",QueueEntry<QueueOperation::Enqueue>{});
        case QueueOperation::Dequeue: return contains_pair_entry(env,"queue-dequeue",QueueEntry<QueueOperation::Dequeue>{});
        case QueueOperation::Peek: return contains_pair_entry(env,"queue-peek",QueueEntry<QueueOperation::Peek>{});
        case QueueOperation::Empty: {
            const auto* closure=canonical_empty_predicate(env,"queue-empty?","queue-size");
            return closure && canonical_queue(*closure,QueueOperation::Size);
        }
    }
    return false;
}
bool native_pair::canonical_stack_binding(const Environment& env, StackBinding operation) {
    switch (operation) {
        case StackBinding::Make: return contains_pair_entry(env,"stack",StackEntry<StackBinding::Make>{});
        case StackBinding::FromList: return contains_pair_entry(env,"list->stack",StackEntry<StackBinding::FromList>{});
        case StackBinding::ToList: return contains_pair_entry(env,"stack->list",StackEntry<StackBinding::ToList>{});
        case StackBinding::Predicate: return contains_pair_entry(env,"stack?",StackEntry<StackBinding::Predicate>{});
        case StackBinding::Push: return contains_pair_entry(env,"stack-push",StackEntry<StackBinding::Push>{});
        case StackBinding::Pop: return contains_pair_entry(env,"stack-pop",StackEntry<StackBinding::Pop>{});
        case StackBinding::Peek: return contains_pair_entry(env,"stack-peek",StackEntry<StackBinding::Peek>{});
        case StackBinding::Size: return contains_pair_entry(env,"stack-size",StackEntry<StackBinding::Size>{});
    }
    return false;
}
bool native_pair::canonical_sorted_dictionary(const Environment& env, SortedDictionary operation, bool red_black_alias) {
    using Op=SortedDictionary;
    const auto index=static_cast<unsigned>(operation);
    if (index>=static_cast<unsigned>(Op::Count)) return false;
    const auto* name=red_black_alias ? red_black_tree_names[index] : sorted_dictionary_names[index];
    switch (operation) {
    case Op::Make: return contains_pair_entry(env,name,SortedDictionaryEntry<Op::Make>{});
    case Op::FromPairs: return contains_pair_entry(env,name,SortedDictionaryEntry<Op::FromPairs>{});
    case Op::Get: return contains_pair_entry(env,name,SortedDictionaryEntry<Op::Get>{});
    case Op::Contains: return contains_pair_entry(env,name,SortedDictionaryEntry<Op::Contains>{});
    case Op::Set: return contains_pair_entry(env,name,SortedDictionaryEntry<Op::Set>{});
    case Op::Remove: return contains_pair_entry(env,name,SortedDictionaryEntry<Op::Remove>{});
    case Op::Items: return contains_pair_entry(env,name,SortedDictionaryEntry<Op::Items>{});
    case Op::Min: return contains_pair_entry(env,name,SortedDictionaryEntry<Op::Min>{});
    case Op::Max: return contains_pair_entry(env,name,SortedDictionaryEntry<Op::Max>{});
    case Op::Valid: return contains_pair_entry(env,name,SortedDictionaryEntry<Op::Valid>{});
    case Op::Predicate: return contains_pair_entry(env,name,SortedDictionaryEntry<Op::Predicate>{});
    case Op::Size: return contains_pair_entry(env,name,SortedDictionaryEntry<Op::Size>{});
    case Op::Empty: {
        const auto* closure=canonical_empty_predicate(env,name,"sorted-dictionary-size");
        return closure && canonical_sorted_dictionary(*closure,Op::Size);
    }
    case Op::Keys:
    case Op::Values: {
        const auto found=env.bindings.find(name);
        if (found==env.bindings.end()) return false;
        const auto* bound=std::get_if<std::shared_ptr<Function>>(&found->second.data);
        if (!bound || !*bound) return false;
        const auto& fn=**bound;
        if (!fn.closure || fn.closure->parent || !fn.closure->active || fn.native || fn.replacement ||
            fn.generic || fn.macro || fn.symbol_macro || fn.operative || fn.evaluates_code ||
            fn.evaluates_in_closure || fn.applies_function || fn.calls_function || fn.params.size()!=1 ||
            fn.params[0]!="collection" || fn.types.size()!=1 || !fn.types[0].empty() ||
            !fn.result_type.empty() || !fn.rest_parameter.empty() || !fn.caller_parameter.empty() ||
            fn.returned_parameter || fn.body.size()!=1) return false;
        const auto cell=[](const Value& value)->const ConsCell* {
            const auto* pair=std::get_if<Pair>(&value.data);
            return pair ? pair->get() : nullptr;
        };
        const auto named=[](const Value& value,std::string_view expected) {
            const auto* symbol=std::get_if<Symbol>(&value.data);
            return symbol && !symbol->lexical_context && symbol->name()==expected;
        };
        const auto nil=[](const Value& value) { return std::holds_alternative<Nil>(value.data); };
        const auto* map=cell(fn.body.front());
        const auto* args=map ? cell(map->tail) : nullptr;
        const auto* source=args ? cell(args->tail) : nullptr;
        const auto* items=source ? cell(source->head) : nullptr;
        const auto* parameter=items ? cell(items->tail) : nullptr;
        const auto keys=operation==Op::Keys;
        return map && named(map->head,"map") && args && named(args->head,keys ? "car" : "cdr")
            && source && nil(source->tail) && items && named(items->head,"sorted-dictionary-items")
            && parameter && named(parameter->head,fn.params[0]) && nil(parameter->tail)
            && contains_pair_entry(*fn.closure,"map",MapEntry{})
            && bindings_match(*fn.closure,mask(keys ? Primitive::Car : Primitive::Cdr))
            && canonical_sorted_dictionary(*fn.closure,Op::Items);
    }
    case Op::Count: return false;
    }
    return false;
}
bool native_pair::canonical_shared_lazy_array(const Environment& env) {
    return contains_pair_entry(env,"shared-lazy-array",SharedLazyArrayEntry{});
}
bool native_pair::canonical_shared_lazy_array_predicate(const Environment& env) {
    return contains_pair_entry(env,"%shared-lazy-array?",SharedLazyArrayPredicateEntry{});
}
bool native_pair::canonical_lazy_builder_call(const Environment& env,LazyBuilderCall operation) {
    switch (operation) {
    case LazyBuilderCall::Make: return contains_pair_entry(env,"lazy-builder",LazyBuilderEntry<LazyBuilderCall::Make>{});
    case LazyBuilderCall::Contribute: return contains_pair_entry(env,"lazy-contribute!",LazyBuilderEntry<LazyBuilderCall::Contribute>{});
    case LazyBuilderCall::Seal: return contains_pair_entry(env,"lazy-seal!",LazyBuilderEntry<LazyBuilderCall::Seal>{});
    }
    return false;
}
bool native_pair::canonical_array_ref(const Environment& env) {
    return contains_pair_entry(env, "array-ref", ArrayRefEntry{});
}
const Environment* native_pair::canonical_empty_predicate(const Environment& env, const char* predicate, const char* size) {
    auto entry=env.bindings.find(predicate);
    if (entry==env.bindings.end()) return nullptr;
    auto bound=std::get_if<std::shared_ptr<Function>>(&entry->second.data);
    if (!bound || !*bound) return nullptr;
    const auto& fn=**bound;
    if (!fn.closure || fn.closure->parent || !fn.closure->active || fn.native || fn.replacement || fn.generic || fn.macro || fn.symbol_macro
        || fn.operative || fn.evaluates_code || fn.evaluates_in_closure || fn.applies_function
        || fn.calls_function || fn.params.size()!=1 || fn.params[0]!="collection"
        || fn.types.size()!=1 || !fn.types[0].empty() || !fn.result_type.empty()
        || !fn.rest_parameter.empty() || !fn.caller_parameter.empty() || fn.returned_parameter
        || fn.body.size()!=1) return nullptr;
    // Cursor checks match the ordinary Lisp wrapper without constructing a list.
    const auto pair=[](const Value& value)->const ConsCell* {
        const auto* cell=std::get_if<Pair>(&value.data);
        return cell ? cell->get() : nullptr;
    };
    const auto name=[](const Value& value,std::string_view expected) {
        const auto* symbol=std::get_if<Symbol>(&value.data);
        return symbol && !symbol->lexical_context && symbol->name()==expected;
    };
    const auto* call=pair(fn.body[0]);
    const auto* args=call ? pair(call->tail) : nullptr;
    const auto* limit=args ? pair(args->tail) : nullptr;
    const auto* measured=args ? pair(args->head) : nullptr;
    const auto* argument=measured ? pair(measured->tail) : nullptr;
    const auto* zero=limit ? std::get_if<std::int64_t>(&limit->head.data) : nullptr;
    return call && name(call->head,"=") && argument && name(measured->head,size)
        && name(argument->head,fn.params[0]) && std::holds_alternative<Nil>(argument->tail.data)
        && zero && *zero==0 && std::holds_alternative<Nil>(limit->tail.data)
        && bindings_match(*fn.closure,mask(Primitive::NumericEqual)) ? fn.closure : nullptr;
}
bool native_pair::canonical_empty_sequence(const Environment& env, EmptySequence kind) {
    switch (kind) {
        case EmptySequence::Vector: {
            const auto* closure=canonical_empty_predicate(env,"vector-empty?","vector-size");
            return closure && canonical_sequence_projection(env,ProjectedSequence::Vector,SequenceBinding::Construct)
                && canonical_sequence_projection(*closure,ProjectedSequence::Vector,SequenceBinding::Size);
        }
        case EmptySequence::Tuple: {
            const auto* closure=canonical_empty_predicate(env,"tuple-empty?","tuple-size");
            return closure && contains_pair_entry(env,"tuple",TupleEntry<TupleBinding::Constructor>{})
                && contains_pair_entry(*closure,"tuple-size",TupleEntry<TupleBinding::Size>{});
        }
    }
    return false;
}
bool native_pair::canonical_linear(const Environment& env, LinearOperation operation) {
    switch (operation) {
    case LinearOperation::DequeBack:
        return canonical_deque_call(env,DequeCall::Back) && canonical_deque_call(env,DequeCall::Make);
    case LinearOperation::QueueEnqueue:
    case LinearOperation::QueueDequeue:
        return canonical_queue(env,QueueOperation::ToList)
            && canonical_queue(env,operation==LinearOperation::QueueEnqueue ? QueueOperation::Enqueue : QueueOperation::Dequeue)
            && canonical_queue(env,QueueOperation::Make);
    case LinearOperation::QueuePeek:
        return canonical_queue(env,QueueOperation::Peek) && canonical_queue(env,QueueOperation::Make);
    case LinearOperation::StackPush:
    case LinearOperation::StackPop:
        return canonical_stack_binding(env,StackBinding::ToList)
            && canonical_stack_binding(env,operation==LinearOperation::StackPush ? StackBinding::Push : StackBinding::Pop)
            && canonical_stack_binding(env,StackBinding::Make);
    case LinearOperation::StackPeek:
        return canonical_stack_binding(env,StackBinding::Peek) && canonical_stack_binding(env,StackBinding::Make);
    case LinearOperation::StackEmpty: {
        const auto* closure=canonical_empty_predicate(env,"stack-empty?","stack-size");
        return closure && canonical_stack_binding(*closure,StackBinding::Size)
            && canonical_stack_binding(env,StackBinding::Make);
    }
    case LinearOperation::CollectionPredicate:
        return contains_pair_entry(env,"collection?",CollectionEntry{}) && canonical_array(env);
    case LinearOperation::VectorLength:
        // The Lisp alias captures the original function, not the current spelling vector-size.
        return contains_pair_entry(env,"vector-length",ProjectedSequenceEntry<ProjectedSequence::Vector,SequenceBinding::Size>{})
            && canonical_sequence_projection(env,ProjectedSequence::Vector,SequenceBinding::Construct);
    }
    return false;
}
bool native_pair::canonical_literal_indexed(const Environment& env, LiteralIndexed operation) {
    const auto* name=literal_indexed_name(operation);
    switch(operation) {
    case LiteralIndexed::VectorRef: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::VectorRef>{});
    case LiteralIndexed::TupleRef: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::TupleRef>{});
    case LiteralIndexed::DequeRef: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::DequeRef>{});
    case LiteralIndexed::DequeFront: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::DequeFront>{});
    case LiteralIndexed::VectorSet: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::VectorSet>{});
    case LiteralIndexed::ArraySet: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::ArraySet>{});
    case LiteralIndexed::DequeSet: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::DequeSet>{});
    case LiteralIndexed::ArrayInsert: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::ArrayInsert>{});
    case LiteralIndexed::ArrayRemove: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::ArrayRemove>{});
    case LiteralIndexed::ArrayAppend: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::ArrayAppend>{});
    case LiteralIndexed::ArrayPop: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::ArrayPop>{});
    case LiteralIndexed::DequeAppend: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::DequeAppend>{});
    case LiteralIndexed::DequePrepend: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::DequePrepend>{});
    case LiteralIndexed::DequePop: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::DequePop>{});
    case LiteralIndexed::DequePopFront: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::DequePopFront>{});
    case LiteralIndexed::DequeRotate: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::DequeRotate>{});
    case LiteralIndexed::MakeVector: return contains_pair_entry(env,name,LiteralIndexedEntry<LiteralIndexed::MakeVector>{});
    }
    return false;
}
bool native_pair::canonical_literal_indexed_constructor(const Environment& env, LiteralIndexed operation, bool filled) {
    if (filled) return operation==LiteralIndexed::VectorRef && canonical_literal_indexed(env,LiteralIndexed::MakeVector);
    const auto kind=std::string_view(literal_indexed_kind(operation));
    if (kind=="array") return canonical_array(env);
    if (kind=="vector") return canonical_sequence_projection(env,ProjectedSequence::Vector,SequenceBinding::Construct);
    if (kind=="deque") return canonical_deque_call(env,DequeCall::Make);
    if (kind=="tuple") return contains_pair_entry(env,"tuple",TupleEntry<TupleBinding::Constructor>{});
    return false;
}
bool native_pair::canonical_literal_indexed_observer(const Environment& env, LiteralIndexed operation) {
    const auto kind=std::string_view(literal_indexed_kind(operation));
    if (kind=="deque") return canonical_deque_call(env,DequeCall::ToList);
    if (kind=="array" || kind=="vector")
        return canonical_sequence_projection(env,kind=="array"?ProjectedSequence::Array:ProjectedSequence::Vector,SequenceBinding::ToList);
    return false;
}
Value native_pair::literal_dictionary_call(DictionaryCall call,const List& a) {
    switch (call) {
        case DictionaryCall::Make: return dictionary_eager<DictionaryCall::Make>(a);
        case DictionaryCall::FromPairs: return dictionary_eager<DictionaryCall::FromPairs>(a);
        case DictionaryCall::Predicate: return dictionary_eager<DictionaryCall::Predicate>(a);
        case DictionaryCall::Get: return dictionary_eager<DictionaryCall::Get>(a);
        case DictionaryCall::Contains: return dictionary_eager<DictionaryCall::Contains>(a);
        case DictionaryCall::Size: return dictionary_eager<DictionaryCall::Size>(a);
        case DictionaryCall::Items: return dictionary_eager<DictionaryCall::Items>(a);
        case DictionaryCall::Set: return dictionary_eager<DictionaryCall::Set>(a);
        case DictionaryCall::Remove: return dictionary_eager<DictionaryCall::Remove>(a);
        case DictionaryCall::Keys:
        case DictionaryCall::Values: {
            arity(a,1);
            List result;
            for (const auto& [key,entry]:hash_map(a[0]).entries)
                result.push_back(call==DictionaryCall::Keys ? entry.first : entry.second);
            return result;
        }
    }
    throw Error("invalid literal dictionary call");
}
namespace {
bool dictionary_projection_wrapper(const Environment& env, bool keys) {
    auto entry=env.bindings.find(keys ? "dictionary-keys" : "dictionary-values");
    if (entry==env.bindings.end()) return false;
    auto bound=std::get_if<std::shared_ptr<Function>>(&entry->second.data);
    if (!bound || !*bound) return false;
    const auto& fn=**bound;
    if (!fn.closure || fn.closure->parent || !fn.closure->active || fn.native || fn.replacement ||
        fn.generic || fn.macro || fn.symbol_macro || fn.operative || fn.evaluates_code ||
        fn.evaluates_in_closure || fn.applies_function || fn.calls_function || fn.params.size()!=1 ||
        fn.params[0]!="collection" || fn.types.size()!=1 || !fn.types[0].empty() ||
        !fn.result_type.empty() || !fn.rest_parameter.empty() || !fn.caller_parameter.empty() ||
        fn.returned_parameter || fn.body.size()!=1) return false;
    const auto pair=[](const Value& value)->const ConsCell* {
        const auto* cell=std::get_if<Pair>(&value.data);
        return cell ? cell->get() : nullptr;
    };
    const auto name=[](const Value& value,std::string_view expected) {
        const auto* symbol=std::get_if<Symbol>(&value.data);
        return symbol && !symbol->lexical_context && symbol->name()==expected;
    };
    const auto* call=pair(fn.body[0]);
    const auto* args=call ? pair(call->tail) : nullptr;
    const auto* rest=args ? pair(args->tail) : nullptr;
    const auto* items=rest ? pair(rest->head) : nullptr;
    const auto* parameter=items ? pair(items->tail) : nullptr;
    using native_pair::DictionaryCall;
    using native_pair::Primitive;
    return call && name(call->head,"map") && args && name(args->head,keys ? "car" : "cdr")
        && parameter && name(items->head,"dictionary-items") && name(parameter->head,fn.params[0])
        && std::holds_alternative<Nil>(parameter->tail.data) && std::holds_alternative<Nil>(rest->tail.data)
        && contains_pair_entry(*fn.closure,"map",MapEntry{})
        && native_pair::bindings_match(*fn.closure,native_pair::mask(keys ? Primitive::Car : Primitive::Cdr))
        && native_pair::canonical_dictionary_call(*fn.closure,DictionaryCall::Items);
}
}
Value native_pair::dictionary_get(const Value& map,const Value& key,const Value* fallback) {
    const auto& entries=hash_map(map).entries;
    const auto found=entries.find(hash_key(key));
    if (found!=entries.end()) return found->second.second;
    return fallback ? *fallback : Value(Nil{});
}
bool native_pair::dictionary_contains(const Value& map,const Value& key) {
    return hash_map(map).entries.contains(hash_key(key));
}
Value native_pair::dictionary_from_pairs(const Value& pairs) {
    auto result = std::make_shared<HashMap>();
    auto cursor = pairs;
    while (auto p = std::get_if<Pair>(&cursor.data)) {
        auto entry = (*p)->head;
        if (!std::holds_alternative<Pair>(entry.data)) throw Error("dictionary entry must be a cons pair");
        insert_entry(*result, car(entry), cdr(entry));
        auto next = (*p)->tail;
        cursor = std::move(next);
    }
    if (!std::holds_alternative<Nil>(cursor.data)) throw Error("dictionary-from-pairs requires a proper list");
    return HashMapRef(result);
}
bool native_pair::canonical_dictionary_call(const Environment& env,DictionaryCall call) {
    switch (call) {
        case DictionaryCall::Make: return contains_pair_entry(env,"dictionary",DictionaryEntry<DictionaryCall::Make>{});
        case DictionaryCall::FromPairs: return contains_pair_entry(env,"dictionary-from-pairs",DictionaryEntry<DictionaryCall::FromPairs>{});
        case DictionaryCall::Predicate: return contains_pair_entry(env,"dictionary?",DictionaryEntry<DictionaryCall::Predicate>{});
        case DictionaryCall::Get: return contains_pair_entry(env,"dictionary-get",DictionaryEntry<DictionaryCall::Get>{});
        case DictionaryCall::Contains: return contains_pair_entry(env,"dictionary-contains?",DictionaryEntry<DictionaryCall::Contains>{});
        case DictionaryCall::Size: return contains_pair_entry(env,"dictionary-size",DictionaryEntry<DictionaryCall::Size>{});
        case DictionaryCall::Items: return contains_pair_entry(env,"dictionary-items",DictionaryEntry<DictionaryCall::Items>{});
        case DictionaryCall::Set: return contains_pair_entry(env,"dictionary-set",DictionaryEntry<DictionaryCall::Set>{});
        case DictionaryCall::Remove: return contains_pair_entry(env,"dictionary-remove",DictionaryEntry<DictionaryCall::Remove>{});
        case DictionaryCall::Keys: return dictionary_projection_wrapper(env,true);
        case DictionaryCall::Values: return dictionary_projection_wrapper(env,false);
    }
    return false;
}
const Environment* native_pair::canonical_linked_reverse(const Environment& env, const char* name,
                                                           const char* to_list, const char* from_list) {
    const auto entry=env.bindings.find(name);
    if (entry==env.bindings.end()) return nullptr;
    const auto* bound=std::get_if<std::shared_ptr<Function>>(&entry->second.data);
    if (!bound || !*bound) return nullptr;
    const auto& fn=**bound;
    if (!fn.closure || fn.closure->parent || !fn.closure->active || fn.native || fn.replacement || fn.generic || fn.macro || fn.symbol_macro
        || fn.operative || fn.evaluates_code || fn.evaluates_in_closure || fn.applies_function
        || fn.calls_function || fn.params.size()!=1 || fn.params[0]!="collection"
        || fn.types.size()!=1 || !fn.types[0].empty() || !fn.result_type.empty()
        || !fn.rest_parameter.empty() || !fn.caller_parameter.empty() || fn.returned_parameter
        || fn.body.size()!=1) return nullptr;
    const auto is_name=[](const Value& value,std::string_view expected) {
        const auto* symbol=std::get_if<Symbol>(&value.data);
        return symbol && !symbol->lexical_context && symbol->name()==expected;
    };
    const auto unary_argument=[&](const Value& call,std::string_view expected)->const Value* {
        const auto* head=std::get_if<Pair>(&call.data);
        if (!head || !*head || !is_name((*head)->head,expected)) return nullptr;
        const auto* arg=std::get_if<Pair>(&(*head)->tail.data);
        return arg && *arg && std::holds_alternative<Nil>((*arg)->tail.data) ? &(*arg)->head : nullptr;
    };
    const auto* from=unary_argument(fn.body[0],from_list);
    const auto* reversed=from ? unary_argument(*from,"reverse") : nullptr;
    const auto* to=reversed ? unary_argument(*reversed,to_list) : nullptr;
    return to && is_name(*to,fn.params[0]) && bindings_match(*fn.closure,mask(Primitive::Reverse)) ? fn.closure : nullptr;
}
bool native_pair::canonical_circular_call(const Environment& env, CircularCall op) {
    switch (op) {
        case CircularCall::Empty: {
            const auto* closure=canonical_empty_predicate(env,"circular-list-empty?","circular-list-size");
            return closure && canonical_circular_call(*closure,CircularCall::Size);
        }
        case CircularCall::Reverse: {
            const auto* closure=canonical_linked_reverse(env,"circular-list-reverse","circular-list->list","list->circular-list");
            return closure && canonical_circular_call(*closure,CircularCall::ToList)
                && canonical_circular_call(*closure,CircularCall::FromList);
        }
        case CircularCall::Make: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::Make>{});
        case CircularCall::FromList: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::FromList>{});
        case CircularCall::ToList: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::ToList>{});
        case CircularCall::Predicate: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::Predicate>{});
        case CircularCall::Size: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::Size>{});
        case CircularCall::Ref: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::Ref>{});
        case CircularCall::Set: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::Set>{});
        case CircularCall::Append: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::Append>{});
        case CircularCall::Prepend: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::Prepend>{});
        case CircularCall::PopBack: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::PopBack>{});
        case CircularCall::PopFront: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::PopFront>{});
        case CircularCall::Insert: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::Insert>{});
        case CircularCall::Remove: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::Remove>{});
        case CircularCall::Rotate: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::Rotate>{});
        case CircularCall::Front: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::Front>{});
        case CircularCall::Back: return contains_pair_entry(env,circular_call_name(op),CircularEntry<CircularCall::Back>{});
        default: return false;
    }
}
const char* native_pair::doubly_list_name(DoublyListCall call) {
    switch (call) {
        case DoublyListCall::Make: return "doubly-linked-list";
        case DoublyListCall::FromList: return "list->doubly-linked-list";
        case DoublyListCall::ToList: return "doubly-linked-list->list";
        case DoublyListCall::Predicate: return "doubly-linked-list?";
        case DoublyListCall::Size: return "doubly-linked-list-size";
        case DoublyListCall::Empty: return "doubly-linked-list-empty?";
        case DoublyListCall::Ref: return "doubly-linked-list-ref";
        case DoublyListCall::Set: return "doubly-linked-list-set";
        case DoublyListCall::Append: return "doubly-linked-list-append";
        case DoublyListCall::Prepend: return "doubly-linked-list-prepend";
        case DoublyListCall::PopBack: return "doubly-linked-list-pop-back";
        case DoublyListCall::PopFront: return "doubly-linked-list-pop-front";
        case DoublyListCall::Insert: return "doubly-linked-list-insert";
        case DoublyListCall::Remove: return "doubly-linked-list-remove";
        case DoublyListCall::Reverse: return "doubly-linked-list-reverse";
        case DoublyListCall::Front: return "doubly-linked-list-front";
        case DoublyListCall::Back: return "doubly-linked-list-back";
        case DoublyListCall::None: return "";
    }
    return "";
}
bool native_pair::canonical_doubly_list(const Environment& env, DoublyListCall call) {
    const auto name=doubly_list_name(call);
    switch (call) {
        case DoublyListCall::Make: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::Make>{});
        case DoublyListCall::FromList: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::FromList>{});
        case DoublyListCall::ToList: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::ToList>{});
        case DoublyListCall::Predicate: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::Predicate>{});
        case DoublyListCall::Size: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::Size>{});
        case DoublyListCall::Ref: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::Ref>{});
        case DoublyListCall::Set: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::Set>{});
        case DoublyListCall::Append: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::Append>{});
        case DoublyListCall::Prepend: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::Prepend>{});
        case DoublyListCall::PopBack: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::PopBack>{});
        case DoublyListCall::PopFront: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::PopFront>{});
        case DoublyListCall::Insert: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::Insert>{});
        case DoublyListCall::Remove: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::Remove>{});
        case DoublyListCall::Front: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::Front>{});
        case DoublyListCall::Back: return contains_pair_entry(env,name,DoublyListEntry<DoublyListCall::Back>{});
        case DoublyListCall::None: return true;
        case DoublyListCall::Empty: {
            const auto* closure=canonical_empty_predicate(env,name,"doubly-linked-list-size");
            return closure && canonical_doubly_list(*closure,DoublyListCall::Size);
        }
        case DoublyListCall::Reverse: {
            const auto* closure=canonical_linked_reverse(env,name,"doubly-linked-list->list","list->doubly-linked-list");
            return closure && canonical_doubly_list(*closure,DoublyListCall::FromList)
                && canonical_doubly_list(*closure,DoublyListCall::ToList);
        }
    }
    return false;
}
bool native_pair::canonical_sorted_set(const Environment& env, SortedSetOperation operation) {
    using Op=SortedSetOperation;
    switch (operation) {
    case Op::Make: return contains_pair_entry(env,"sorted-set",SortedSetEntry<Op::Make>{});
    case Op::FromList: return contains_pair_entry(env,"list->sorted-set",SortedSetEntry<Op::FromList>{});
    case Op::ToList: return contains_pair_entry(env,"sorted-set->list",SortedSetEntry<Op::ToList>{});
    case Op::Contains: return contains_pair_entry(env,"sorted-set-contains?",SortedSetEntry<Op::Contains>{});
    case Op::Add: return contains_pair_entry(env,"sorted-set-add",SortedSetEntry<Op::Add>{});
    case Op::Remove: return contains_pair_entry(env,"sorted-set-remove",SortedSetEntry<Op::Remove>{});
    case Op::Min: return contains_pair_entry(env,"sorted-set-min",SortedSetEntry<Op::Min>{});
    case Op::Max: return contains_pair_entry(env,"sorted-set-max",SortedSetEntry<Op::Max>{});
    case Op::Valid: return contains_pair_entry(env,"sorted-set-valid?",SortedSetEntry<Op::Valid>{});
    case Op::Predicate: return contains_pair_entry(env,"sorted-set?",SortedSetEntry<Op::Predicate>{});
    case Op::Size: return contains_pair_entry(env,"sorted-set-size",SortedSetEntry<Op::Size>{});
    case Op::Empty: {
        const auto* closure=canonical_empty_predicate(env,"sorted-set-empty?","sorted-set-size");
        return closure && canonical_sorted_set(*closure,Op::Size);
    }
    case Op::None: return false;
    }
    return false;
}
bool native_pair::canonical_literal_heap(const Environment& env,LiteralHeap operation) {
    const auto index=static_cast<unsigned>(operation);
    if (index>=static_cast<unsigned>(LiteralHeap::Count)) return false;
    const auto* name=literal_heap_names[index];
    switch(operation) {
    case LiteralHeap::Make: return contains_pair_entry(env,name,LiteralHeapEntry<LiteralHeap::Make>{});
    case LiteralHeap::Push: return contains_pair_entry(env,name,LiteralHeapEntry<LiteralHeap::Push>{});
    case LiteralHeap::Peek: return contains_pair_entry(env,name,LiteralHeapEntry<LiteralHeap::Peek>{});
    case LiteralHeap::Pop: return contains_pair_entry(env,name,LiteralHeapEntry<LiteralHeap::Pop>{});
    case LiteralHeap::ToList: return contains_pair_entry(env,name,LiteralHeapEntry<LiteralHeap::ToList>{});
    case LiteralHeap::Predicate: return contains_pair_entry(env,name,LiteralHeapEntry<LiteralHeap::Predicate>{});
    case LiteralHeap::Size: return contains_pair_entry(env,name,LiteralHeapEntry<LiteralHeap::Size>{});
    case LiteralHeap::Empty: {
        const auto* closure=canonical_empty_predicate(env,name,"priority-queue-size");
        return closure && canonical_literal_heap(*closure,LiteralHeap::Size);
    }
    default: return false;
    }
}
bool native_pair::canonical_literal_trie(const Environment& env,LiteralTrie operation) {
    const auto index=static_cast<unsigned>(operation);
    if (index>=static_cast<unsigned>(LiteralTrie::Count)) return false;
    const auto* name=literal_trie_names[index];
    switch(operation) {
    case LiteralTrie::Make: return contains_pair_entry(env,name,LiteralTrieEntry<LiteralTrie::Make>{});
    case LiteralTrie::Insert: return contains_pair_entry(env,name,LiteralTrieEntry<LiteralTrie::Insert>{});
    case LiteralTrie::Lookup: return contains_pair_entry(env,name,LiteralTrieEntry<LiteralTrie::Lookup>{});
    case LiteralTrie::Prefix: return contains_pair_entry(env,name,LiteralTrieEntry<LiteralTrie::Prefix>{});
    case LiteralTrie::Collection: return contains_pair_entry(env,name,CollectionEntry{});
    default: return false;
    }
}
namespace {
template<native_pair::TextLineOperation Operation>
struct TextLineEntry {
    Value operator()(Runtime&,Environment&,const List& args) const {
        using Op=native_pair::TextLineOperation;
        arity(args,Operation==Op::At?2:1);
        if constexpr (Operation==Op::Make)
            return TextLineIndexRef(std::make_shared<TextLineIndex>(build_line_index(args[0])));
        else if constexpr (Operation==Op::Predicate)
            return std::holds_alternative<TextLineIndexRef>(args[0].data);
        else if constexpr (Operation==Op::Count)
            return static_cast<std::int64_t>(line_index(args[0]).starts.size());
        else return text_line_at(line_index(args[0]),args[1]);
    }
};
}
Value native_pair::literal_text_line(TextLineOperation operation,const Value& source,const Value& line) {
    using Op=TextLineOperation;
    if (operation==Op::Predicate) {
        const auto* text=std::get_if<Text>(&source.data);
        if (!text) throw Error("expected string");
        if (text->storage->size()>text_index_limit) throw Error("text-line-index exceeds 1 MiB");
        return true;
    }
    const auto index=build_line_index(source);
    if (operation==Op::Count) return static_cast<std::int64_t>(index.starts.size());
    if (operation==Op::At) return text_line_at(index,line);
    throw Error("invalid native text line projection");
}
bool native_pair::canonical_text_line(const Environment& env,TextLineOperation operation) {
    using Op=TextLineOperation;
    switch (operation) {
    case Op::Make: return contains_pair_entry(env,"text-line-index",TextLineEntry<Op::Make>{});
    case Op::Predicate: return contains_pair_entry(env,"text-line-index?",TextLineEntry<Op::Predicate>{});
    case Op::Count: return contains_pair_entry(env,"text-line-count",TextLineEntry<Op::Count>{});
    case Op::At: return contains_pair_entry(env,"text-line-at",TextLineEntry<Op::At>{});
    }
    return false;
}
bool native_pair::canonical_layout_scalar(const Environment& env,LayoutScalar operation) {
    using Op=LayoutScalar;
    switch (operation) {
    case Op::Anchor: return contains_pair_entry(env,"anchor",LayoutNumberEntry<Op::Anchor>{});
    case Op::Center: return contains_pair_entry(env,"center",LayoutNumberEntry<Op::Center>{});
    case Op::Rgb: return contains_pair_entry(env,"rgb",LayoutNumberEntry<Op::Rgb>{});
    case Op::CanvasPredicate: return contains_pair_entry(env,"canvas?",ResourceTypeEntry<Op::CanvasPredicate>{});
    case Op::WindowPredicate: return contains_pair_entry(env,"window?",ResourceTypeEntry<Op::WindowPredicate>{});
    case Op::SocketPredicate: return contains_pair_entry(env,"socket?",ResourceTypeEntry<Op::SocketPredicate>{});
    }
    return false;
}
const char* native_pair::ordinary_set_name(OrdinarySetCall call) {
    using Op=OrdinarySetCall;
    switch (call) {
        case Op::Make: return "make-set";
        case Op::FromList: return "list->set";
        case Op::ToList: return "set->list";
        case Op::Add: return "set-add";
        case Op::Contains: return "set-contains?";
        case Op::Remove: return "set-remove";
        case Op::Predicate: return "set?";
        case Op::Size: return "set-size";
        case Op::Empty: return "set-empty?";
        case Op::Union: return "set-union";
        case Op::Intersection: return "set-intersection";
        case Op::Difference: return "set-difference";
        case Op::SymmetricDifference: return "set-symmetric-difference";
        case Op::Subset: return "set-subset?";
        case Op::SubsetStep: return "set-subset-step?";
        case Op::None: return "";
    }
    return "";
}
namespace {
using SetCall=native_pair::OrdinarySetCall;
const Value& canonical_set_body(SetCall call) {
    // Match these particular Lisp implementations, not arbitrary future revisions
    // of the same symbol. They are never evaluated by the native frame.
    switch (call) {
        case SetCall::Union: {
            static const auto body=read_one("(let ((left (set->list a)) (right (set->list b))) (list->set (append left (filter (fn (value) (not (set-contains? a value))) right))))");
            return body;
        }
        case SetCall::Intersection: {
            static const auto body=read_one("(let ((left (set->list a))) (set-size b) (list->set (filter (fn (value) (set-contains? b value)) left)))");
            return body;
        }
        case SetCall::Difference: {
            static const auto body=read_one("(let ((left (set->list a))) (set-size b) (list->set (filter (fn (value) (not (set-contains? b value))) left)))");
            return body;
        }
        case SetCall::SymmetricDifference: {
            static const auto body=read_one("(let ((left (set->list a)) (right (set->list b))) (list->set (append (filter (fn (value) (not (set-contains? b value))) left) (filter (fn (value) (not (set-contains? a value))) right))))");
            return body;
        }
        case SetCall::Subset: {
            static const auto body=read_one("(let ((items (set->list a))) (set-size b) (set-subset-step? items b))");
            return body;
        }
        case SetCall::SubsetStep: {
            static const auto body=read_one("(if (null? items) true (if (set-contains? other (car items)) (set-subset-step? (cdr items) other) false))");
            return body;
        }
        default: throw Error("invalid native Lisp set wrapper");
    }
}
bool same_set_body(const Value& actual,const Value& expected) {
    if (actual.data.index()!=expected.data.index()) return false;
    if (const auto* want=std::get_if<Pair>(&expected.data)) {
        const auto& got=std::get<Pair>(actual.data);
        return got && same_set_body(got->head,(*want)->head) && same_set_body(got->tail,(*want)->tail);
    }
    if (const auto* want=std::get_if<Symbol>(&expected.data)) {
        const auto& got=std::get<Symbol>(actual.data);
        return !got.lexical_context && got==*want;
    }
    if (const auto* want=std::get_if<bool>(&expected.data)) return std::get<bool>(actual.data)==*want;
    return std::holds_alternative<Nil>(expected.data);
}
const Function* canonical_lisp_set(const Environment& env,SetCall call) {
    const auto found=env.bindings.find(native_pair::ordinary_set_name(call));
    if (found==env.bindings.end()) return nullptr;
    const auto* entry=std::get_if<std::shared_ptr<Function>>(&found->second.data);
    if (!entry || !*entry) return nullptr;
    const auto& fn=**entry;
    if (!fn.closure || fn.closure->parent || !fn.closure->active || fn.native || fn.replacement || fn.generic || fn.macro
        || fn.symbol_macro || fn.operative || fn.evaluates_code || fn.applies_function || fn.calls_function || fn.evaluates_in_closure
        || fn.params.size()!=2 || fn.types.size()!=2 || !fn.types[0].empty() || !fn.types[1].empty()
        || !fn.result_type.empty() || !fn.caller_parameter.empty() || !fn.rest_parameter.empty()
        || fn.returned_parameter || fn.body.size()!=1) return nullptr;
    const bool step=call==SetCall::SubsetStep;
    if (fn.params[0]!=(step?"items":"a") || fn.params[1]!=(step?"other":"b")) return nullptr;
    return same_set_body(fn.body.front(),canonical_set_body(call)) ? &fn : nullptr;
}
}
bool native_pair::canonical_ordinary_set(const Environment& env, OrdinarySetCall call) {
    using Op=OrdinarySetCall;
    const auto name=ordinary_set_name(call);
    switch (call) {
        case Op::Make: return contains_pair_entry(env,name,OrdinarySetEntry<Op::Make>{});
        case Op::FromList: return contains_pair_entry(env,name,OrdinarySetEntry<Op::FromList>{});
        case Op::ToList: return contains_pair_entry(env,name,OrdinarySetEntry<Op::ToList>{});
        case Op::Add: return contains_pair_entry(env,name,OrdinarySetEntry<Op::Add>{});
        case Op::Contains: return contains_pair_entry(env,name,OrdinarySetEntry<Op::Contains>{});
        case Op::Remove: return contains_pair_entry(env,name,OrdinarySetEntry<Op::Remove>{});
        case Op::Predicate: return contains_pair_entry(env,name,OrdinarySetEntry<Op::Predicate>{});
        case Op::Size: return contains_pair_entry(env,name,OrdinarySetEntry<Op::Size>{});
        case Op::None: return true;
        case Op::Empty: {
            const auto* closure=canonical_empty_predicate(env,name,"set-size");
            return closure && canonical_ordinary_set(*closure,Op::Size);
        }
        case Op::Subset: {
            const auto* fn=canonical_lisp_set(env,call);
            return fn && canonical_ordinary_set(*fn->closure,Op::ToList)
                && canonical_ordinary_set(*fn->closure,Op::Size)
                && canonical_ordinary_set(*fn->closure,Op::SubsetStep);
        }
        case Op::SubsetStep: {
            const auto* fn=canonical_lisp_set(env,call);
            if (!fn) return false;
            const auto& closure=*fn->closure;
            const auto self=closure.bindings.find(name);
            const auto* entry=self==closure.bindings.end()?nullptr:std::get_if<std::shared_ptr<Function>>(&self->second.data);
            return entry && entry->get()==fn && canonical_ordinary_set(closure,Op::Contains)
                && bindings_match(closure,mask(Primitive::IsNull)|mask(Primitive::Car)|mask(Primitive::Cdr));
        }
        case Op::Union: case Op::Intersection: case Op::Difference: case Op::SymmetricDifference: {
            const auto* fn=canonical_lisp_set(env,call);
            if (!fn) return false;
            const auto& closure=*fn->closure;
            const bool append=call==Op::Union || call==Op::SymmetricDifference;
            const bool size=call==Op::Intersection || call==Op::Difference;
            const bool invert=call!=Op::Intersection;
            const unsigned dependencies=(append?mask(Primitive::Append):0) | (invert?mask(Primitive::LogicalNot):0);
            return canonical_ordinary_set(closure,Op::ToList) && canonical_ordinary_set(closure,Op::FromList)
                && canonical_ordinary_set(closure,Op::Contains) && (!size || canonical_ordinary_set(closure,Op::Size))
                && contains_pair_entry(closure,"filter",FilterEntry{}) && bindings_match(closure,dependencies);
        }
    }
    return false;
}
bool native_pair::canonical_array_list_call(const Environment& env,ArrayListCall operation) {
    switch (operation) {
        case ArrayListCall::Make: return contains_pair_entry(env,"array-list",ArrayListEntry<ArrayListCall::Make>{});
        case ArrayListCall::FromList: return contains_pair_entry(env,"list->array-list",ArrayListEntry<ArrayListCall::FromList>{});
        case ArrayListCall::ToList: return contains_pair_entry(env,"array-list->list",ArrayListEntry<ArrayListCall::ToList>{});
        case ArrayListCall::Ref: return contains_pair_entry(env,"array-list-ref",ArrayListEntry<ArrayListCall::Ref>{});
        case ArrayListCall::Predicate: return contains_pair_entry(env,"array-list?",ArrayListEntry<ArrayListCall::Predicate>{});
        case ArrayListCall::Size: return contains_pair_entry(env,"array-list-size",ArrayListEntry<ArrayListCall::Size>{});
        case ArrayListCall::Set: return contains_pair_entry(env,"array-list-set!",ArrayListEntry<ArrayListCall::Set>{});
        case ArrayListCall::Add: return contains_pair_entry(env,"array-list-add!",ArrayListEntry<ArrayListCall::Add>{});
        case ArrayListCall::Pop: return contains_pair_entry(env,"array-list-pop!",ArrayListEntry<ArrayListCall::Pop>{});
        case ArrayListCall::Reserve: return contains_pair_entry(env,"array-list-reserve!",ArrayListEntry<ArrayListCall::Reserve>{});
    }
    return false;
}
bool native_pair::canonical_graph_call(const Environment& env, GraphCall operation) {
    switch (operation) {
        case GraphCall::Make: return contains_pair_entry(env,"graph",GraphEntry<GraphCall::Make>{});
        case GraphCall::AddVertex: return contains_pair_entry(env,"graph-add-vertex",GraphEntry<GraphCall::AddVertex>{});
        case GraphCall::AddEdge: return contains_pair_entry(env,"graph-add-edge",GraphEntry<GraphCall::AddEdge>{});
        case GraphCall::Neighbors: return contains_pair_entry(env,"graph-neighbors",GraphEntry<GraphCall::Neighbors>{});
        case GraphCall::Collection: return contains_pair_entry(env,"collection?",CollectionEntry{});
        case GraphCall::Count: return false;
    }
    return false;
}
bool native_pair::canonical_headless_canvas(const Environment& env,HeadlessCanvas operation) {
    const auto index=static_cast<unsigned>(operation);
    if (index>=static_cast<unsigned>(HeadlessCanvas::Count)) return false;
    const auto* name=headless_canvas_names[index];
    switch(operation) {
    case HeadlessCanvas::Make: return contains_pair_entry(env,name,HeadlessCanvasEntry<HeadlessCanvas::Make>{});
    case HeadlessCanvas::Size: return contains_pair_entry(env,name,HeadlessCanvasEntry<HeadlessCanvas::Size>{});
    case HeadlessCanvas::Clear: return contains_pair_entry(env,name,HeadlessCanvasEntry<HeadlessCanvas::Clear>{});
    case HeadlessCanvas::DrawPixel: return contains_pair_entry(env,name,HeadlessCanvasEntry<HeadlessCanvas::DrawPixel>{});
    case HeadlessCanvas::Pixel: return contains_pair_entry(env,name,HeadlessCanvasEntry<HeadlessCanvas::Pixel>{});
    case HeadlessCanvas::Rectangle: return contains_pair_entry(env,name,HeadlessCanvasEntry<HeadlessCanvas::Rectangle>{});
    case HeadlessCanvas::Line: return contains_pair_entry(env,name,HeadlessCanvasEntry<HeadlessCanvas::Line>{});
    case HeadlessCanvas::Circle: return contains_pair_entry(env,name,HeadlessCanvasEntry<HeadlessCanvas::Circle>{});
    case HeadlessCanvas::Image: return contains_pair_entry(env,name,HeadlessCanvasEntry<HeadlessCanvas::Image>{});
    case HeadlessCanvas::SaveImage: return contains_pair_entry(env,name,HeadlessCanvasEntry<HeadlessCanvas::SaveImage>{});
    case HeadlessCanvas::LoadImage: return contains_pair_entry(env,name,HeadlessCanvasEntry<HeadlessCanvas::LoadImage>{});
    case HeadlessCanvas::Predicate: return canonical_layout_scalar(env,LayoutScalar::CanvasPredicate);
    default: return false;
    }
}
const char* native_pair::condition_call_name(ConditionCall call) {
    switch (call) {
        case ConditionCall::Make: return "condition";
        case ConditionCall::ExInfo: return "ex-info";
        case ConditionCall::Predicate: return "condition?";
        case ConditionCall::Type: return "condition-type";
        case ConditionCall::Message: return "ex-message";
        case ConditionCall::Data: return "ex-data";
        case ConditionCall::Trace: return "condition-trace";
        case ConditionCall::Cause: return "ex-cause";
        case ConditionCall::Count: break;
    }
    return "";
}
bool native_pair::canonical_condition_call(const Environment& env, ConditionCall call) {
    const auto name=condition_call_name(call);
    switch (call) {
        case ConditionCall::Make: return contains_pair_entry(env,name,ConditionEntry<ConditionCall::Make>{});
        case ConditionCall::ExInfo: return contains_pair_entry(env,name,ConditionEntry<ConditionCall::ExInfo>{});
        case ConditionCall::Predicate: return contains_pair_entry(env,name,ConditionEntry<ConditionCall::Predicate>{});
        case ConditionCall::Type: return contains_pair_entry(env,name,ConditionEntry<ConditionCall::Type>{});
        case ConditionCall::Message: return contains_pair_entry(env,name,ConditionEntry<ConditionCall::Message>{});
        case ConditionCall::Data: return contains_pair_entry(env,name,ConditionEntry<ConditionCall::Data>{});
        case ConditionCall::Trace: return contains_pair_entry(env,name,ConditionEntry<ConditionCall::Trace>{});
        case ConditionCall::Cause: return contains_pair_entry(env,name,ConditionEntry<ConditionCall::Cause>{});
        case ConditionCall::Count: break;
    }
    return false;
}
bool native_pair::canonical_virtual_clock(const Environment& env, VirtualClock operation) {
    if (!contains_pair_entry(env,"clock-ms",ClockEntry{})) return false;
    switch (operation) {
        case VirtualClock::Read: return true;
        case VirtualClock::Equal: return bindings_match(env,mask(Primitive::NumericEqual));
        case VirtualClock::RunRead:
        case VirtualClock::AdvanceRead: {
            if (const auto found=env.bindings.find("do"); found!=env.bindings.end()) {
                const auto* transformer=std::get_if<std::shared_ptr<Function>>(&found->second.data);
                if (transformer && *transformer && ((*transformer)->macro || (*transformer)->operative)
                    && !(*transformer)->symbol_macro) return false;
            }
            return operation==VirtualClock::RunRead ? contains_pair_entry(env,"run-for-ms",RunForTimeEntry{})
                : contains_pair_entry(env,"advance-time-ms",AdvanceTimeEntry{});
        }
    }
    return false;
}
bool native_pair::canonical_literal_meta(const Environment& env,LiteralMeta operation) {
    using Op=LiteralMeta;
    if (operation==Op::FunctionPredicate)
        return contains_pair_entry(env,"function?",SyntaxEntry<Op::FunctionPredicate>{});
    if (operation==Op::SyntaxContext)
        return contains_pair_entry(env,"syntax-context",SyntaxContextEntry{});
    bool projection=false;
    switch (operation) {
    case Op::Read: projection=true; break;
    case Op::SyntaxPredicate: projection=contains_pair_entry(env,"syntax?",SyntaxEntry<Op::SyntaxPredicate>{}); break;
    case Op::Datum: projection=contains_pair_entry(env,"syntax->datum",SyntaxEntry<Op::Datum>{}); break;
    case Op::NotContextual:
        if (!bindings_match(env,mask(Primitive::LogicalNot))) return false;
        [[fallthrough]];
    case Op::Contextual:
        projection=contains_pair_entry(env,"syntax-contextual?",SyntaxEntry<Op::Contextual>{});
        break;
    case Op::ListLocation:
        if (!bindings_match(env,mask(Primitive::IsList))) return false;
        [[fallthrough]];
    case Op::Location:
        projection=contains_pair_entry(env,"syntax-location",SyntaxEntry<Op::Location>{});
        break;
    case Op::ListSourceMap:
        if (!bindings_match(env,mask(Primitive::IsList))) return false;
        [[fallthrough]];
    case Op::SourceMap:
        projection=contains_pair_entry(env,"syntax-map",SyntaxEntry<Op::SourceMap>{});
        break;
    case Op::SyntaxContext: break;
    case Op::FunctionPredicate: break;
    }
    return projection && canonical_reader(env);
}
bool native_pair::canonical_reader(const Environment& env) {
    return contains_pair_entry(env,"read",ReadEntry{});
}
const char* native_pair::object_call_name(ObjectCall op) {
    switch (op) {
        case ObjectCall::Class: return "class";
        case ObjectCall::New: return "new";
        case ObjectCall::ClassPredicate: return "class?";
        case ObjectCall::ObjectPredicate: return "object?";
        case ObjectCall::Info: return "class-info";
        case ObjectCall::Of: return "class-of";
        case ObjectCall::Instance: return "instance?";
        case ObjectCall::Identity: return "eq?";
        case ObjectCall::Slot: return "slot";
        case ObjectCall::RawSlot: return "raw-slot";
        case ObjectCall::SetSlot: return "set-slot";
        case ObjectCall::RawSetSlot: return "raw-set-slot";
    }
    return "";
}
bool native_pair::canonical_object_call(const Environment& env,ObjectCall op) {
    const auto name=object_call_name(op);
    switch (op) {
        case ObjectCall::Class: return contains_pair_entry(env,name,ObjectClassEntry{});
        case ObjectCall::New: return contains_pair_entry(env,name,ObjectNewEntry{});
        case ObjectCall::ClassPredicate: return contains_pair_entry(env,name,ClassPredicateEntry{});
        case ObjectCall::ObjectPredicate: return contains_pair_entry(env,name,ObjectPredicateEntry{});
        case ObjectCall::Info: return contains_pair_entry(env,name,ObjectInfoEntry{});
        case ObjectCall::Of: return contains_pair_entry(env,name,ObjectOfEntry{});
        case ObjectCall::Instance: return contains_pair_entry(env,name,ObjectInstanceEntry{});
        case ObjectCall::Identity: return bindings_match(env,mask(Primitive::IdentityEqual));
        case ObjectCall::Slot: return contains_pair_entry(env,name,ObjectSlotReadEntry{});
        case ObjectCall::RawSlot: return contains_pair_entry(env,name,ObjectRawSlotReadEntry{});
        case ObjectCall::SetSlot: return contains_pair_entry(env,name,ObjectSlotWriteEntry{});
        case ObjectCall::RawSetSlot: return contains_pair_entry(env,name,ObjectRawSlotWriteEntry{});
    }
    return false;
}
bool native_pair::canonical_keep_original(const Environment& env) {
    return contains_pair_entry(env,"keep-original",KeepOriginalEntry{});
}
bool native_pair::canonical_fresh_sync_call(const Environment& env,FreshSyncCall operation) {
    switch (operation) {
        case FreshSyncCall::Collection: return contains_pair_entry(env,"collection?",CollectionEntry{});
        case FreshSyncCall::QueueMake: return contains_pair_entry(env,"bounded-queue",FreshSyncEntry<FreshSyncCall::QueueMake>{});
        case FreshSyncCall::QueueEnqueue: return contains_pair_entry(env,"bounded-queue-enqueue!",FreshSyncEntry<FreshSyncCall::QueueEnqueue>{});
        case FreshSyncCall::QueueDequeue: return contains_pair_entry(env,"bounded-queue-dequeue!",FreshSyncEntry<FreshSyncCall::QueueDequeue>{});
        case FreshSyncCall::SemaphoreMake: return contains_pair_entry(env,"semaphore",FreshSyncEntry<FreshSyncCall::SemaphoreMake>{});
        case FreshSyncCall::SemaphoreAcquire: return contains_pair_entry(env,"semaphore-acquire!",FreshSyncEntry<FreshSyncCall::SemaphoreAcquire>{});
        case FreshSyncCall::SemaphoreRelease: return contains_pair_entry(env,"semaphore-release!",FreshSyncEntry<FreshSyncCall::SemaphoreRelease>{});
        case FreshSyncCall::CheckpointMake: return contains_pair_entry(env,"checkpoint",FreshSyncEntry<FreshSyncCall::CheckpointMake>{});
        case FreshSyncCall::CheckpointArrive: return contains_pair_entry(env,"checkpoint-arrive!",FreshSyncEntry<FreshSyncCall::CheckpointArrive>{});
        case FreshSyncCall::CheckpointAwait: return contains_pair_entry(env,"checkpoint-await",FreshSyncEntry<FreshSyncCall::CheckpointAwait>{});
    }
    return false;
}
Value native_pair::native_fresh_sync_call(FreshSyncCall operation,Runtime& rt,Environment& env,const List& args) {
    switch (operation) {
        case FreshSyncCall::Collection: return CollectionEntry{}(rt,env,args);
        case FreshSyncCall::QueueMake: return FreshSyncEntry<FreshSyncCall::QueueMake>{}(rt,env,args);
        case FreshSyncCall::QueueEnqueue: return FreshSyncEntry<FreshSyncCall::QueueEnqueue>{}(rt,env,args);
        case FreshSyncCall::QueueDequeue: return FreshSyncEntry<FreshSyncCall::QueueDequeue>{}(rt,env,args);
        case FreshSyncCall::SemaphoreMake: return FreshSyncEntry<FreshSyncCall::SemaphoreMake>{}(rt,env,args);
        case FreshSyncCall::SemaphoreAcquire: return FreshSyncEntry<FreshSyncCall::SemaphoreAcquire>{}(rt,env,args);
        case FreshSyncCall::SemaphoreRelease: return FreshSyncEntry<FreshSyncCall::SemaphoreRelease>{}(rt,env,args);
        case FreshSyncCall::CheckpointMake: return FreshSyncEntry<FreshSyncCall::CheckpointMake>{}(rt,env,args);
        case FreshSyncCall::CheckpointArrive: return FreshSyncEntry<FreshSyncCall::CheckpointArrive>{}(rt,env,args);
        case FreshSyncCall::CheckpointAwait: return FreshSyncEntry<FreshSyncCall::CheckpointAwait>{}(rt,env,args);
    }
    throw Error("invalid native fresh synchronization call");
}
bool native_pair::canonical_runtime_observation(const Environment& env,RuntimeObservation operation) {
    const auto index=static_cast<unsigned>(operation);
    if (index>=static_cast<unsigned>(RuntimeObservation::Count)) return false;
    const auto* name=runtime_observation_names[index];
    switch (operation) {
    case RuntimeObservation::GraphicsCapabilities: return contains_pair_entry(env,name,RuntimeObservationEntry<RuntimeObservation::GraphicsCapabilities>{});
    case RuntimeObservation::ValueSize: return contains_pair_entry(env,name,RuntimeObservationEntry<RuntimeObservation::ValueSize>{});
    case RuntimeObservation::AssertEqual: return contains_pair_entry(env,name,RuntimeObservationEntry<RuntimeObservation::AssertEqual>{});
    case RuntimeObservation::Print: return contains_pair_entry(env,name,RuntimeObservationEntry<RuntimeObservation::Print>{});
    case RuntimeObservation::StackTrace: return contains_pair_entry(env,name,RuntimeObservationEntry<RuntimeObservation::StackTrace>{});
    case RuntimeObservation::ReadTextFile: return contains_pair_entry(env,name,RuntimeObservationEntry<RuntimeObservation::ReadTextFile>{});
    default: return false;
    }
}
const char* native_pair::context_call_name(ContextCall call) {
    switch (call) {
        case ContextCall::Gensym: return "gensym";
        case ContextCall::Worker: return "worker-id";
        case ContextCall::HeapObjects: return "heap-objects";
        case ContextCall::HeapScopes: return "heap-scopes";
        case ContextCall::Random: return "random";
    }
    return "";
}
bool native_pair::canonical_context_call(const Environment& env,ContextCall call) {
    const auto name=context_call_name(call);
    switch (call) {
        case ContextCall::Gensym: return contains_pair_entry(env,name,GensymEntry{});
        case ContextCall::Worker: return contains_pair_entry(env,name,WorkerIdEntry{});
        case ContextCall::HeapObjects: return contains_pair_entry(env,name,HeapObjectsEntry{});
        case ContextCall::HeapScopes: return contains_pair_entry(env,name,HeapScopesEntry{});
        case ContextCall::Random: return contains_pair_entry(env,name,RandomEntry{});
    }
    return false;
}
const char* native_pair::runtime_metadata_name(RuntimeMetadata op) {
    switch (op) {
        case RuntimeMetadata::CollectThen: return "collect";
        case RuntimeMetadata::ParallelLimit: return "parallel-limit";
        case RuntimeMetadata::ParallelStatsLength: return "parallel-stats";
        case RuntimeMetadata::PoolStatsLength: return "pool-stats";
    }
    return "";
}
bool native_pair::canonical_runtime_metadata(const Environment& env,RuntimeMetadata op) {
    const auto name=runtime_metadata_name(op);
    switch (op) {
        case RuntimeMetadata::CollectThen: return contains_pair_entry(env,name,CollectEntry{});
        case RuntimeMetadata::ParallelLimit: return contains_pair_entry(env,name,ParallelLimitEntry{});
        case RuntimeMetadata::ParallelStatsLength: return contains_pair_entry(env,name,ParallelStatsEntry{});
        case RuntimeMetadata::PoolStatsLength: return contains_pair_entry(env,name,PoolStatsEntry{});
    }
    return false;
}
bool native_pair::canonical_function_inspection(const Environment& env,LiteralFunctionInspection operation) {
    switch (operation) {
        case LiteralFunctionInspection::IdentityKind:
            return contains_pair_entry(env,"function-info",FunctionInfoEntry{}) && bindings_match(env,mask(Primitive::Car));
        case LiteralFunctionInspection::GenericPredicate:
            return contains_pair_entry(env,"generic",GenericEntry{}) && canonical_literal_meta(env,LiteralMeta::FunctionPredicate);
    }
    return false;
}
bool native_pair::canonical_eval(const Environment& env) {
    return contains_pair_entry<EvalEntry,false,false,true>(env,"eval",EvalEntry{});
}
const char* native_pair::local_event_name(LocalEventCall call) {
    switch (call) {
        case LocalEventCall::On: return "on-event";
        case LocalEventCall::Off: return "off-event";
        case LocalEventCall::Emit: return "emit-event";
    }
    return "";
}
bool native_pair::canonical_local_event(const Environment& env,LocalEventCall call) {
    const auto name=local_event_name(call);
    switch (call) {
        case LocalEventCall::On: return contains_pair_entry(env,name,EventOnEntry{});
        case LocalEventCall::Off: return contains_pair_entry(env,name,EventOffEntry{});
        case LocalEventCall::Emit: return contains_pair_entry(env,name,EventEmitEntry{});
    }
    return false;
}
const char* native_pair::local_timer_name(LocalTimerCall call) {
    switch (call) {
        case LocalTimerCall::After: return "after-ms";
        case LocalTimerCall::Every: return "every-ms";
        case LocalTimerCall::Cancel: return "cancel-timer";
        case LocalTimerCall::Advance: return "advance-time-ms";
    }
    return "";
}
bool native_pair::canonical_local_timer(const Environment& env,LocalTimerCall call) {
    const auto name=local_timer_name(call);
    switch (call) {
        case LocalTimerCall::After: return contains_pair_entry(env,name,TimerScheduleEntry<false>{});
        case LocalTimerCall::Every: return contains_pair_entry(env,name,TimerScheduleEntry<true>{});
        case LocalTimerCall::Cancel: return contains_pair_entry(env,name,TimerCancelEntry{});
        case LocalTimerCall::Advance: return contains_pair_entry(env,name,AdvanceTimeEntry{});
    }
    return false;
}
bool native_pair::canonical_macroexpand_all(const Environment& env) {
    return contains_pair_entry(env,"macroexpand-all",MacroexpandAllEntry{});
}
bool native_pair::canonical_signal(const Environment& env) {
    return contains_pair_entry(env,"signal",SignalEntry{});
}
bool native_pair::canonical_active_macroexpand(const Environment& env,bool once) {
    return once ? contains_pair_entry(env,"macroexpand-1",MacroexpandOnceEntry{})
                : contains_pair_entry(env,"macroexpand",MacroexpandEntry{});
}
bool native_pair::canonical_raw_macro(const Environment& env,bool named) {
    return contains_pair_entry(env,"macro-transform",MacroTransformEntry{})
        && (!named || contains_pair_entry(env,"macro-function",MacroFunctionEntry{}));
}
bool native_pair::canonical_macro_predicate(const Environment& env) {
    return contains_pair_entry(env,"macro?",MacroPredicateEntry{});
}
bool native_pair::canonical_type_of(const Environment& env) {
    return contains_pair_entry(env, "type-of", TypeOfEntry{});
}
bool native_pair::canonical_values(const Environment& env) {
    return contains_pair_entry(env, "values", ValuesEntry{});
}
bool native_pair::canonical_forwarding_call(const Environment& env, ForwardingCall call) {
    switch (call) {
        case ForwardingCall::Apply:
            return contains_pair_entry<ForwardingEntry<ForwardingCall::Apply>,true>(env,"apply",{});
        case ForwardingCall::Funcall:
            return contains_pair_entry<ForwardingEntry<ForwardingCall::Funcall>,false,true>(env,"funcall",{});
    }
    return false;
}
bool native_pair::bindings_match(const Environment& env, unsigned required) {
    return !(required & ~all)
        && (!(required & mask(Primitive::Cons)) || contains_pair_entry(env, "cons", cons_entry))
        && (!(required & mask(Primitive::Car)) || contains_pair_entry(env, "car", car_entry))
        && (!(required & mask(Primitive::Cdr)) || contains_pair_entry(env, "cdr", cdr_entry))
        && (!(required & mask(Primitive::First)) || contains_pair_entry(env, "first", car_entry))
        && (!(required & mask(Primitive::Rest)) || contains_pair_entry(env, "rest", cdr_entry))
        && (!(required & mask(Primitive::List)) || contains_pair_entry(env, "list", list_entry))
        && (!(required & mask(Primitive::IsList)) || contains_pair_entry(env, "list?", is_list_entry))
        && (!(required & mask(Primitive::IsCons)) || contains_pair_entry(env, "cons?", is_cons_entry))
        && (!(required & mask(Primitive::Length)) || contains_pair_entry(env, "length", length_entry))
        && (!(required & mask(Primitive::Reverse)) || contains_pair_entry(env, "reverse", reverse_entry))
        && (!(required & mask(Primitive::Append)) || contains_pair_entry(env, "append", append_entry))
        && (!(required & mask(Primitive::IdentityEqual)) || contains_pair_entry(env, "eq?", identity_equal_entry))
        && (!(required & mask(Primitive::ToBigInt)) || contains_pair_entry(env, "bigint", to_bigint_entry))
        && (!(required & mask(Primitive::IsString)) || contains_pair_entry(env, "string?", StringEntry{}))
        && (!(required & mask(Primitive::IsBigInt)) || contains_pair_entry(env, "bigint?", BigIntEntry{}))
        && (!(required & mask(Primitive::IsSymbol)) || contains_pair_entry(env, "symbol?", SymbolEntry{}))
        && (!(required & mask(Primitive::IsNumber)) || contains_pair_entry(env, "number?", NumberEntry{}))
        && (!(required & mask(Primitive::IsFloat)) || contains_pair_entry(env, "float?", FloatEntry{}))
        && (!(required & mask(Primitive::IsInteger)) || contains_pair_entry(env, "integer?", IntegerEntry{}))
        && (!(required & mask(Primitive::IsBoolean)) || contains_pair_entry(env, "boolean?", BooleanEntry{}))
        && (!(required & mask(Primitive::LogicalNot)) || contains_pair_entry(env, "not", LogicalNotEntry{}))
        && (!(required & mask(Primitive::IsNull)) || contains_pair_entry(env, "null?", is_null_entry))
        && (!(required & mask(Primitive::NumericEqual)) || contains_pair_entry(env, "=", NumericEqualEntry{}))
        && (!(required & mask(Primitive::Less)) || contains_pair_entry(env, "<", LessEntry{}))
        && (!(required & mask(Primitive::Greater)) || contains_pair_entry(env, ">", GreaterEntry{}))
        && (!(required & mask(Primitive::Divide)) || contains_pair_entry(env, "/", DivideEntry{}))
        && (!(required & mask(Primitive::Remainder)) || contains_pair_entry(env, "%", RemainderEntry{}))
        && (!(required & mask(Primitive::Add)) || contains_pair_entry(env, "+", AddEntry{}))
        && (!(required & mask(Primitive::Subtract)) || contains_pair_entry(env, "-", SubtractEntry{}))
        && (!(required & mask(Primitive::Multiply)) || contains_pair_entry(env, "*", MultiplyEntry{}))
        && (!(required & mask(Primitive::Sqrt)) || contains_pair_entry(env, "sqrt", SqrtEntry{}))
        && (!(required & mask(Primitive::RealPow)) || contains_pair_entry(env, "real-pow", RealPowEntry{}));
}
void Runtime::install_collections(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind) {
    install_advanced_collections(bind);
    install_graph_collections(bind);
    install_trie(bind);
    install_bounded_queue(bind);
    bind("dictionary", DictionaryEntry<native_pair::DictionaryCall::Make>{});
    bind("dictionary-from-pairs", DictionaryEntry<native_pair::DictionaryCall::FromPairs>{});
    bind("dictionary?", DictionaryEntry<native_pair::DictionaryCall::Predicate>{});
    bind("dictionary-get", DictionaryEntry<native_pair::DictionaryCall::Get>{});
    bind("dictionary-contains?", DictionaryEntry<native_pair::DictionaryCall::Contains>{});
    bind("dictionary-size", DictionaryEntry<native_pair::DictionaryCall::Size>{});
    bind("dictionary-items", DictionaryEntry<native_pair::DictionaryCall::Items>{});
    bind("dictionary-set", DictionaryEntry<native_pair::DictionaryCall::Set>{});
    bind("dictionary-remove", DictionaryEntry<native_pair::DictionaryCall::Remove>{});
    using native_pair::TextLineOperation;
    bind("text-line-index",TextLineEntry<TextLineOperation::Make>{});
    bind("text-line-index?",TextLineEntry<TextLineOperation::Predicate>{});
    bind("text-line-count",TextLineEntry<TextLineOperation::Count>{});
    bind("text-line-at",TextLineEntry<TextLineOperation::At>{});
    bind("cons", cons_entry);
    bind("car", car_entry);
    bind("cdr", cdr_entry);
    bind("null?", is_null_entry);
    bind("cons?", is_cons_entry);
    bind("list?", is_list_entry);
    bind("eq?", identity_equal_entry);
    bind("length", length_entry);
    bind("append", append_entry);
    bind("reverse", reverse_entry);
    bind("map", MapEntry{});
    bind("filter", FilterEntry{});
    bind("reduce", ReduceEntry{});
    bind("range", native_pair::RangeEntry{});
}
}
