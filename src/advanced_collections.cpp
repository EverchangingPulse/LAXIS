#include "advanced_collections.hpp"
#include "native-pair-bindings.hpp"
#include "shared_lazy_slot.hpp"
#include <cmath>
#include <algorithm>
#include <deque>
#include <chrono>
#include <condition_variable>
#include <iterator>
#include <list>
#include <mutex>
#include <span>
#include <string_view>
#include <unordered_map>

namespace lisp {
namespace {
constexpr std::size_t limit = 1000000;
using Binder = std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>;
void arity(const List& a, std::size_t n) { if (a.size() != n) throw Error("incorrect argument count"); }
void capacity(std::size_t n) { if (n > limit) throw Error("collection size limit exceeded"); }
void nonempty(std::size_t n) { if (!n) throw Error("empty collection"); }
std::int64_t count(std::size_t n) { return static_cast<std::int64_t>(n); }
std::size_t index(const Value& v, std::size_t n, bool wrap) {
    auto i = integer(v);
    if (wrap) { nonempty(n); auto m = count(n); return static_cast<std::size_t>((i % m + m) % m); }
    if (i < 0 || static_cast<std::uint64_t>(i) >= n) throw Error("collection index out of bounds");
    return static_cast<std::size_t>(i);
}
const AdvancedCollection* collection(const Value& v, std::string_view kind) {
    auto p = std::get_if<AdvancedCollectionRef>(&v.data);
    return p && *p && (*p)->kind == kind ? p->get() : nullptr;
}
struct SharedLazyArray final : AdvancedCollection {
    enum class Operation { literal, random };
    struct Element {
        Operation operation;
        Value input;
        SharedLazySlot slot;
        Element(Operation op, Value value) : operation(op), input(std::move(value)) { input.origin.reset(); }
    };
    std::vector<std::unique_ptr<Element>> elements;
    SharedLazyArray() : AdvancedCollection("shared-lazy-array") {}
    std::size_t size() const override { return elements.size(); }
    bool parallel_immutable() const override { return false; }
    bool parallel_shareable() const override { return true; }
    Value read(std::size_t at) const {
        const auto& element = *elements[at];
        return element.slot.get([&]() -> Value {
            if (element.operation == Operation::literal) return element.input;
            return random_below(element.input);
        });
    }
};
using SharedLazyInput=std::pair<SharedLazyArray::Operation,Value>;
Value make_shared_lazy_array(std::span<SharedLazyInput> checked) {
    auto result=std::make_shared<SharedLazyArray>();
    result->elements.reserve(checked.size());
    for (auto& [op,input] : checked)
        result->elements.push_back(std::make_unique<SharedLazyArray::Element>(op,std::move(input)));
    return AdvancedCollectionRef(std::move(result));
}
const SharedLazyArray* shared_lazy(const Value& value) {
    return dynamic_cast<const SharedLazyArray*>(collection(value, "shared-lazy-array"));
}
bool shared_scalar(const Value& value) {
    if (auto id = std::get_if<Symbol>(&value.data)) return !id->lexical_context;
    return std::holds_alternative<Unit>(value.data) || std::holds_alternative<Nil>(value.data)
        || std::holds_alternative<bool>(value.data) || std::holds_alternative<std::int64_t>(value.data)
        || std::holds_alternative<double>(value.data) || std::holds_alternative<BigInt>(value.data)
        || std::holds_alternative<Text>(value.data);
}
template<class T> struct Box final : AdvancedCollection {
    T data;
    Box(std::string kind, T values = {}) : AdvancedCollection(std::move(kind)), data(std::move(values)) {}
    std::size_t size() const override { return data.size(); }
};
template<class T> const T& get(const Value& v, std::string_view kind) {
    auto p = dynamic_cast<const Box<T>*>(collection(v, kind));
    if (!p) throw Error("expected " + std::string(kind));
    return p->data;
}
template<class T> Value boxed(const std::string& kind, T value) {
    return AdvancedCollectionRef(std::make_shared<Box<T>>(kind, std::move(value)));
}
Value collection_size(const List& args, const std::string& kind) {
    arity(args,1);
    const auto* value=collection(args[0],kind);
    if (!value) throw Error("expected "+kind);
    return count(value->size());
}
using native_pair::ProjectedSequence;
using native_pair::SequenceBinding;
using native_pair::ProjectedSequenceEntry;
template<ProjectedSequence Kind>
constexpr const char* projection_kind = Kind==ProjectedSequence::Array ? "array" : "vector";
Value collection_predicate(const List& args, const std::string& kind) {
    arity(args,1);
    return collection(args[0],kind)!=nullptr;
}
template<bool IsArray=false, bool IsVector=false>
void common(const Binder& bind, const std::string& prefix, const std::string& kind) {
    if constexpr (IsArray) bind(prefix+"?",ProjectedSequenceEntry<ProjectedSequence::Array,SequenceBinding::Predicate>{});
    else if constexpr (IsVector) bind(prefix+"?",ProjectedSequenceEntry<ProjectedSequence::Vector,SequenceBinding::Predicate>{});
    else bind(prefix+"?", [kind](Runtime&, Environment&, const List& a) { return collection_predicate(a,kind); });
    if constexpr (IsArray) bind(prefix+"-size",native_pair::ArraySizeEntry{});
    else if constexpr (IsVector) bind(prefix+"-size",ProjectedSequenceEntry<ProjectedSequence::Vector,SequenceBinding::Size>{});
    else bind(prefix+"-size", [kind](Runtime&, Environment&, const List& a) { return collection_size(a,kind); });
}
template<class C> C sequence(const List& values) {
    capacity(values.size());
    for (const auto& v:values) validate_collection_data(v);
    return C(values.begin(),values.end());
}
template<class C> Value sequence_from_list(const List& args,const std::string& kind) {
    arity(args,1);
    return boxed(kind,sequence<C>(list(args[0])));
}
template<class C> Value sequence_to_list(const List& args,const std::string& kind) {
    arity(args,1);
    const auto& values=get<C>(args[0],kind);
    return List(values.begin(),values.end());
}
template<class C, bool IsArray=false, bool IsVector=false> void sequence_api(const Binder& bind, const std::string& kind, bool mutable_shape, bool wrap, bool indexed) {
    common<IsArray,IsVector>(bind,kind,kind);
    if constexpr (IsArray) bind(kind,native_pair::ArrayEntry{});
    else if constexpr (IsVector) bind(kind,ProjectedSequenceEntry<ProjectedSequence::Vector,SequenceBinding::Construct>{});
    else bind(kind,[kind](Runtime&,Environment&,const List& a)->Value { return boxed(kind,sequence<C>(a)); });
    if constexpr (IsArray || IsVector) {
        constexpr auto k=IsArray ? ProjectedSequence::Array : ProjectedSequence::Vector;
        bind("list->"+kind,ProjectedSequenceEntry<k,SequenceBinding::FromList>{});
        bind(kind+"->list",ProjectedSequenceEntry<k,SequenceBinding::ToList>{});
    } else {
        bind("list->"+kind,[kind](Runtime&,Environment&,const List& a) { return sequence_from_list<C>(a,kind); });
        bind(kind+"->list",[kind](Runtime&,Environment&,const List& a) { return sequence_to_list<C>(a,kind); });
    }
    if(indexed) {
        bind(kind+"-ref",[kind,wrap](Runtime&,Environment&,const List& a)->Value { arity(a,2); const auto& c=get<C>(a[0],kind); return *std::next(c.begin(),index(a[1],c.size(),wrap)); });
        if(mutable_shape) bind(kind+"-set",[kind,wrap](Runtime&,Environment&,const List& a)->Value { arity(a,3); validate_collection_data(a[2]); auto c=get<C>(a[0],kind); *std::next(c.begin(),index(a[1],c.size(),wrap))=a[2]; return boxed(kind,std::move(c)); });
    }
}
template<class C, bool Front> Value sequence_end(const List& args,const std::string& kind) {
    arity(args,1);
    const auto& values=get<C>(args[0],kind);
    nonempty(values.size());
    if constexpr (Front) return values.front();
    else return values.back();
}
template<class C> void ends(const Binder& bind, const std::string& kind, const std::string& front, const std::string& back) {
    if(!front.empty()) bind(kind+"-"+front,[kind](Runtime&,Environment&,const List& a){return sequence_end<C,true>(a,kind);});
    if(!back.empty()) bind(kind+"-"+back,[kind](Runtime&,Environment&,const List& a){return sequence_end<C,false>(a,kind);});
}
template<class C> Value sequence_push_back(const List& args,const std::string& kind) {
    arity(args,2);
    validate_collection_data(args[1]);
    const auto& previous=get<C>(args[0],kind);
    capacity(previous.size()+1);
    auto values=previous;
    values.push_back(args[1]);
    return boxed(kind,std::move(values));
}
template<class C> void push_back(const Binder& bind,const std::string& kind,const std::string& name) {
    bind(kind+"-"+name,[kind](Runtime&,Environment&,const List& a){return sequence_push_back<C>(a,kind);});
}
template<class C, bool Front> Value sequence_pop(const List& args,const std::string& kind) {
    arity(args,1);
    const auto& previous=get<C>(args[0],kind);
    nonempty(previous.size());
    auto values=previous;
    if constexpr (Front) values.pop_front();
    else values.pop_back();
    return boxed(kind,std::move(values));
}
template<class C> void pop_back(const Binder& bind,const std::string& kind,const std::string& name) {
    bind(kind+"-"+name,[kind](Runtime&,Environment&,const List& a){return sequence_pop<C,false>(a,kind);});
}
template<class C> void push_front(const Binder& bind,const std::string& kind,const std::string& name) {
    bind(kind+"-"+name,[kind](Runtime&,Environment&,const List& a)->Value { arity(a,2); validate_collection_data(a[1]); const auto& previous=get<C>(a[0],kind); capacity(previous.size()+1); auto c=previous; c.push_front(a[1]); return boxed(kind,std::move(c)); });
}
template<class C> void pop_front(const Binder& bind,const std::string& kind,const std::string& name) {
    bind(kind+"-"+name,[kind](Runtime&,Environment&,const List& a){return sequence_pop<C,true>(a,kind);});
}
template<class C> void linked(const Binder& bind,const std::string& kind,bool wrap) {
    sequence_api<C>(bind,kind,true,wrap,true);
    ends<C>(bind,kind,"front","back");
    push_back<C>(bind,kind,"append"); push_front<C>(bind,kind,"prepend");
    pop_back<C>(bind,kind,"pop-back"); pop_front<C>(bind,kind,"pop-front");
    bind(kind+"-insert",[kind,wrap](Runtime&,Environment&,const List& a)->Value { arity(a,3); validate_collection_data(a[2]); const auto& previous=get<C>(a[0],kind); capacity(previous.size()+1); auto c=previous; auto i=integer(a[1]); auto at=(i==count(c.size()))?c.size():index(a[1],c.size(),wrap); c.insert(std::next(c.begin(),at),a[2]); return boxed(kind,std::move(c)); });
    bind(kind+"-remove",[kind,wrap](Runtime&,Environment&,const List& a)->Value { arity(a,2); auto c=get<C>(a[0],kind); c.erase(std::next(c.begin(),index(a[1],c.size(),wrap))); return boxed(kind,std::move(c)); });
}
std::string key_code(const Value& k) {
    if(auto p=std::get_if<Symbol>(&k.data);p&&!p->lexical_context) return "s"+p->name();
    if(auto p=std::get_if<Text>(&k.data)) return "t"+*p->storage;
    if(auto p=std::get_if<std::int64_t>(&k.data)) return "i"+std::to_string(*p);
    if(auto p=std::get_if<bool>(&k.data)) return *p?"b1":"b0";
    throw Error("collection key must be a plain symbol, string, i64 or Boolean");
}
using Set=std::unordered_map<std::string,Value>;
Set make_set(const List& a) { capacity(a.size()); Set s; s.reserve(a.size()); for(const auto& v:a) s.emplace(key_code(v),v); return s; }
using native_pair::OrdinarySetCall;
using native_pair::OrdinarySetEntry;
List set_values(const Set& set) {
    List values;
    for (const auto& [key,value] : set) values.push_back(value);
    return values;
}
Set set_added(const Set& previous,std::string key,const Value& value) {
    if (!previous.contains(key)) capacity(previous.size()+1);
    auto result=previous;
    result.emplace(std::move(key),value);
    return result;
}
void sets(const Binder& bind) {
    const auto entry=[&]<OrdinarySetCall Call>() { bind(native_pair::ordinary_set_name(Call),OrdinarySetEntry<Call>{}); };
    entry.template operator()<OrdinarySetCall::Predicate>();
    entry.template operator()<OrdinarySetCall::Size>();
    entry.template operator()<OrdinarySetCall::Make>();
    entry.template operator()<OrdinarySetCall::FromList>();
    entry.template operator()<OrdinarySetCall::ToList>();
    entry.template operator()<OrdinarySetCall::Contains>();
    entry.template operator()<OrdinarySetCall::Add>();
    entry.template operator()<OrdinarySetCall::Remove>();
}
int compare(const Value& a,const Value& b) {
    if(a.data.index()!=b.data.index()) return a.data.index()<b.data.index()?-1:1;
    if(auto x=std::get_if<std::int64_t>(&a.data)) { auto y=std::get<std::int64_t>(b.data); return (*x>y)-(*x<y); }
    if(auto x=std::get_if<bool>(&a.data)) { auto y=std::get<bool>(b.data); return (*x>y)-(*x<y); }
    if(auto x=std::get_if<Symbol>(&a.data)) return x->name().compare(std::get<Symbol>(b.data).name());
    return std::get<Text>(a.data).storage->compare(*std::get<Text>(b.data).storage);
}
struct Node;
using Tree=std::shared_ptr<const Node>;
std::size_t tree_size(const Tree& t);
struct Node {
    Value key,value;
    bool red;
    Tree left,right;
    std::size_t count;
    Node(Value k,Value v,bool r,Tree l,Tree h):key(std::move(k)),value(std::move(v)),red(r),left(std::move(l)),right(std::move(h)),count(1+tree_size(left)+tree_size(right)){}
};
std::size_t tree_size(const Tree& t){return t?t->count:0;}
bool red(const Tree& t){return t&&t->red;}
Tree node(const Value& k,const Value& v,bool r,Tree l={},Tree h={}){return std::make_shared<Node>(k,v,r,std::move(l),std::move(h));}
Tree with(const Tree& t,Tree l,Tree r){return node(t->key,t->value,t->red,std::move(l),std::move(r));}
Tree paint(const Tree& t,bool r){return t?node(t->key,t->value,r,t->left,t->right):Tree{};}
Tree rotate_left(const Tree& h){auto x=h->right;return node(x->key,x->value,h->red,node(h->key,h->value,true,h->left,x->left),x->right);}
Tree rotate_right(const Tree& h){auto x=h->left;return node(x->key,x->value,h->red,x->left,node(h->key,h->value,true,x->right,h->right));}
Tree flip(const Tree& h){return node(h->key,h->value,!h->red,paint(h->left,!red(h->left)),paint(h->right,!red(h->right)));}
Tree fix(Tree h){if(red(h->right)&&!red(h->left))h=rotate_left(h);if(red(h->left)&&red(h->left->left))h=rotate_right(h);if(red(h->left)&&red(h->right))h=flip(h);return h;}
Tree put(Tree h,const Value& k,const Value& v){if(!h)return node(k,v,true);auto c=compare(k,h->key);if(c<0)h=with(h,put(h->left,k,v),h->right);else if(c>0)h=with(h,h->left,put(h->right,k,v));else h=node(k,v,h->red,h->left,h->right);return fix(h);}
const Node* find(const Tree& h,const Value& k){auto p=h.get();while(p){auto c=compare(k,p->key);if(!c)return p;p=(c<0?p->left:p->right).get();}return nullptr;}
const Node& minimum(const Tree& h){auto p=h.get();while(p->left)p=p->left.get();return *p;}
Tree move_left(Tree h){h=flip(h);if(h->right&&red(h->right->left)){h=with(h,h->left,rotate_right(h->right));h=rotate_left(h);h=flip(h);}return h;}
Tree move_right(Tree h){h=flip(h);if(h->left&&red(h->left->left)){h=rotate_right(h);h=flip(h);}return h;}
Tree erase_min(Tree h){if(!h->left)return {};if(!red(h->left)&&!red(h->left->left))h=move_left(h);return fix(with(h,erase_min(h->left),h->right));}
Tree erase(Tree h,const Value& k){
    if(compare(k,h->key)<0){if(!red(h->left)&&!red(h->left->left))h=move_left(h);h=with(h,erase(h->left,k),h->right);}
    else{if(red(h->left))h=rotate_right(h);if(!compare(k,h->key)&&!h->right)return {};if(!red(h->right)&&!red(h->right->left))h=move_right(h);if(!compare(k,h->key)){auto m=minimum(h->right);h=node(m.key,m.value,h->red,h->left,erase_min(h->right));}else h=with(h,h->left,erase(h->right,k));}
    return fix(h);
}
Tree added(Tree t,const Value& k,const Value& v){key_code(k);validate_collection_data(v);if(!find(t,k))capacity(tree_size(t)+1);return paint(put(t,k,v),false);}
Tree removed(Tree t,const Value& k){key_code(k);if(!find(t,k))return t;if(!red(t->left)&&!red(t->right))t=paint(t,true);return paint(erase(t,k),false);}
struct TreeCollection final:AdvancedCollection{Tree root;explicit TreeCollection(Tree t,std::string kind="sorted-dictionary"):AdvancedCollection(std::move(kind)),root(std::move(t)){}std::size_t size()const override{return tree_size(root);}};
const Tree& tree(const Value& v,std::string_view kind="sorted-dictionary"){auto p=dynamic_cast<const TreeCollection*>(collection(v,kind));if(!p)throw Error("expected "+std::string(kind));return p->root;}
Value tree_value(Tree t,const std::string& kind="sorted-dictionary"){return AdvancedCollectionRef(std::make_shared<TreeCollection>(std::move(t),kind));}
void traverse(const Tree& t,List& a,const std::string& mode){if(!t)return;traverse(t->left,a,mode);a.push_back(mode=="keys"?t->key:mode=="values"?t->value:cons(t->key,t->value));traverse(t->right,a,mode);}
int verify(const Tree& t,const Value* lo,const Value* hi){if(!t)return 1;if((lo&&compare(*lo,t->key)>=0)||(hi&&compare(t->key,*hi)>=0)||red(t->right)||(t->red&&red(t->left))||t->count!=1+tree_size(t->left)+tree_size(t->right))return -1;auto l=verify(t->left,lo,&t->key),r=verify(t->right,&t->key,hi);return l<0||l!=r?-1:l+!t->red;}
using native_pair::SortedDictionary;
template<SortedDictionary Operation>
Value sorted_tree_call(const List& args) {
    using Op=SortedDictionary;
    if constexpr (Operation==Op::Make || Operation==Op::FromPairs) {
        Tree result;
        const auto insert=[&](const Value& key,const Value& value) {
            key_code(key);
            if (find(result,key)) throw Error("duplicate sorted-dictionary key");
            result=added(result,key,value);
        };
        if constexpr (Operation==Op::Make) {
            if (args.size()%2) throw Error("sorted-dictionary requires alternating keys and values");
            capacity(args.size()/2);
            for (std::size_t i=0;i<args.size();i+=2) insert(args[i],args[i+1]);
        } else {
            arity(args,1);
            for (const auto& entry:list(args[0])) {
                if (!std::holds_alternative<Pair>(entry.data)) throw Error("expected cons pair");
                insert(car(entry),cdr(entry));
            }
        }
        return tree_value(result);
    } else if constexpr (Operation==Op::Get || Operation==Op::Contains) {
        if constexpr (Operation==Op::Get) {
            if (args.size()!=2&&args.size()!=3) throw Error("expected tree, key and optional default");
        } else arity(args,2);
        key_code(args[1]);
        const auto* found=find(tree(args[0]),args[1]);
        if constexpr (Operation==Op::Contains) return found!=nullptr;
        else return found ? found->value : args.size()==3 ? args[2] : Value(Nil{});
    } else if constexpr (Operation==Op::Set) {
        arity(args,3);
        return tree_value(added(tree(args[0]),args[1],args[2]));
    } else if constexpr (Operation==Op::Remove) {
        arity(args,2);
        return tree_value(removed(tree(args[0]),args[1]));
    } else {
        arity(args,1);
        if constexpr (Operation==Op::Predicate) return collection_predicate(args,"sorted-dictionary");
        else if constexpr (Operation==Op::Size) return collection_size(args,"sorted-dictionary");
        else {
            const auto& root=tree(args[0]);
            if constexpr (Operation==Op::Items || Operation==Op::Keys || Operation==Op::Values) {
                List result;
                traverse(root,result,Operation==Op::Items ? "items" : Operation==Op::Keys ? "keys" : "values");
                return result;
            } else if constexpr (Operation==Op::Min || Operation==Op::Max) {
                nonempty(tree_size(root));
                if constexpr (Operation==Op::Min) {
                    const auto& first=minimum(root);
                    return cons(first.key,first.value);
                } else {
                    auto* last=root.get();
                    while (last->right) last=last->right.get();
                    return cons(last->key,last->value);
                }
            } else if constexpr (Operation==Op::Empty) return !root;
            else return !red(root)&&verify(root,nullptr,nullptr)>0;
        }
    }
}
void trees(const Binder& bind) {
    using native_pair::SortedDictionaryEntry;
    bind("sorted-dictionary",SortedDictionaryEntry<SortedDictionary::Make>{});
    bind("sorted-dictionary-from-pairs",SortedDictionaryEntry<SortedDictionary::FromPairs>{});
    bind("sorted-dictionary-get",SortedDictionaryEntry<SortedDictionary::Get>{});
    bind("sorted-dictionary-contains?",SortedDictionaryEntry<SortedDictionary::Contains>{});
    bind("sorted-dictionary-set",SortedDictionaryEntry<SortedDictionary::Set>{});
    bind("sorted-dictionary-remove",SortedDictionaryEntry<SortedDictionary::Remove>{});
    bind("sorted-dictionary-items",SortedDictionaryEntry<SortedDictionary::Items>{});
    bind("sorted-dictionary-min",SortedDictionaryEntry<SortedDictionary::Min>{});
    bind("sorted-dictionary-max",SortedDictionaryEntry<SortedDictionary::Max>{});
    bind("sorted-dictionary-valid?",SortedDictionaryEntry<SortedDictionary::Valid>{});
    bind("sorted-dictionary?",SortedDictionaryEntry<SortedDictionary::Predicate>{});
    bind("sorted-dictionary-size",SortedDictionaryEntry<SortedDictionary::Size>{});
}
struct ArrayList final : AdvancedCollection {
    mutable std::mutex mutex;
    mutable List values;
    explicit ArrayList(List initial = {}) : AdvancedCollection("array-list"), values(std::move(initial)) {}
    std::size_t size() const override { std::lock_guard lock(mutex); return values.size(); }
    bool parallel_immutable() const override { return false; }
    std::shared_ptr<const AdvancedCollection> parallel_clone() const override {
        std::lock_guard lock(mutex); return std::make_shared<ArrayList>(values);
    }
};
const ArrayList& array_list(const Value& value) {
    auto p=dynamic_cast<const ArrayList*>(collection(value,"array-list"));
    if(!p)throw Error("expected array-list");
    return *p;
}
struct SyncCounter final : AdvancedCollection {
    mutable std::mutex mutex;
    mutable std::condition_variable changed;
    mutable std::int64_t value;
    const std::int64_t maximum;
    SyncCounter(std::string kind, std::int64_t initial, std::int64_t max)
        : AdvancedCollection(std::move(kind)), value(initial), maximum(max) {}
    std::size_t size() const override { std::lock_guard lock(mutex); return static_cast<std::size_t>(value); }
    bool parallel_immutable() const override { return false; }
    bool parallel_shareable() const override { return true; }
};
const SyncCounter& sync_counter(const Value& value, std::string_view kind) {
    auto p=dynamic_cast<const SyncCounter*>(collection(value,kind));
    if (!p) throw Error("expected " + std::string(kind));
    return *p;
}
std::chrono::milliseconds sync_timeout(const Value& value) {
    auto n=integer(value); if(n<0 || n>60000) throw Error("timeout must be between 0 and 60000 milliseconds");
    return std::chrono::milliseconds(n);
}
void synchronization(const Binder& bind) {
    bind("semaphore",native_pair::FreshSyncEntry<native_pair::FreshSyncCall::SemaphoreMake>{});
    bind("semaphore-acquire!",native_pair::FreshSyncEntry<native_pair::FreshSyncCall::SemaphoreAcquire>{});
    bind("semaphore-release!",native_pair::FreshSyncEntry<native_pair::FreshSyncCall::SemaphoreRelease>{});
    bind("checkpoint",native_pair::FreshSyncEntry<native_pair::FreshSyncCall::CheckpointMake>{});
    bind("checkpoint-arrive!",native_pair::FreshSyncEntry<native_pair::FreshSyncCall::CheckpointArrive>{});
    bind("checkpoint-await",native_pair::FreshSyncEntry<native_pair::FreshSyncCall::CheckpointAwait>{});
}
void array_lists(const Binder& bind) {
    bind("array-list?",native_pair::ArrayListEntry<native_pair::ArrayListCall::Predicate>{});
    bind("array-list-size",native_pair::ArrayListEntry<native_pair::ArrayListCall::Size>{});
    bind("array-list",native_pair::ArrayListEntry<native_pair::ArrayListCall::Make>{});
    bind("list->array-list",native_pair::ArrayListEntry<native_pair::ArrayListCall::FromList>{});
    bind("array-list->list",native_pair::ArrayListEntry<native_pair::ArrayListCall::ToList>{});
    bind("array-list-ref",native_pair::ArrayListEntry<native_pair::ArrayListCall::Ref>{});
    bind("array-list-set!",native_pair::ArrayListEntry<native_pair::ArrayListCall::Set>{});
    bind("array-list-add!",native_pair::ArrayListEntry<native_pair::ArrayListCall::Add>{});
    bind("array-list-pop!",native_pair::ArrayListEntry<native_pair::ArrayListCall::Pop>{});
    bind("array-list-reserve!",native_pair::ArrayListEntry<native_pair::ArrayListCall::Reserve>{});
}
using native_pair::SortedSetOperation;
using native_pair::SortedSetEntry;
constexpr const char* sorted_set_kind="sorted-set";
Tree sorted_set_build(const List& values,bool check_input_count) {
    if (check_input_count) capacity(values.size());
    Tree set;
    for (const auto& value:values) set=added(set,value,Nil{});
    return set;
}
List sorted_set_keys(const Tree& set) {
    List result;
    traverse(set,result,"keys");
    return result;
}
Value sorted_set_scalar(SortedSetOperation operation,const Tree& set,const Value& key) {
    switch (operation) {
    case SortedSetOperation::Min:
        nonempty(tree_size(set));
        return minimum(set).key;
    case SortedSetOperation::Max: {
        nonempty(tree_size(set));
        auto* node=set.get();
        while (node->right) node=node->right.get();
        return node->key;
    }
    case SortedSetOperation::Contains: return find(set,key)!=nullptr;
    case SortedSetOperation::Valid: return !red(set) && verify(set,nullptr,nullptr)>0;
    case SortedSetOperation::Predicate: return true;
    case SortedSetOperation::Size: return count(tree_size(set));
    case SortedSetOperation::Empty: return !set;
    default: throw Error("invalid sorted-set projection");
    }
}
void sorted_sets(const Binder& bind) {
    bind("sorted-set",SortedSetEntry<SortedSetOperation::Make>{});
    bind("list->sorted-set",SortedSetEntry<SortedSetOperation::FromList>{});
    bind("sorted-set->list",SortedSetEntry<SortedSetOperation::ToList>{});
    bind("sorted-set-contains?",SortedSetEntry<SortedSetOperation::Contains>{});
    bind("sorted-set-add",SortedSetEntry<SortedSetOperation::Add>{});
    bind("sorted-set-remove",SortedSetEntry<SortedSetOperation::Remove>{});
    bind("sorted-set-min",SortedSetEntry<SortedSetOperation::Min>{});
    bind("sorted-set-max",SortedSetEntry<SortedSetOperation::Max>{});
    bind("sorted-set-valid?",SortedSetEntry<SortedSetOperation::Valid>{});
    bind("sorted-set?",SortedSetEntry<SortedSetOperation::Predicate>{});
    bind("sorted-set-size",SortedSetEntry<SortedSetOperation::Size>{});
}
struct HeapEntry{std::int64_t priority;std::uint64_t order;Value value;};
struct Heap{std::vector<HeapEntry> entries;std::uint64_t next=0;std::size_t size()const{return entries.size();}};
bool later(const HeapEntry& a,const HeapEntry& b){return a.priority>b.priority||(a.priority==b.priority&&a.order>b.order);}
void heap_insert(Heap& h,const Value& priority,const Value& value){validate_collection_data(value);capacity(h.size()+1);if(h.next==UINT64_MAX)throw Error("priority-queue insertion counter exhausted");h.entries.push_back({integer(priority),h.next++,value});}
Value heap_pair(const HeapEntry& e){return cons(Value(e.priority),e.value);}
Heap build_heap(const List& values) {
    if (values.size()%2) throw Error("priority-queue requires alternating priorities and values");
    Heap h;
    for (std::size_t i=0;i<values.size();i+=2) heap_insert(h,values[i],values[i+1]);
    std::make_heap(h.entries.begin(),h.entries.end(),later);
    return h;
}
void heap_push(Heap& h,const Value& priority,const Value& value) {
    heap_insert(h,priority,value);
    std::push_heap(h.entries.begin(),h.entries.end(),later);
}
void heap_pop(Heap& h) {
    nonempty(h.size());
    std::pop_heap(h.entries.begin(),h.entries.end(),later);
    h.entries.pop_back();
}
Value heap_peek(const Heap& h) {
    nonempty(h.size());
    return heap_pair(h.entries.front());
}
Value heap_to_list(Heap h) {
    std::sort(h.entries.begin(),h.entries.end(),[](const auto& x,const auto& y){return later(y,x);});
    List result;
    for (const auto& e:h.entries) result.push_back(heap_pair(e));
    return result;
}
void heaps(const Binder& bind) {
    using namespace native_pair;
    bind("priority-queue",LiteralHeapEntry<LiteralHeap::Make>{});
    bind("priority-queue-push",LiteralHeapEntry<LiteralHeap::Push>{});
    bind("priority-queue-peek",LiteralHeapEntry<LiteralHeap::Peek>{});
    bind("priority-queue-pop",LiteralHeapEntry<LiteralHeap::Pop>{});
    bind("priority-queue->list",LiteralHeapEntry<LiteralHeap::ToList>{});
    bind("priority-queue?",LiteralHeapEntry<LiteralHeap::Predicate>{});
    bind("priority-queue-size",LiteralHeapEntry<LiteralHeap::Size>{});
}

void fifo_queue(const Binder& bind) {
    using native_pair::QueueEntry;
    using native_pair::QueueOperation;
    bind("queue",QueueEntry<QueueOperation::Make>{});
    bind("list->queue",QueueEntry<QueueOperation::FromList>{});
    bind("queue->list",QueueEntry<QueueOperation::ToList>{});
    bind("queue?",QueueEntry<QueueOperation::Predicate>{});
    bind("queue-size",QueueEntry<QueueOperation::Size>{});
    bind("queue-peek",QueueEntry<QueueOperation::Peek>{});
    bind("queue-enqueue",QueueEntry<QueueOperation::Enqueue>{});
    bind("queue-dequeue",QueueEntry<QueueOperation::Dequeue>{});
}
}
template<native_pair::SortedDictionary Operation>
Value native_pair::SortedDictionaryEntry<Operation>::operator()(Runtime&,Environment&,const List& args) const {
    return sorted_tree_call<Operation>(args);
}
Value native_pair::fold_sorted_dictionary(SortedDictionary operation,const List& args) {
    switch (operation) {
    case SortedDictionary::Make: return sorted_tree_call<SortedDictionary::Make>(args);
    case SortedDictionary::FromPairs: return sorted_tree_call<SortedDictionary::FromPairs>(args);
    case SortedDictionary::Get: return sorted_tree_call<SortedDictionary::Get>(args);
    case SortedDictionary::Contains: return sorted_tree_call<SortedDictionary::Contains>(args);
    case SortedDictionary::Set: return sorted_tree_call<SortedDictionary::Set>(args);
    case SortedDictionary::Remove: return sorted_tree_call<SortedDictionary::Remove>(args);
    case SortedDictionary::Items: return sorted_tree_call<SortedDictionary::Items>(args);
    case SortedDictionary::Min: return sorted_tree_call<SortedDictionary::Min>(args);
    case SortedDictionary::Max: return sorted_tree_call<SortedDictionary::Max>(args);
    case SortedDictionary::Valid: return sorted_tree_call<SortedDictionary::Valid>(args);
    case SortedDictionary::Predicate: return sorted_tree_call<SortedDictionary::Predicate>(args);
    case SortedDictionary::Size: return sorted_tree_call<SortedDictionary::Size>(args);
    case SortedDictionary::Empty: return sorted_tree_call<SortedDictionary::Empty>(args);
    case SortedDictionary::Keys: return sorted_tree_call<SortedDictionary::Keys>(args);
    case SortedDictionary::Values: return sorted_tree_call<SortedDictionary::Values>(args);
    case SortedDictionary::Count: break;
    }
    throw Error("invalid sorted-dictionary operation");
}
std::int64_t native_pair::literal_i64_array_size(std::size_t n) {
    capacity(n);
    return count(n);
}
Value native_pair::ArrayEntry::operator()(Runtime&, Environment&, const List& args) const {
    return boxed("array",sequence<List>(args));
}
Value native_pair::ArraySizeEntry::operator()(Runtime&, Environment&, const List& args) const {
    return collection_size(args,"array");
}
std::int64_t native_pair::literal_i64_queue_size(std::size_t n) {
    capacity(n);
    return count(n);
}
namespace native_pair {
template<QueueOperation Operation>
Value QueueEntry<Operation>::operator()(Runtime&, Environment&, const List& args) const {
    using Storage=std::deque<Value>;
    if constexpr (Operation==QueueOperation::Make) return boxed("queue",sequence<Storage>(args));
    else if constexpr (Operation==QueueOperation::Enqueue) return sequence_push_back<Storage>(args,"queue");
    else if constexpr (Operation==QueueOperation::Dequeue) return sequence_pop<Storage,true>(args,"queue");
    else if constexpr (Operation==QueueOperation::Peek) return sequence_end<Storage,true>(args,"queue");
    else if constexpr (Operation==QueueOperation::Size) return collection_size(args,"queue");
    else {
        arity(args,1);
        if constexpr (Operation==QueueOperation::FromList) return boxed("queue",sequence<Storage>(list(args[0])));
        else if constexpr (Operation==QueueOperation::ToList) {
            const auto& values=get<Storage>(args[0],"queue");
            return List(values.begin(),values.end());
        } else {
            static_assert(Operation==QueueOperation::Predicate);
            return collection(args[0],"queue")!=nullptr;
        }
    }
}
}
template<ProjectedSequence Kind, SequenceBinding Operation>
Value native_pair::ProjectedSequenceEntry<Kind,Operation>::operator()(Runtime&, Environment&, const List& args) const {
    constexpr auto kind=projection_kind<Kind>;
    if constexpr (Operation==SequenceBinding::Construct) return boxed(kind,sequence<List>(args));
    else if constexpr (Operation==SequenceBinding::FromList) return sequence_from_list<List>(args,kind);
    else if constexpr (Operation==SequenceBinding::ToList) return sequence_to_list<List>(args,kind);
    else if constexpr (Operation==SequenceBinding::Predicate) return collection_predicate(args,kind);
    else return collection_size(args,kind);
}
// These three Array operations are also called directly by authenticated
// sequence code, so retain their definitions outside this translation unit.
template struct native_pair::ProjectedSequenceEntry<ProjectedSequence::Array,SequenceBinding::Predicate>;
template struct native_pair::ProjectedSequenceEntry<ProjectedSequence::Array,SequenceBinding::ToList>;
template struct native_pair::ProjectedSequenceEntry<ProjectedSequence::Array,SequenceBinding::FromList>;
template<native_pair::TupleBinding Binding>
Value native_pair::TupleEntry<Binding>::operator()(Runtime&, Environment&, const List& args) const {
    if constexpr (Binding==TupleBinding::Constructor) {
        return boxed("tuple",sequence<List>(args));
    } else if constexpr (Binding==TupleBinding::Size) {
        return collection_size(args,"tuple");
    } else {
        arity(args,1);
        if constexpr (Binding==TupleBinding::FromList) {
            return boxed("tuple",sequence<List>(list(args[0])));
        } else if constexpr (Binding==TupleBinding::ToList) {
            const auto& values=get<List>(args[0],"tuple");
            return List(values.begin(),values.end());
        } else {
            static_assert(Binding==TupleBinding::IsTuple);
            return collection(args[0],"tuple")!=nullptr;
        }
    }
}
void install_tuple_api(const Binder& bind) {
    using namespace native_pair;
    const Binder identify=[&](const std::string& name, Function::Native native) {
        if (name=="tuple") return bind(name,TupleEntry<TupleBinding::Constructor>{});
        if (name=="list->tuple") return bind(name,TupleEntry<TupleBinding::FromList>{});
        if (name=="tuple->list") return bind(name,TupleEntry<TupleBinding::ToList>{});
        if (name=="tuple?") return bind(name,TupleEntry<TupleBinding::IsTuple>{});
        if (name=="tuple-size") return bind(name,TupleEntry<TupleBinding::Size>{});
        return bind(name,std::move(native));
    };
    sequence_api<List>(identify,"tuple",false,false,true);
}
std::int64_t native_pair::literal_i64_deque_size(std::size_t size) {
    capacity(size);
    return count(size);
}
template<native_pair::DequeCall Call>
Value native_pair::DequeEntry<Call>::operator()(Runtime&, Environment&, const List& args) const {
    if constexpr (Call==DequeCall::Make) {
        return boxed("deque",sequence<std::deque<Value>>(args));
    } else if constexpr (Call==DequeCall::Back) {
        return sequence_end<std::deque<Value>,false>(args,"deque");
    } else if constexpr (Call==DequeCall::Size) {
        return collection_size(args,"deque");
    } else {
        arity(args,1);
        if constexpr (Call==DequeCall::FromList) {
            return boxed("deque",sequence<std::deque<Value>>(list(args[0])));
        } else if constexpr (Call==DequeCall::ToList) {
            const auto& deque=get<std::deque<Value>>(args[0],"deque");
            return List(deque.begin(),deque.end());
        } else {
            static_assert(Call==DequeCall::IsDeque);
            return collection(args[0],"deque")!=nullptr;
        }
    }
}
template<native_pair::StackBinding Operation>
Value native_pair::StackEntry<Operation>::operator()(Runtime&, Environment&, const List& args) const {
    if constexpr (Operation==StackBinding::Make) return boxed("stack",sequence<List>(args));
    else if constexpr (Operation==StackBinding::Push) return sequence_push_back<List>(args,"stack");
    else if constexpr (Operation==StackBinding::Pop) return sequence_pop<List,false>(args,"stack");
    else if constexpr (Operation==StackBinding::Peek) return sequence_end<List,false>(args,"stack");
    else if constexpr (Operation==StackBinding::Size) return collection_size(args,"stack");
    else {
        arity(args,1);
        if constexpr (Operation==StackBinding::FromList) return boxed("stack",sequence<List>(list(args[0])));
        else if constexpr (Operation==StackBinding::ToList) {
            const auto& values=get<List>(args[0],"stack");
            return List(values.begin(),values.end());
        } else return collection(args[0],"stack")!=nullptr;
    }
}
template struct native_pair::StackEntry<native_pair::StackBinding::Make>;
template struct native_pair::StackEntry<native_pair::StackBinding::FromList>;
template struct native_pair::StackEntry<native_pair::StackBinding::ToList>;
template struct native_pair::StackEntry<native_pair::StackBinding::Predicate>;
template struct native_pair::StackEntry<native_pair::StackBinding::Push>;
template struct native_pair::StackEntry<native_pair::StackBinding::Pop>;
template struct native_pair::StackEntry<native_pair::StackBinding::Peek>;
template struct native_pair::StackEntry<native_pair::StackBinding::Size>;
std::size_t native_pair::literal_i64_array_index(const Value& value, std::size_t size) {
    return index(value,size,false);
}
namespace {
Value read_shared_lazy(const SharedLazyArray& array,const Value& at) {
    return array.read(index(at,array.size(),false));
}
}
Value native_pair::read_shared_lazy_array(const Value& array,const Value& at) {
    const auto* shared=shared_lazy(array);
    if (!shared) throw Error("expected shared lazy array");
    return read_shared_lazy(*shared,at);
}
namespace {
template<class Invoke>
Value array_ref_using(Environment& env,const List& a,const Invoke& force) {
    arity(a,2);
    if (auto shared=shared_lazy(a[0])) return read_shared_lazy(*shared,a[1]);
    if (auto object = std::get_if<ObjectRef>(&a[0].data); object && *object) {
        auto root = &env;
        while (root->parent) root = root->parent;
        auto builder = root->bindings.find("%lazy-builder-class");
        if (builder != root->bindings.end()) {
            auto type = std::get_if<ClassRef>(&builder->second.data);
            if (type && *type == (*object)->type) {
                auto& slots=(*object)->slots;
                auto at=index(a[1],static_cast<std::size_t>(integer(slots.at("size"))),false);
                if (!truth(slots.at("sealed"))) throw Error("lazy-builder is not sealed");
                auto key=std::to_string(at);
                auto state=slots.find("s"+key);
                if (state != slots.end() && integer(state->second)==2) return slots.at("v"+key);
                if (state != slots.end() && integer(state->second)==1) throw Error("recursive lazy-builder forcing");
                slots["s"+key]=std::int64_t{1};
                try {
                    auto result=force(slots.at("t"+key),List{slots.at("p"+key)});
                    slots["v"+key]=result;
                    slots["s"+key]=std::int64_t{2};
                    return result;
                } catch (...) { slots["s"+key]=std::int64_t{0}; throw; }
            }
        }
        auto scope = &env;
        while (scope->parent) scope = scope->parent;
        auto found = scope->bindings.find("%lazy-array-class");
        if (found != scope->bindings.end()) {
            auto type = std::get_if<ClassRef>(&found->second.data);
            if (type && *type == (*object)->type) {
                auto elements = list((*object)->slots.at("elements"));
                auto at = index(a[1],elements.size(),false);
                return force((*object)->slots.at("force"),List{elements[at]});
            }
        }
    }
    const auto& values = get<List>(a[0],"array");
    return values[index(a[1],values.size(),false)];
}
}
Value native_pair::ArrayRefEntry::operator()(Runtime& rt,Environment& env,const List& a) const {
    return array_ref_using(env,a,[&](const Value& callable,const List& arguments) {
        return rt.invoke(callable,arguments,env);
    });
}
Value native_pair::ArrayRefEntry::read(Runtime&,Environment& env,const List& a,const Force& force) const {
    return array_ref_using(env,a,force);
}

namespace {
enum class IndexedAction { Ref, Front, Set, Insert, Remove, Append, Prepend, Pop, PopFront, Rotate, MakeVector };
struct IndexedDescriptor {
    const char* name;
    const char* kind;
    IndexedAction action;
    unsigned arity;
};
constexpr IndexedDescriptor indexed_ops[]{
    {"vector-ref","vector",IndexedAction::Ref,2},
    {"tuple-ref","tuple",IndexedAction::Ref,2},
    {"deque-ref","deque",IndexedAction::Ref,2},
    {"deque-front","deque",IndexedAction::Front,1},
    {"vector-set","vector",IndexedAction::Set,3},
    {"array-set","array",IndexedAction::Set,3},
    {"deque-set","deque",IndexedAction::Set,3},
    {"array-insert","array",IndexedAction::Insert,3},
    {"array-remove","array",IndexedAction::Remove,2},
    {"array-append","array",IndexedAction::Append,2},
    {"array-pop","array",IndexedAction::Pop,1},
    {"deque-append","deque",IndexedAction::Append,2},
    {"deque-appendleft","deque",IndexedAction::Prepend,2},
    {"deque-pop","deque",IndexedAction::Pop,1},
    {"deque-popleft","deque",IndexedAction::PopFront,1},
    {"deque-rotate","deque",IndexedAction::Rotate,2},
    {"make-vector","vector",IndexedAction::MakeVector,2},
};
const IndexedDescriptor& indexed_op(native_pair::LiteralIndexed operation) {
    auto offset=static_cast<unsigned>(operation);
    if (offset >= std::size(indexed_ops)) throw Error("invalid indexed operation");
    return indexed_ops[offset];
}
std::size_t vector_capacity(const Value& value) {
    const auto size=integer(value);
    if(size<0 || size>count(limit)) throw Error("invalid vector size");
    return static_cast<std::size_t>(size);
}
template<IndexedAction Action, class C>
C edit_indexed(C values,const Value* operands) {
    if constexpr (Action==IndexedAction::Set) {
        *std::next(values.begin(),index(operands[0],values.size(),false))=operands[1];
    } else if constexpr (Action==IndexedAction::Insert) {
        const auto i=integer(operands[0]);
        const auto at=i==count(values.size())?values.size():index(operands[0],values.size(),false);
        values.insert(std::next(values.begin(),at),operands[1]);
    } else if constexpr (Action==IndexedAction::Remove) {
        values.erase(std::next(values.begin(),index(operands[0],values.size(),false)));
    } else if constexpr (Action==IndexedAction::Append) {
        values.push_back(operands[0]);
    } else if constexpr (Action==IndexedAction::Prepend) {
        if constexpr (requires { values.push_front(operands[0]); }) values.push_front(operands[0]);
        else values.insert(values.begin(),operands[0]);
    } else if constexpr (Action==IndexedAction::Pop) {
        values.pop_back();
    } else if constexpr (Action==IndexedAction::PopFront) {
        if constexpr (requires { values.pop_front(); }) values.pop_front();
        else values.erase(values.begin());
    } else if constexpr (Action==IndexedAction::Rotate) {
        const auto i=integer(operands[0]);
        if(!values.empty()) {
            const auto at=index(Value(i),values.size(),true);
            std::rotate(values.begin(),std::next(values.begin(),values.size()-at),values.end());
        }
    }
    return values;
}
template<IndexedAction Action> void check_indexed_element(const Value* operands) {
    if constexpr (Action==IndexedAction::Set || Action==IndexedAction::Insert) validate_collection_data(operands[1]);
    else if constexpr (Action==IndexedAction::Append || Action==IndexedAction::Prepend) validate_collection_data(operands[0]);
}
template<IndexedAction Action> void check_indexed_growth(std::size_t size) {
    if constexpr (Action==IndexedAction::Insert || Action==IndexedAction::Append || Action==IndexedAction::Prepend) capacity(size+1);
    else if constexpr (Action==IndexedAction::Pop || Action==IndexedAction::PopFront || Action==IndexedAction::Front) nonempty(size);
}
}
const char* native_pair::literal_indexed_name(LiteralIndexed operation) {return indexed_op(operation).name;}
const char* native_pair::literal_indexed_kind(LiteralIndexed operation) {return indexed_op(operation).kind;}
unsigned native_pair::literal_indexed_arity(LiteralIndexed operation) {return indexed_op(operation).arity;}
bool native_pair::literal_indexed_is_scalar(LiteralIndexed operation) {
    const auto action=indexed_op(operation).action;
    return action==IndexedAction::Ref || action==IndexedAction::Front;
}
std::optional<native_pair::LiteralIndexed> native_pair::literal_indexed_operation(std::string_view name) {
    for(std::size_t i=0;i<std::size(indexed_ops);++i)
        if(name==indexed_ops[i].name) return static_cast<LiteralIndexed>(i);
    return std::nullopt;
}
List native_pair::fold_literal_indexed(LiteralIndexed operation,List values,const List& operands) {
    capacity(values.size());
    const auto action=indexed_op(operation).action;
    const auto* args=operands.data();
    switch(action) {
    case IndexedAction::Ref: return {values[index(args[0],values.size(),false)]};
    case IndexedAction::Front: nonempty(values.size()); return {values.front()};
    case IndexedAction::Set:
        check_indexed_growth<IndexedAction::Set>(values.size());
        return edit_indexed<IndexedAction::Set>(std::move(values),args);
    case IndexedAction::Insert:
        check_indexed_growth<IndexedAction::Insert>(values.size());
        return edit_indexed<IndexedAction::Insert>(std::move(values),args);
    case IndexedAction::Remove:
        check_indexed_growth<IndexedAction::Remove>(values.size());
        return edit_indexed<IndexedAction::Remove>(std::move(values),args);
    case IndexedAction::Append:
        check_indexed_growth<IndexedAction::Append>(values.size());
        return edit_indexed<IndexedAction::Append>(std::move(values),args);
    case IndexedAction::Prepend:
        check_indexed_growth<IndexedAction::Prepend>(values.size());
        return edit_indexed<IndexedAction::Prepend>(std::move(values),args);
    case IndexedAction::Pop:
        check_indexed_growth<IndexedAction::Pop>(values.size());
        return edit_indexed<IndexedAction::Pop>(std::move(values),args);
    case IndexedAction::PopFront:
        check_indexed_growth<IndexedAction::PopFront>(values.size());
        return edit_indexed<IndexedAction::PopFront>(std::move(values),args);
    case IndexedAction::Rotate:
        check_indexed_growth<IndexedAction::Rotate>(values.size());
        return edit_indexed<IndexedAction::Rotate>(std::move(values),args);
    case IndexedAction::MakeVector: throw Error("invalid literal indexed fold");
    }
    throw Error("invalid literal indexed fold");
}
std::int64_t native_pair::fold_filled_vector_ref(const Value& size,const Value& fill,const Value& at) {
    (void)index(at,vector_capacity(size),false);
    return std::get<std::int64_t>(fill.data);
}
namespace {
using LazyIndexedKind=native_pair::LazyIndexedKind;
constexpr const char* lazy_indexed_kind(LazyIndexedKind kind) {
    return kind==LazyIndexedKind::Vector ? "vector" : "tuple";
}
constexpr const char* lazy_indexed_class(LazyIndexedKind kind) {
    return kind==LazyIndexedKind::Vector ? "%lazy-vector-class" : "%lazy-tuple-class";
}
template<class Invoke>
Value read_indexed_sequence(Environment& env,const List& a,LazyIndexedKind kind,const Invoke& force) {
    arity(a,2);
    if (const auto* object=std::get_if<ObjectRef>(&a[0].data);object && *object) {
        auto* scope=&env;
        while (scope->parent) scope=scope->parent;
        const auto found=scope->bindings.find(lazy_indexed_class(kind));
        if (found!=scope->bindings.end()) {
            const auto* type=std::get_if<ClassRef>(&found->second.data);
            if (type && *type==(*object)->type) {
                const auto at=index(a[1],static_cast<std::size_t>(integer((*object)->slots.at("size"))),false);
                return force((*object)->slots.at("force"),List{(*object)->slots.at("p"+std::to_string(at))});
            }
        }
    }
    const auto& values=get<List>(a[0],lazy_indexed_kind(kind));
    return values[index(a[1],values.size(),false)];
}
template<class Invoke>
Value make_indexed_sequence(Environment& env,const List& a,LazyIndexedKind kind,const Invoke& construct) {
    arity(a,1);
    auto elements=list(a[0]);
    capacity(elements.size());
    auto* scope=&env;
    while (scope->parent) scope=scope->parent;
    const auto promise_type=std::get<ClassRef>(scope->get("%promise-class").data);
    for (const auto& element:elements) {
        const auto* object=std::get_if<ObjectRef>(&element.data);
        if (!object || !*object || (*object)->type!=promise_type)
            throw Error(std::string("lazy-")+lazy_indexed_kind(kind)+" expects promises");
    }
    auto result=construct(scope->get("new"),List{scope->get(lazy_indexed_class(kind))});
    const auto object=std::get<ObjectRef>(result.data);
    object->slots["size"]=count(elements.size());
    object->slots["force"]=scope->get("force");
    for (std::size_t i=0;i<elements.size();++i) object->slots["p"+std::to_string(i)]=elements[i];
    return result;
}
}
Value native_pair::construct_lazy_indexed(Runtime&,Environment& env,const List& a,LazyIndexedKind kind,
        const LazyIndexedCallback& construct) {
    return make_indexed_sequence(env,a,kind,construct);
}
Value native_pair::read_lazy_indexed(Environment& env,const List& a,LazyIndexedKind kind,const LazyIndexedCallback& force) {
    return read_indexed_sequence(env,a,kind,force);
}
template<LazyIndexedKind Kind>
Value native_pair::LazyIndexedConstructor<Kind>::operator()(Runtime& rt,Environment& env,const List& a) const {
    return make_indexed_sequence(env,a,Kind,[&](const Value& callable,const List& args) {
        return rt.invoke(callable,args,env);
    });
}
bool native_pair::canonical_lazy_indexed_constructor(const Environment& env,LazyIndexedKind kind) {
    const auto name=kind==LazyIndexedKind::Vector ? "lazy-vector" : "lazy-tuple";
    const auto value=env.get(name);
    const auto* fn=std::get_if<std::shared_ptr<Function>>(&value.data);
    if (!fn || !*fn || (*fn)->replacement || !(*fn)->body.empty()) return false;
    return kind==LazyIndexedKind::Vector ? bool((*fn)->native.target<LazyIndexedConstructor<LazyIndexedKind::Vector>>()) :
        bool((*fn)->native.target<LazyIndexedConstructor<LazyIndexedKind::Tuple>>());
}
template<native_pair::LiteralIndexed Operation>
Value native_pair::LiteralIndexedEntry<Operation>::operator()(Runtime& rt,Environment& env,const List& a) const {
    constexpr auto spec=indexed_ops[static_cast<unsigned>(Operation)];
    constexpr auto action=spec.action;
    constexpr auto kind=std::string_view(spec.kind);
    using Container=std::conditional_t<kind=="deque",std::deque<Value>,List>;
    if constexpr (Operation==LiteralIndexed::VectorRef || Operation==LiteralIndexed::TupleRef) {
        constexpr auto type=Operation==LiteralIndexed::VectorRef ? LazyIndexedKind::Vector : LazyIndexedKind::Tuple;
        return read_indexed_sequence(env,a,type,[&](const Value& callable,const List& args) {
            return rt.invoke(callable,args,env);
        });
    } else if constexpr (action==IndexedAction::MakeVector) {
        if(a.size()!=1&&a.size()!=2)throw Error("make-vector requires size and optional fill");
        const auto n=vector_capacity(a[0]);
        auto fill=a.size()==2?a[1]:Value(Nil{});
        validate_collection_data(fill);
        return boxed("vector",List(n,fill));
    } else {
        arity(a,spec.arity);
        const auto* args=a.data()+1;
        check_indexed_element<action>(args);
        const auto& values=get<Container>(a[0],spec.kind);
        check_indexed_growth<action>(values.size());
        if constexpr (action==IndexedAction::Ref) return *std::next(values.begin(),index(args[0],values.size(),false));
        else if constexpr (action==IndexedAction::Front) return values.front();
        else return boxed(spec.kind,edit_indexed<action>(values,args));
    }
}
namespace {
using CircularList=std::list<Value>;
using native_pair::CircularCall;
using native_pair::CircularEntry;
template<CircularCall Op>
void check_circular_edit(std::size_t n) {
    if constexpr (Op==CircularCall::Append || Op==CircularCall::Prepend || Op==CircularCall::Insert)
        capacity(n+1);
    else if constexpr (Op==CircularCall::PopBack || Op==CircularCall::PopFront)
        nonempty(n);
}
template<CircularCall Op>
void circular_update(CircularList& values,const List& args,std::size_t offset) {
    if constexpr (Op==CircularCall::Set) {
        *std::next(values.begin(),index(args[offset],values.size(),true))=args[offset+1];
    } else if constexpr (Op==CircularCall::Append || Op==CircularCall::Prepend) {
        if constexpr (Op==CircularCall::Append) values.push_back(args[offset]);
        else values.push_front(args[offset]);
    } else if constexpr (Op==CircularCall::PopBack || Op==CircularCall::PopFront) {
        if constexpr (Op==CircularCall::PopBack) values.pop_back();
        else values.pop_front();
    } else if constexpr (Op==CircularCall::Insert) {
        const auto i=integer(args[offset]);
        const auto at=i==count(values.size()) ? values.size() : index(args[offset],values.size(),true);
        values.insert(std::next(values.begin(),at),args[offset+1]);
    } else if constexpr (Op==CircularCall::Remove) {
        values.erase(std::next(values.begin(),index(args[offset],values.size(),true)));
    } else if constexpr (Op==CircularCall::Rotate) {
        const auto i=integer(args[offset]);
        if (!values.empty()) {
            const auto at=index(Value(i),values.size(),true);
            values.splice(values.end(),values,values.begin(),std::next(values.begin(),at));
        }
    }
}
template<CircularCall Op>
Value circular_observe(const CircularList& values,const List& args,std::size_t offset) {
    if constexpr (Op==CircularCall::Ref) {
        return *std::next(values.begin(),index(args[offset],values.size(),true));
    } else {
        nonempty(values.size());
        if constexpr (Op==CircularCall::Front) return values.front();
        else return values.back();
    }
}
}
template<CircularCall Op>
Value native_pair::CircularEntry<Op>::operator()(Runtime&, Environment&, const List& args) const {
    constexpr auto kind="circular-list";
    if constexpr (Op==CircularCall::Make) return boxed(kind,sequence<CircularList>(args));
    else if constexpr (Op==CircularCall::Size) return collection_size(args,kind);
    else if constexpr (Op==CircularCall::Predicate) return collection_predicate(args,kind);
    else if constexpr (Op==CircularCall::FromList) return sequence_from_list<CircularList>(args,kind);
    else if constexpr (Op==CircularCall::ToList) return sequence_to_list<CircularList>(args,kind);
    else {
        constexpr bool indexed=Op==CircularCall::Ref || Op==CircularCall::Remove || Op==CircularCall::Rotate;
        constexpr bool item=Op==CircularCall::Append || Op==CircularCall::Prepend;
        constexpr bool indexed_item=Op==CircularCall::Set || Op==CircularCall::Insert;
        arity(args,indexed_item ? 3 : (indexed || item) ? 2 : 1);
        if constexpr (indexed_item) validate_collection_data(args[2]);
        else if constexpr (item) validate_collection_data(args[1]);
        const auto& prior=get<CircularList>(args[0],kind);
        if constexpr (Op==CircularCall::Ref || Op==CircularCall::Front || Op==CircularCall::Back)
            return circular_observe<Op>(prior,args,1);
        else {
            check_circular_edit<Op>(prior.size());
            auto values=prior;
            circular_update<Op>(values,args,1);
            return boxed(kind,std::move(values));
        }
    }
}
Value native_pair::circular_literal_result(CircularCall outer,CircularCall edit,const List& values,const List& arguments) {
    capacity(values.size());
    if (edit==CircularCall::None) {
        if (outer==CircularCall::Predicate) return true;
        if (outer==CircularCall::Size) return count(values.size());
        if (outer==CircularCall::Empty) return values.empty();
        if (outer==CircularCall::ToList) return values;
    }
    CircularList folded(values.begin(),values.end());
    switch (edit) {
        case CircularCall::Set: check_circular_edit<CircularCall::Set>(folded.size()); circular_update<CircularCall::Set>(folded,arguments,0); break;
        case CircularCall::Append: check_circular_edit<CircularCall::Append>(folded.size()); circular_update<CircularCall::Append>(folded,arguments,0); break;
        case CircularCall::Prepend: check_circular_edit<CircularCall::Prepend>(folded.size()); circular_update<CircularCall::Prepend>(folded,arguments,0); break;
        case CircularCall::PopBack: check_circular_edit<CircularCall::PopBack>(folded.size()); circular_update<CircularCall::PopBack>(folded,arguments,0); break;
        case CircularCall::PopFront: check_circular_edit<CircularCall::PopFront>(folded.size()); circular_update<CircularCall::PopFront>(folded,arguments,0); break;
        case CircularCall::Insert: check_circular_edit<CircularCall::Insert>(folded.size()); circular_update<CircularCall::Insert>(folded,arguments,0); break;
        case CircularCall::Remove: check_circular_edit<CircularCall::Remove>(folded.size()); circular_update<CircularCall::Remove>(folded,arguments,0); break;
        case CircularCall::Rotate: check_circular_edit<CircularCall::Rotate>(folded.size()); circular_update<CircularCall::Rotate>(folded,arguments,0); break;
        case CircularCall::Reverse: folded.reverse(); break;
        case CircularCall::None:
            switch (outer) {
                case CircularCall::Ref: return circular_observe<CircularCall::Ref>(folded,arguments,0);
                case CircularCall::Front: return circular_observe<CircularCall::Front>(folded,arguments,0);
                case CircularCall::Back: return circular_observe<CircularCall::Back>(folded,arguments,0);
                default: throw Error("invalid literal circular-list observer");
            }
        default: throw Error("invalid literal circular-list edit");
    }
    return List(folded.begin(),folded.end());
}
namespace {
using native_pair::DoublyListCall;
using native_pair::DoublyListEntry;
using DoublyStorage=std::list<Value>;
template<DoublyListCall Call> Value doubly_list_operation(const List& args) {
    constexpr auto kind="doubly-linked-list";
    if constexpr (Call==DoublyListCall::Make) return boxed(kind,sequence<DoublyStorage>(args));
    else if constexpr (Call==DoublyListCall::FromList) return sequence_from_list<DoublyStorage>(args,kind);
    else if constexpr (Call==DoublyListCall::ToList) return sequence_to_list<DoublyStorage>(args,kind);
    else if constexpr (Call==DoublyListCall::Predicate) return collection_predicate(args,kind);
    else if constexpr (Call==DoublyListCall::Size) return collection_size(args,kind);
    else if constexpr (Call==DoublyListCall::Front || Call==DoublyListCall::Back) {
        arity(args,1);
        const auto& values=get<DoublyStorage>(args[0],kind);
        nonempty(values.size());
        if constexpr (Call==DoublyListCall::Front) return values.front();
        else return values.back();
    } else if constexpr (Call==DoublyListCall::Ref) {
        arity(args,2);
        const auto& values=get<DoublyStorage>(args[0],kind);
        return *std::next(values.begin(),index(args[1],values.size(),false));
    } else if constexpr (Call==DoublyListCall::Set || Call==DoublyListCall::Insert) {
        arity(args,3);
        validate_collection_data(args[2]);
        const auto& previous=get<DoublyStorage>(args[0],kind);
        if constexpr (Call==DoublyListCall::Insert) capacity(previous.size()+1);
        auto values=previous;
        if constexpr (Call==DoublyListCall::Set) {
            *std::next(values.begin(),index(args[1],values.size(),false))=args[2];
        } else {
            const auto i=integer(args[1]);
            const auto at=i==count(values.size()) ? values.size() : index(args[1],values.size(),false);
            values.insert(std::next(values.begin(),at),args[2]);
        }
        return boxed(kind,std::move(values));
    } else if constexpr (Call==DoublyListCall::Append || Call==DoublyListCall::Prepend) {
        arity(args,2);
        validate_collection_data(args[1]);
        const auto& previous=get<DoublyStorage>(args[0],kind);
        capacity(previous.size()+1);
        auto values=previous;
        if constexpr (Call==DoublyListCall::Append) values.push_back(args[1]);
        else values.push_front(args[1]);
        return boxed(kind,std::move(values));
    } else if constexpr (Call==DoublyListCall::PopBack || Call==DoublyListCall::PopFront) {
        arity(args,1);
        const auto& previous=get<DoublyStorage>(args[0],kind);
        nonempty(previous.size());
        auto values=previous;
        if constexpr (Call==DoublyListCall::PopBack) values.pop_back();
        else values.pop_front();
        return boxed(kind,std::move(values));
    } else {
        static_assert(Call==DoublyListCall::Remove);
        arity(args,2);
        auto values=get<DoublyStorage>(args[0],kind);
        values.erase(std::next(values.begin(),index(args[1],values.size(),false)));
        return boxed(kind,std::move(values));
    }
}
void install_doubly_linked(const Binder& bind) {
    const auto entry=[&]<DoublyListCall Call>() { bind(native_pair::doubly_list_name(Call),DoublyListEntry<Call>{}); };
    entry.template operator()<DoublyListCall::Predicate>();
    entry.template operator()<DoublyListCall::Size>();
    entry.template operator()<DoublyListCall::Make>();
    entry.template operator()<DoublyListCall::FromList>();
    entry.template operator()<DoublyListCall::ToList>();
    entry.template operator()<DoublyListCall::Ref>();
    entry.template operator()<DoublyListCall::Set>();
    entry.template operator()<DoublyListCall::Front>();
    entry.template operator()<DoublyListCall::Back>();
    entry.template operator()<DoublyListCall::Append>();
    entry.template operator()<DoublyListCall::Prepend>();
    entry.template operator()<DoublyListCall::PopBack>();
    entry.template operator()<DoublyListCall::PopFront>();
    entry.template operator()<DoublyListCall::Insert>();
    entry.template operator()<DoublyListCall::Remove>();
}
}
template<native_pair::DoublyListCall Call>
Value native_pair::DoublyListEntry<Call>::operator()(Runtime&, Environment&, const List& args) const {
    return doubly_list_operation<Call>(args);
}
Value native_pair::project_literal_doubly_list(DoublyListCall outer, DoublyListCall edit, const List& values, const List& arguments) {
    List args{doubly_list_operation<DoublyListCall::Make>(values)};
    args.insert(args.end(),arguments.begin(),arguments.end());
    switch (edit) {
        case DoublyListCall::None: break;
        case DoublyListCall::Set: args={doubly_list_operation<DoublyListCall::Set>(args)}; break;
        case DoublyListCall::Append: args={doubly_list_operation<DoublyListCall::Append>(args)}; break;
        case DoublyListCall::Prepend: args={doubly_list_operation<DoublyListCall::Prepend>(args)}; break;
        case DoublyListCall::PopBack: args={doubly_list_operation<DoublyListCall::PopBack>(args)}; break;
        case DoublyListCall::PopFront: args={doubly_list_operation<DoublyListCall::PopFront>(args)}; break;
        case DoublyListCall::Insert: args={doubly_list_operation<DoublyListCall::Insert>(args)}; break;
        case DoublyListCall::Remove: args={doubly_list_operation<DoublyListCall::Remove>(args)}; break;
        case DoublyListCall::Reverse:
            args={doubly_list_operation<DoublyListCall::FromList>({
                list_reverse(doubly_list_operation<DoublyListCall::ToList>(args))})};
            break;
        default: throw Error("invalid literal doubly-linked-list edit");
    }
    switch (outer) {
        case DoublyListCall::ToList: return doubly_list_operation<DoublyListCall::ToList>(args);
        case DoublyListCall::Predicate: return doubly_list_operation<DoublyListCall::Predicate>(args);
        case DoublyListCall::Size: return doubly_list_operation<DoublyListCall::Size>(args);
        case DoublyListCall::Empty: return integer(doubly_list_operation<DoublyListCall::Size>(args))==0;
        case DoublyListCall::Ref: return doubly_list_operation<DoublyListCall::Ref>(args);
        case DoublyListCall::Front: return doubly_list_operation<DoublyListCall::Front>(args);
        case DoublyListCall::Back: return doubly_list_operation<DoublyListCall::Back>(args);
        default: throw Error("invalid literal doubly-linked-list projection");
    }
}
Value native_pair::sorted_set_contains(const Value& set,const Value& key) {
    key_code(key); // Ordinary contains validates the key before the set.
    return sorted_set_scalar(SortedSetOperation::Contains,tree(set,sorted_set_kind),key);
}
Value native_pair::sorted_set_add(const Value& set,const Value& key) {
    return tree_value(added(tree(set,sorted_set_kind),key,Nil{}),sorted_set_kind);
}
template<native_pair::SortedSetOperation Operation>
Value native_pair::SortedSetEntry<Operation>::operator()(Runtime&, Environment&, const List& args) const {
    using Op=SortedSetOperation;
    if constexpr (Operation==Op::Make) return tree_value(sorted_set_build(args,true),sorted_set_kind);
    else if constexpr (Operation==Op::Size) return collection_size(args,sorted_set_kind);
    else if constexpr (Operation==Op::Predicate) return collection_predicate(args,sorted_set_kind);
    else {
        constexpr bool keyed=Operation==Op::Contains || Operation==Op::Add || Operation==Op::Remove;
        arity(args,keyed?2:1);
        if constexpr (Operation==Op::FromList)
            return tree_value(sorted_set_build(list(args[0]),false),sorted_set_kind);
        else if constexpr (Operation==Op::Contains) return sorted_set_contains(args[0],args[1]);
        else if constexpr (Operation==Op::Add) return sorted_set_add(args[0],args[1]);
        else {
            const auto& set=tree(args[0],sorted_set_kind);
            if constexpr (Operation==Op::Remove) return tree_value(removed(set,args[1]),sorted_set_kind);
            else if constexpr (Operation==Op::ToList) return sorted_set_keys(set);
            else return sorted_set_scalar(Operation,set,Value(Nil{}));
        }
    }
}
List native_pair::literal_i64_sorted_set(SortedSetOperation projection, SortedSetOperation constructor,
                                        SortedSetOperation modifier, const List& values, const Value& key) {
    using Op=SortedSetOperation;
    auto set=sorted_set_build(values,constructor==Op::Make);
    if (modifier==Op::Add) set=added(set,key,Nil{});
    else if (modifier==Op::Remove) set=removed(set,key);
    if (projection==Op::ToList) return sorted_set_keys(set);
    return List{sorted_set_scalar(projection,set,key)};
}
template<native_pair::LiteralHeap Operation>
Value native_pair::LiteralHeapEntry<Operation>::operator()(Runtime&,Environment&,const List& args) const {
    if constexpr (Operation==LiteralHeap::Make) {
        return boxed("priority-queue",build_heap(args));
    } else if constexpr (Operation==LiteralHeap::Predicate) {
        return collection_predicate(args,"priority-queue");
    } else if constexpr (Operation==LiteralHeap::Size) {
        return collection_size(args,"priority-queue");
    } else if constexpr (Operation==LiteralHeap::Push) {
        arity(args,3);
        auto h=get<Heap>(args[0],"priority-queue");
        heap_push(h,args[1],args[2]);
        return boxed("priority-queue",std::move(h));
    } else {
        arity(args,1);
        if constexpr (Operation==LiteralHeap::Peek) return heap_peek(get<Heap>(args[0],"priority-queue"));
        else if constexpr (Operation==LiteralHeap::ToList) return heap_to_list(get<Heap>(args[0],"priority-queue"));
        else if constexpr (Operation==LiteralHeap::Pop) {
            auto h=get<Heap>(args[0],"priority-queue");
            heap_pop(h);
            return boxed("priority-queue",std::move(h));
        }
    }
}
Value native_pair::fold_literal_heap(LiteralHeap observer,LiteralHeap edit,const List& input,const List& operands) {
    auto h=build_heap(input);
    if (edit==LiteralHeap::Push) heap_push(h,operands[0],operands[1]);
    else if (edit==LiteralHeap::Pop) heap_pop(h);
    switch(observer) {
    case LiteralHeap::Peek: return heap_peek(h);
    case LiteralHeap::ToList: return heap_to_list(std::move(h));
    case LiteralHeap::Size: return count(h.size());
    case LiteralHeap::Predicate: return true;
    case LiteralHeap::Empty: return h.size()==0;
    default: throw Error("invalid literal heap observer");
    }
}
template<native_pair::OrdinarySetCall Call>
Value native_pair::OrdinarySetEntry<Call>::operator()(Runtime&, Environment&, const List& args) const {
    using Op=OrdinarySetCall;
    if constexpr (Call==Op::Make) return boxed("set",make_set(args));
    else if constexpr (Call==Op::Predicate) return collection_predicate(args,"set");
    else if constexpr (Call==Op::Size) return collection_size(args,"set");
    else if constexpr (Call==Op::FromList) {
        arity(args,1);
        return boxed("set",make_set(list(args[0])));
    } else if constexpr (Call==Op::ToList) {
        arity(args,1);
        return set_values(get<Set>(args[0],"set"));
    } else if constexpr (Call==Op::Contains) {
        arity(args,2);
        return get<Set>(args[0],"set").contains(key_code(args[1]));
    } else if constexpr (Call==Op::Add) {
        arity(args,2);
        auto key=key_code(args[1]);
        return boxed("set",set_added(get<Set>(args[0],"set"),std::move(key),args[1]));
    } else {
        static_assert(Call==Op::Remove);
        arity(args,2);
        auto result=get<Set>(args[0],"set");
        result.erase(key_code(args[1]));
        return boxed("set",std::move(result));
    }
}
List native_pair::project_literal_ordinary_set(OrdinarySetCall outer, OrdinarySetCall edit, const List& values,
                                                const Value& edit_key, const Value& query, const List& right) {
    using Op=OrdinarySetCall;
    if (outer==Op::SubsetStep) {
        const auto other=make_set(right);
        return List{std::all_of(values.begin(),values.end(),[&](const auto& value) {
            return other.contains(key_code(value));
        })};
    }
    auto set=make_set(values);
    if (edit==Op::Add) set=set_added(set,key_code(edit_key),edit_key);
    else if (edit==Op::Remove) set.erase(key_code(edit_key));
    else if (edit==Op::Union || edit==Op::Intersection || edit==Op::Difference || edit==Op::SymmetricDifference) {
        const auto other=make_set(right);
        List combined;
        for (const auto& [key,value] : set) {
            const bool member=other.contains(key);
            if (edit==Op::Union || (edit==Op::Intersection ? member : !member)) combined.push_back(value);
        }
        if (edit==Op::Union || edit==Op::SymmetricDifference)
            for (const auto& [key,value] : other)
                if (!set.contains(key)) combined.push_back(value);
        set=make_set(combined);
    }
    if (outer==Op::Subset) {
        const auto other=make_set(right);
        return List{std::all_of(set.begin(),set.end(),[&](const auto& entry) {
            return other.contains(entry.first);
        })};
    }
    switch (outer) {
        case Op::ToList: return set_values(set);
        case Op::Contains: return List{set.contains(key_code(query))};
        case Op::Predicate: return List{true};
        case Op::Size: return List{count(set.size())};
        case Op::Empty: return List{set.empty()};
        default: throw Error("invalid literal set projection");
    }
}
namespace {
template<native_pair::ArrayListCall Operation>
Value array_list_native(const List& a) {
    using native_pair::ArrayListCall;
    if constexpr (Operation==ArrayListCall::Make) {
        capacity(a.size()); for(const auto& v:a)validate_collection_data(v);
        return AdvancedCollectionRef(std::make_shared<ArrayList>(a));
    }
    else if constexpr (Operation==ArrayListCall::FromList) {
        arity(a,1);auto values=list(a[0]);capacity(values.size());for(const auto& v:values)validate_collection_data(v);
        return AdvancedCollectionRef(std::make_shared<ArrayList>(std::move(values)));
    }
    else if constexpr (Operation==ArrayListCall::ToList) {
        arity(a,1);const auto& items=array_list(a[0]);std::lock_guard lock(items.mutex);return items.values;
    }
    else if constexpr (Operation==ArrayListCall::Ref) {
        arity(a,2);const auto& items=array_list(a[0]);std::lock_guard lock(items.mutex);return items.values[index(a[1],items.values.size(),false)];
    }
    else if constexpr (Operation==native_pair::ArrayListCall::Set) {
        arity(a,3);validate_collection_data(a[2]);const auto& items=array_list(a[0]);std::lock_guard lock(items.mutex);items.values[index(a[1],items.values.size(),false)]=a[2];return Unit{};
    }
    else if constexpr (Operation==native_pair::ArrayListCall::Add) {
        arity(a,2);validate_collection_data(a[1]);const auto& items=array_list(a[0]);std::lock_guard lock(items.mutex);capacity(items.values.size()+1);items.values.push_back(a[1]);return Unit{};
    }
    else if constexpr (Operation==native_pair::ArrayListCall::Pop) {
        arity(a,1);const auto& items=array_list(a[0]);std::lock_guard lock(items.mutex);nonempty(items.values.size());Value result=items.values.back();items.values.pop_back();return result;
    }
    else if constexpr (Operation==native_pair::ArrayListCall::Reserve) {
        arity(a,2);auto requested=integer(a[1]);if(requested<0||static_cast<std::uint64_t>(requested)>limit)throw Error("invalid array-list capacity");
        const auto& items=array_list(a[0]);std::lock_guard lock(items.mutex);items.values.reserve(static_cast<std::size_t>(requested));return Unit{};
    }
    else if constexpr (Operation==ArrayListCall::Predicate) {
        arity(a,1); return collection(a[0],"array-list")!=nullptr;
    } else return collection_size(a,"array-list");
}
}
template<native_pair::ArrayListCall Operation>
Value native_pair::ArrayListEntry<Operation>::operator()(Runtime&,Environment&,const List& a) const {
    return array_list_native<Operation>(a);
}
Value native_pair::native_array_list_call(ArrayListCall operation,const List& args) {
    switch (operation) {
        case ArrayListCall::Make: return array_list_native<ArrayListCall::Make>(args);
        case ArrayListCall::FromList: return array_list_native<ArrayListCall::FromList>(args);
        case ArrayListCall::ToList: return array_list_native<ArrayListCall::ToList>(args);
        case ArrayListCall::Ref: return array_list_native<ArrayListCall::Ref>(args);
        case ArrayListCall::Predicate: return array_list_native<ArrayListCall::Predicate>(args);
        case ArrayListCall::Size: return array_list_native<ArrayListCall::Size>(args);
        case ArrayListCall::Set: return array_list_native<ArrayListCall::Set>(args);
        case ArrayListCall::Add: return array_list_native<ArrayListCall::Add>(args);
        case ArrayListCall::Pop: return array_list_native<ArrayListCall::Pop>(args);
        case ArrayListCall::Reserve: return array_list_native<ArrayListCall::Reserve>(args);
    }
    throw Error("invalid native array-list operation");
}
template struct native_pair::ArrayListEntry<native_pair::ArrayListCall::Make>;
template struct native_pair::ArrayListEntry<native_pair::ArrayListCall::FromList>;
template struct native_pair::ArrayListEntry<native_pair::ArrayListCall::ToList>;
template struct native_pair::ArrayListEntry<native_pair::ArrayListCall::Ref>;
template struct native_pair::ArrayListEntry<native_pair::ArrayListCall::Predicate>;
template struct native_pair::ArrayListEntry<native_pair::ArrayListCall::Size>;
template struct native_pair::ArrayListEntry<native_pair::ArrayListCall::Set>;
template struct native_pair::ArrayListEntry<native_pair::ArrayListCall::Add>;
template struct native_pair::ArrayListEntry<native_pair::ArrayListCall::Pop>;
template struct native_pair::ArrayListEntry<native_pair::ArrayListCall::Reserve>;
std::size_t native_pair::literal_array_list_index(const Value& value,std::size_t n) {
    return index(value,n,false);
}
Value native_pair::SharedLazyArrayEntry::operator()(Runtime&,Environment&,const List& args) const {
        arity(args,1);
        auto descriptors=list(args[0]); capacity(descriptors.size());
        std::vector<SharedLazyInput> checked;
        checked.reserve(descriptors.size());
        for (const auto& descriptor : descriptors) {
            auto fields=list(descriptor);
            if (fields.size()!=2) throw Error("invalid shared lazy descriptor");
            auto op=std::get_if<Symbol>(&fields[0].data);
            if (!op || op->lexical_context) throw Error("invalid shared lazy descriptor");
            if (!shared_scalar(fields[1])) throw Error("shared lazy input must be immutable scalar data");
            if (op->name()=="literal") checked.emplace_back(SharedLazyArray::Operation::literal,fields[1]);
            else if (op->name()=="random") {
                const auto* real=std::get_if<double>(&fields[1].data);
                if (!numeric(fields[1]) || (real && !std::isfinite(*real)) || !truth(numeric_binary('>',fields[1],Value(std::int64_t{0}))))
                    throw Error("invalid shared lazy random limit");
                checked.emplace_back(SharedLazyArray::Operation::random,fields[1]);
            } else throw Error("unsupported shared lazy operation");
        }
        return make_shared_lazy_array(checked);
}
Value native_pair::make_literal_shared_lazy_array(const Value& value) {
    if (!shared_scalar(value)) throw Error("shared lazy input must be immutable scalar data");
    SharedLazyInput checked{SharedLazyArray::Operation::literal,value};
    return make_shared_lazy_array({&checked,1});
}
namespace {
template<native_pair::FreshSyncCall Operation>
Value semaphore_native(const List& a) {
    using native_pair::FreshSyncCall;
    if constexpr (Operation==FreshSyncCall::SemaphoreMake) {
        arity(a,1);auto n=integer(a[0]);if(n<1||n>count(limit))throw Error("invalid semaphore capacity");
        return AdvancedCollectionRef(std::make_shared<SyncCounter>("semaphore",n,n));
    }
    else if constexpr (Operation==FreshSyncCall::SemaphoreAcquire) {
        arity(a,2);const auto& s=sync_counter(a[0],"semaphore");auto timeout=sync_timeout(a[1]);
        std::unique_lock lock(s.mutex);if(!s.changed.wait_for(lock,timeout,[&]{return s.value>0;}))return false;
        --s.value;return true;
    }
    else if constexpr (Operation==FreshSyncCall::SemaphoreRelease) {
        arity(a,1);const auto& s=sync_counter(a[0],"semaphore");
        {std::lock_guard lock(s.mutex);if(s.value>=s.maximum)throw Error("semaphore release exceeds capacity");++s.value;}
        s.changed.notify_one();return Unit{};
    }
    else if constexpr (Operation==FreshSyncCall::CheckpointMake) {
        arity(a,1);auto n=integer(a[0]);if(n<0||n>count(limit))throw Error("invalid checkpoint count");
        return AdvancedCollectionRef(std::make_shared<SyncCounter>("checkpoint",n,n));
    }
    else if constexpr (Operation==FreshSyncCall::CheckpointArrive) {
        arity(a,1);const auto& c=sync_counter(a[0],"checkpoint");bool done;
        {std::lock_guard lock(c.mutex);if(c.value==0)throw Error("checkpoint already complete");done=--c.value==0;}
        if(done)c.changed.notify_all();return done;
    }
    else if constexpr (Operation==FreshSyncCall::CheckpointAwait) {
        arity(a,2);const auto& c=sync_counter(a[0],"checkpoint");auto timeout=sync_timeout(a[1]);
        std::unique_lock lock(c.mutex);return c.changed.wait_for(lock,timeout,[&]{return c.value==0;});
    }
}
}
template<>
Value native_pair::FreshSyncEntry<native_pair::FreshSyncCall::SemaphoreMake>::operator()(Runtime&,Environment&,const List& args) const {
    return semaphore_native<FreshSyncCall::SemaphoreMake>(args);
}
template<>
Value native_pair::FreshSyncEntry<native_pair::FreshSyncCall::SemaphoreAcquire>::operator()(Runtime&,Environment&,const List& args) const {
    return semaphore_native<FreshSyncCall::SemaphoreAcquire>(args);
}
template<>
Value native_pair::FreshSyncEntry<native_pair::FreshSyncCall::SemaphoreRelease>::operator()(Runtime&,Environment&,const List& args) const {
    return semaphore_native<FreshSyncCall::SemaphoreRelease>(args);
}
template<>
Value native_pair::FreshSyncEntry<native_pair::FreshSyncCall::CheckpointMake>::operator()(Runtime&,Environment&,const List& args) const {
    return semaphore_native<FreshSyncCall::CheckpointMake>(args);
}
template<>
Value native_pair::FreshSyncEntry<native_pair::FreshSyncCall::CheckpointArrive>::operator()(Runtime&,Environment&,const List& args) const {
    return semaphore_native<FreshSyncCall::CheckpointArrive>(args);
}
template<>
Value native_pair::FreshSyncEntry<native_pair::FreshSyncCall::CheckpointAwait>::operator()(Runtime&,Environment&,const List& args) const {
    return semaphore_native<FreshSyncCall::CheckpointAwait>(args);
}
namespace {
ObjectRef builder_object(Environment& env,const Value& value) {
    auto scope = &env;
    while (scope->parent) scope = scope->parent;
    auto found = scope->bindings.find("%lazy-builder-class");
    auto object = std::get_if<ObjectRef>(&value.data);
    if (!object || !*object || found == scope->bindings.end()) throw Error("expected lazy-builder");
    auto type = std::get_if<ClassRef>(&found->second.data);
    if (!type || *type != (*object)->type) throw Error("expected lazy-builder");
    return *object;
}
}
namespace {
template<class Construct>
Value make_lazy_builder_using(Environment& env,const List& a,Construct construct) {
    arity(a,2);
    auto n = integer(a[0]);
    if (n < 0 || n > count(limit)) throw Error("invalid lazy-builder size");
    List transforms;
    if (std::holds_alternative<std::shared_ptr<Function>>(a[1].data))
        transforms = List(static_cast<std::size_t>(n),a[1]);
    else {
        transforms = list(a[1]);
        if (transforms.size() != static_cast<std::size_t>(n)) throw Error("lazy-builder transform count mismatch");
        for (const auto& fn : transforms)
            if (!std::holds_alternative<std::shared_ptr<Function>>(fn.data)) throw Error("expected function");
    }
    auto scope = &env;
    while (scope->parent) scope = scope->parent;
    auto value = construct(*scope,List{scope->get("%lazy-builder-class")});
    auto object = std::get<ObjectRef>(value.data);
    object->slots["size"] = n;
    object->slots["count"] = std::int64_t{0};
    object->slots["sealed"] = false;
    for (std::size_t i=0;i<transforms.size();++i) object->slots["t"+std::to_string(i)] = transforms[i];
    return value;
}
}
template<> Value native_pair::LazyBuilderEntry<native_pair::LazyBuilderCall::Make>::operator()(
    Runtime& rt,Environment& env,const List& args) const {
    return make_lazy_builder_using(env,args,[&](Environment& scope,const List& operands) {
        return rt.invoke(scope.get("new"),operands,env);
    });
}
Value native_pair::make_checked_lazy_builder(Runtime& rt,Environment& env,const List& args) {
    return make_lazy_builder_using(env,args,[&](Environment& scope,const List& operands) {
        if (!canonical_object_call(scope,ObjectCall::New))
            throw Error("compiled lazy builder requires canonical new");
        return ObjectNewEntry{}(rt,env,operands);
    });
}
template<> Value native_pair::LazyBuilderEntry<native_pair::LazyBuilderCall::Contribute>::operator()(
    Runtime&,Environment& env,const List& a) const {
    arity(a,3); auto object=builder_object(env,a[0]);
    if (truth(object->slots.at("sealed"))) throw Error("lazy-builder is sealed");
    auto at=index(a[1],static_cast<std::size_t>(integer(object->slots.at("size"))),false);
    auto key=std::to_string(at);
    if (object->slots.contains("p"+key)) throw Error("duplicate lazy-builder contribution");
    validate_collection_data(a[2]);
    object->slots["p"+key]=a[2];
    object->slots["count"]=integer(object->slots.at("count"))+1;
    return a[0];
}
template<> Value native_pair::LazyBuilderEntry<native_pair::LazyBuilderCall::Seal>::operator()(
    Runtime&,Environment& env,const List& a) const {
    arity(a,1); auto object=builder_object(env,a[0]);
    if (truth(object->slots.at("sealed"))) throw Error("lazy-builder is sealed");
    if (integer(object->slots.at("count")) != integer(object->slots.at("size"))) throw Error("incomplete lazy-builder");
    object->slots["sealed"]=true; return a[0];
}
bool native_pair::is_shared_lazy_array(const Value& value) {
    return shared_lazy(value)!=nullptr;
}
Value native_pair::SharedLazyArrayPredicateEntry::operator()(Runtime&,Environment&,const List& args) const {
    arity(args,1);
    return is_shared_lazy_array(args[0]);
}
void install_advanced_collections(const Binder& bind){
    bind("lazy-builder",native_pair::LazyBuilderEntry<native_pair::LazyBuilderCall::Make>{});
    bind("lazy-contribute!",native_pair::LazyBuilderEntry<native_pair::LazyBuilderCall::Contribute>{});
    bind("lazy-seal!",native_pair::LazyBuilderEntry<native_pair::LazyBuilderCall::Seal>{});
    bind("shared-lazy-array",native_pair::SharedLazyArrayEntry{});
    bind("%shared-lazy-array?",native_pair::SharedLazyArrayPredicateEntry{});
    synchronization(bind);
    array_lists(bind);
    const Binder vector_bind=[&bind](const std::string& name,Function::Native entry) {
        if (name=="vector-set") return bind(name,native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::VectorSet>{});
        return bind(name,std::move(entry));
    };
    sequence_api<List,false,true>(vector_bind,"vector",true,false,true);
    bind("lazy-vector",native_pair::LazyIndexedConstructor<LazyIndexedKind::Vector>{});
    bind("vector-ref",native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::VectorRef>{});
    bind("make-vector",native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::MakeVector>{});
    install_tuple_api(bind);
    bind("lazy-tuple",native_pair::LazyIndexedConstructor<LazyIndexedKind::Tuple>{});
    bind("tuple-ref",native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::TupleRef>{});
    const Binder array_bind=[&bind](const std::string& name,Function::Native entry) {
        if (name=="array-set") return bind(name,native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::ArraySet>{});
        return bind(name,std::move(entry));
    };
    sequence_api<List,true>(array_bind,"array",true,false,true);
    bind("array-ref",native_pair::ArrayRefEntry{});
    bind("array-append",native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::ArrayAppend>{});
    bind("array-pop",native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::ArrayPop>{});
    bind("array-insert",native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::ArrayInsert>{});
    bind("array-remove",native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::ArrayRemove>{});
    const Binder deque_bind=[&bind](const std::string& name,Function::Native entry) {
        using namespace native_pair;
        if (name==deque_call_name(DequeCall::Make)) return bind(name,DequeEntry<DequeCall::Make>{});
        if (name==deque_call_name(DequeCall::FromList)) return bind(name,DequeEntry<DequeCall::FromList>{});
        if (name==deque_call_name(DequeCall::ToList)) return bind(name,DequeEntry<DequeCall::ToList>{});
        if (name==deque_call_name(DequeCall::IsDeque)) return bind(name,DequeEntry<DequeCall::IsDeque>{});
        if (name==deque_call_name(DequeCall::Size)) return bind(name,DequeEntry<DequeCall::Size>{});
        if (name=="deque-ref") return bind(name,LiteralIndexedEntry<LiteralIndexed::DequeRef>{});
        if (name=="deque-set") return bind(name,LiteralIndexedEntry<LiteralIndexed::DequeSet>{});
        return bind(name,std::move(entry));
    };
    sequence_api<std::deque<Value>>(deque_bind,"deque",true,false,true);
    bind("deque-back",native_pair::DequeEntry<native_pair::DequeCall::Back>{});
    bind("deque-front",native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::DequeFront>{});
    bind("deque-append",native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::DequeAppend>{});
    bind("deque-appendleft",native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::DequePrepend>{});
    bind("deque-pop",native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::DequePop>{});
    bind("deque-popleft",native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::DequePopFront>{});
    bind("deque-rotate",native_pair::LiteralIndexedEntry<native_pair::LiteralIndexed::DequeRotate>{});
    fifo_queue(bind);
    using native_pair::StackBinding;
    using native_pair::StackEntry;
    bind("stack",StackEntry<StackBinding::Make>{});
    bind("list->stack",StackEntry<StackBinding::FromList>{});
    bind("stack->list",StackEntry<StackBinding::ToList>{});
    bind("stack?",StackEntry<StackBinding::Predicate>{});
    bind("stack-size",StackEntry<StackBinding::Size>{});
    bind("stack-peek",StackEntry<StackBinding::Peek>{});
    bind("stack-push",StackEntry<StackBinding::Push>{});
    bind("stack-pop",StackEntry<StackBinding::Pop>{});
    install_doubly_linked(bind);
    bind("circular-list",CircularEntry<CircularCall::Make>{});
    bind("list->circular-list",CircularEntry<CircularCall::FromList>{});
    bind("circular-list->list",CircularEntry<CircularCall::ToList>{});
    bind("circular-list?",CircularEntry<CircularCall::Predicate>{});
    bind("circular-list-size",CircularEntry<CircularCall::Size>{});
    bind("circular-list-ref",CircularEntry<CircularCall::Ref>{});
    bind("circular-list-set",CircularEntry<CircularCall::Set>{});
    bind("circular-list-append",CircularEntry<CircularCall::Append>{});
    bind("circular-list-prepend",CircularEntry<CircularCall::Prepend>{});
    bind("circular-list-pop-back",CircularEntry<CircularCall::PopBack>{});
    bind("circular-list-pop-front",CircularEntry<CircularCall::PopFront>{});
    bind("circular-list-insert",CircularEntry<CircularCall::Insert>{});
    bind("circular-list-remove",CircularEntry<CircularCall::Remove>{});
    bind("circular-list-rotate",CircularEntry<CircularCall::Rotate>{});
    bind("circular-list-front",CircularEntry<CircularCall::Front>{});
    bind("circular-list-back",CircularEntry<CircularCall::Back>{});
    sets(bind);trees(bind);sorted_sets(bind);heaps(bind);
}
}
