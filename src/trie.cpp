#include "trie.hpp"
#include "native-pair-bindings.hpp"
#include "advanced_collections.hpp"
#include <map>
#include <optional>
#include <string_view>
#include <vector>

namespace lisp {
namespace {
constexpr std::size_t node_limit = 1000000;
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
void arity(const List& args, std::size_t n) {
    if (args.size()!=n) throw Error("incorrect argument count");
}
const Trie& trie(const Value& value) {
    auto ref=std::get_if<AdvancedCollectionRef>(&value.data);
    auto found=ref && *ref ? dynamic_cast<const Trie*>(ref->get()) : nullptr;
    if (!found) throw Error("expected trie");
    return *found;
}
const std::string& key(const Value& value) {
    auto text=std::get_if<Text>(&value.data);
    if (!text) throw Error("trie key must be text");
    return *text->storage;
}
std::optional<std::size_t> find(const Trie& t, std::string_view text) {
    std::size_t position=0;
    for (unsigned char byte:text) {
        auto child=t.nodes[position].children.find(byte);
        if (child==t.nodes[position].children.end()) return std::nullopt;
        position=child->second;
    }
    return position;
}
Value insert(const Trie& original, const std::string& text, const Value& value) {
    validate_collection_data(value);
    // The indexed tree is copied for persistent updates; it has no recursive
    // ownership chain, so even a deep key cannot recursively destroy nodes.
    auto result=std::make_shared<Trie>(original);
    std::size_t position=0;
    for (unsigned char byte:text) {
        auto child=result->nodes[position].children.find(byte);
        if (child==result->nodes[position].children.end()) {
            if (result->nodes.size()>=node_limit) throw Error("trie node limit exceeded");
            auto next=result->nodes.size();
            result->nodes[position].children.emplace(byte,next);
            result->nodes.emplace_back();
            position=next;
        } else position=child->second;
    }
    if (!result->nodes[position].value) ++result->entries;
    result->nodes[position].value=value;
    return AdvancedCollectionRef(result);
}
Value prefix(const Trie& t, const std::string& start) {
    auto found=find(t,start);
    if (!found) return List{};
    using Iter=std::map<unsigned char,std::size_t>::const_iterator;
    struct Frame { std::size_t node; Iter next, end; bool emitted; };
    auto frame=[&](std::size_t index) {
        const auto& children=t.nodes[index].children;
        return Frame{index,children.begin(),children.end(),false};
    };
    std::vector<Frame> stack{frame(*found)};
    std::string current=start;
    List result;
    while (!stack.empty()) {
        auto& top=stack.back();
        if (!top.emitted) {
            top.emitted=true;
            if (t.nodes[top.node].value) result.emplace_back(current);
        } else if (top.next==top.end) {
            stack.pop_back();
            if (!stack.empty()) current.pop_back();
        } else {
            auto [byte,index]=*top.next++;
            current.push_back(static_cast<char>(byte));
            stack.push_back(frame(index));
        }
    }
    return result;
}
Value lookup(const Trie& t,const Value& item,const Value& fallback) {
    auto found=find(t,key(item));
    if (found && t.nodes[*found].value) return *t.nodes[*found].value;
    return fallback;
}
}
template<native_pair::LiteralTrie Operation>
Value native_pair::LiteralTrieEntry<Operation>::operator()(Runtime&,Environment&,const List& args) const {
    if constexpr (Operation==LiteralTrie::Make) {
        arity(args,0);
        return AdvancedCollectionRef(std::make_shared<Trie>());
    } else if constexpr (Operation==LiteralTrie::Insert) {
        arity(args,3);
        return insert(trie(args[0]),key(args[1]),args[2]);
    } else if constexpr (Operation==LiteralTrie::Lookup) {
        if (args.size()!=2 && args.size()!=3) throw Error("expected trie, key and optional default");
        return lookup(trie(args[0]),args[1],args.size()==3 ? args[2] : Value(Nil{}));
    } else if constexpr (Operation==LiteralTrie::Prefix) {
        arity(args,2);
        return prefix(trie(args[0]),key(args[1]));
    }
}
Value native_pair::fold_literal_trie(LiteralTrie observer,const Value& stored_key,const Value& stored_value,const List& query) {
    if (observer==LiteralTrie::Collection) return true;
    const auto value=insert(Trie{},key(stored_key),stored_value);
    const auto& t=trie(value);
    if (observer==LiteralTrie::Lookup)
        return lookup(t,query[0],query.size()==2?query[1]:Value(Nil{}));
    if (observer==LiteralTrie::Prefix) return prefix(t,key(query[0]));
    throw Error("invalid literal trie observer");
}
void install_trie(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind) {
    using namespace native_pair;
    bind("trie",LiteralTrieEntry<LiteralTrie::Make>{});
    bind("trie-insert",LiteralTrieEntry<LiteralTrie::Insert>{});
    bind("trie-lookup",LiteralTrieEntry<LiteralTrie::Lookup>{});
    bind("trie-prefix",LiteralTrieEntry<LiteralTrie::Prefix>{});
}
}
