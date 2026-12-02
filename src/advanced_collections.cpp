#include "advanced_collections.hpp"
#include <algorithm>
#include <deque>
#include <chrono>
#include <condition_variable>
#include <iterator>
#include <list>
#include <mutex>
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
void common(const Binder& bind, const std::string& prefix, const std::string& kind) {
    bind(prefix+"?", [kind](Runtime&, Environment&, const List& a)->Value { arity(a,1); return collection(a[0],kind)!=nullptr; });
    bind(prefix+"-size", [kind](Runtime&, Environment&, const List& a)->Value { arity(a,1); auto p=collection(a[0],kind); if(!p) throw Error("expected "+kind); return count(p->size()); });
}
template<class C> C sequence(const List& values) {
    capacity(values.size());
    for (const auto& v:values) validate_collection_data(v);
    return C(values.begin(),values.end());
}
template<class C> void sequence_api(const Binder& bind, const std::string& kind, bool mutable_shape, bool wrap, bool indexed) {
    common(bind,kind,kind);
    bind(kind,[kind](Runtime&,Environment&,const List& a)->Value { return boxed(kind,sequence<C>(a)); });
    bind("list->"+kind,[kind](Runtime&,Environment&,const List& a)->Value { arity(a,1); return boxed(kind,sequence<C>(list(a[0]))); });
    bind(kind+"->list",[kind](Runtime&,Environment&,const List& a)->Value { arity(a,1); const auto& c=get<C>(a[0],kind); return List(c.begin(),c.end()); });
    if(indexed) {
        bind(kind+"-ref",[kind,wrap](Runtime&,Environment&,const List& a)->Value { arity(a,2); const auto& c=get<C>(a[0],kind); return *std::next(c.begin(),index(a[1],c.size(),wrap)); });
        if(mutable_shape) bind(kind+"-set",[kind,wrap](Runtime&,Environment&,const List& a)->Value { arity(a,3); validate_collection_data(a[2]); auto c=get<C>(a[0],kind); *std::next(c.begin(),index(a[1],c.size(),wrap))=a[2]; return boxed(kind,std::move(c)); });
    }
}
template<class C> void ends(const Binder& bind, const std::string& kind, const std::string& front, const std::string& back) {
    if(!front.empty()) bind(kind+"-"+front,[kind](Runtime&,Environment&,const List& a)->Value { arity(a,1); const auto& c=get<C>(a[0],kind); nonempty(c.size()); return c.front(); });
    if(!back.empty()) bind(kind+"-"+back,[kind](Runtime&,Environment&,const List& a)->Value { arity(a,1); const auto& c=get<C>(a[0],kind); nonempty(c.size()); return c.back(); });
}
template<class C> void push_back(const Binder& bind,const std::string& kind,const std::string& name) {
    bind(kind+"-"+name,[kind](Runtime&,Environment&,const List& a)->Value { arity(a,2); validate_collection_data(a[1]); const auto& previous=get<C>(a[0],kind); capacity(previous.size()+1); auto c=previous; c.push_back(a[1]); return boxed(kind,std::move(c)); });
}
template<class C> void pop_back(const Binder& bind,const std::string& kind,const std::string& name) {
    bind(kind+"-"+name,[kind](Runtime&,Environment&,const List& a)->Value { arity(a,1); const auto& previous=get<C>(a[0],kind); nonempty(previous.size()); auto c=previous; c.pop_back(); return boxed(kind,std::move(c)); });
}
template<class C> void push_front(const Binder& bind,const std::string& kind,const std::string& name) {
    bind(kind+"-"+name,[kind](Runtime&,Environment&,const List& a)->Value { arity(a,2); validate_collection_data(a[1]); const auto& previous=get<C>(a[0],kind); capacity(previous.size()+1); auto c=previous; c.push_front(a[1]); return boxed(kind,std::move(c)); });
}
template<class C> void pop_front(const Binder& bind,const std::string& kind,const std::string& name) {
    bind(kind+"-"+name,[kind](Runtime&,Environment&,const List& a)->Value { arity(a,1); const auto& previous=get<C>(a[0],kind); nonempty(previous.size()); auto c=previous; c.pop_front(); return boxed(kind,std::move(c)); });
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
void sets(const Binder& bind) {
    const std::string kind="set";
    common(bind,kind,kind);
    bind("make-set",[](Runtime&,Environment&,const List& a)->Value { return boxed("set",make_set(a)); });
    bind("list->set",[](Runtime&,Environment&,const List& a)->Value { arity(a,1); return boxed("set",make_set(list(a[0]))); });
    bind("set->list",[](Runtime&,Environment&,const List& a)->Value { arity(a,1); List values; for(const auto& [key,v]:get<Set>(a[0],"set")) values.push_back(v); return values; });
    bind("set-contains?",[](Runtime&,Environment&,const List& a)->Value { arity(a,2); return get<Set>(a[0],"set").contains(key_code(a[1])); });
    bind("set-add",[](Runtime&,Environment&,const List& a)->Value { arity(a,2); auto key=key_code(a[1]); const auto& previous=get<Set>(a[0],"set"); if(!previous.contains(key)) capacity(previous.size()+1); auto s=previous; s.emplace(std::move(key),a[1]); return boxed("set",std::move(s)); });
    bind("set-remove",[](Runtime&,Environment&,const List& a)->Value { arity(a,2); auto s=get<Set>(a[0],"set"); s.erase(key_code(a[1])); return boxed("set",std::move(s)); });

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
void trees(const Binder& bind){
    const std::string prefix="sorted-dictionary";
    common(bind,prefix,"sorted-dictionary");
    bind(prefix,[](Runtime&,Environment&,const List& a)->Value{if(a.size()%2)throw Error("sorted-dictionary requires alternating keys and values");capacity(a.size()/2);Tree t;for(std::size_t i=0;i<a.size();i+=2){key_code(a[i]);if(find(t,a[i]))throw Error("duplicate sorted-dictionary key");t=added(t,a[i],a[i+1]);}return tree_value(t);});
    bind(prefix+"-from-pairs",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);Tree t;for(const auto& e:list(a[0])){if(!std::holds_alternative<Pair>(e.data))throw Error("expected cons pair");auto k=car(e);key_code(k);if(find(t,k))throw Error("duplicate sorted-dictionary key");t=added(t,k,cdr(e));}return tree_value(t);});
    bind(prefix+"-get",[](Runtime&,Environment&,const List& a)->Value{if(a.size()!=2&&a.size()!=3)throw Error("expected tree, key and optional default");key_code(a[1]);auto p=find(tree(a[0]),a[1]);return p?p->value:a.size()==3?a[2]:Value(Nil{});});
    bind(prefix+"-contains?",[](Runtime&,Environment&,const List& a)->Value{arity(a,2);key_code(a[1]);return find(tree(a[0]),a[1])!=nullptr;});
    bind(prefix+"-set",[](Runtime&,Environment&,const List& a)->Value{arity(a,3);return tree_value(added(tree(a[0]),a[1],a[2]));});
    bind(prefix+"-remove",[](Runtime&,Environment&,const List& a)->Value{arity(a,2);return tree_value(removed(tree(a[0]),a[1]));});
    bind(prefix+"-items",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);List result;traverse(tree(a[0]),result,"items");return result;});
    bind(prefix+"-min",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);auto t=tree(a[0]);nonempty(tree_size(t));auto& n=minimum(t);return cons(n.key,n.value);});
    bind(prefix+"-max",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);auto t=tree(a[0]);nonempty(tree_size(t));while(t->right)t=t->right;return cons(t->key,t->value);});
    bind(prefix+"-valid?",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);auto& t=tree(a[0]);return !red(t)&&verify(t,nullptr,nullptr)>0;});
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
    bind("semaphore",[](Runtime&,Environment&,const List& a)->Value {
        arity(a,1);auto n=integer(a[0]);if(n<1||n>count(limit))throw Error("invalid semaphore capacity");
        return AdvancedCollectionRef(std::make_shared<SyncCounter>("semaphore",n,n));
    });
    bind("semaphore-acquire!",[](Runtime&,Environment&,const List& a)->Value {
        arity(a,2);const auto& s=sync_counter(a[0],"semaphore");auto timeout=sync_timeout(a[1]);
        std::unique_lock lock(s.mutex);if(!s.changed.wait_for(lock,timeout,[&]{return s.value>0;}))return false;
        --s.value;return true;
    });
    bind("semaphore-release!",[](Runtime&,Environment&,const List& a)->Value {
        arity(a,1);const auto& s=sync_counter(a[0],"semaphore");
        {std::lock_guard lock(s.mutex);if(s.value>=s.maximum)throw Error("semaphore release exceeds capacity");++s.value;}
        s.changed.notify_one();return Unit{};
    });
    bind("checkpoint",[](Runtime&,Environment&,const List& a)->Value {
        arity(a,1);auto n=integer(a[0]);if(n<0||n>count(limit))throw Error("invalid checkpoint count");
        return AdvancedCollectionRef(std::make_shared<SyncCounter>("checkpoint",n,n));
    });
    bind("checkpoint-arrive!",[](Runtime&,Environment&,const List& a)->Value {
        arity(a,1);const auto& c=sync_counter(a[0],"checkpoint");bool done;
        {std::lock_guard lock(c.mutex);if(c.value==0)throw Error("checkpoint already complete");done=--c.value==0;}
        if(done)c.changed.notify_all();return done;
    });
    bind("checkpoint-await",[](Runtime&,Environment&,const List& a)->Value {
        arity(a,2);const auto& c=sync_counter(a[0],"checkpoint");auto timeout=sync_timeout(a[1]);
        std::unique_lock lock(c.mutex);return c.changed.wait_for(lock,timeout,[&]{return c.value==0;});
    });
}
void array_lists(const Binder& bind) {
    common(bind,"array-list","array-list");
    bind("array-list",[](Runtime&,Environment&,const List& a)->Value {
        capacity(a.size()); for(const auto& v:a)validate_collection_data(v);
        return AdvancedCollectionRef(std::make_shared<ArrayList>(a));
    });
    bind("list->array-list",[](Runtime&,Environment&,const List& a)->Value {
        arity(a,1);auto values=list(a[0]);capacity(values.size());for(const auto& v:values)validate_collection_data(v);
        return AdvancedCollectionRef(std::make_shared<ArrayList>(std::move(values)));
    });
    bind("array-list->list",[](Runtime&,Environment&,const List& a)->Value {
        arity(a,1);const auto& items=array_list(a[0]);std::lock_guard lock(items.mutex);return items.values;
    });
    bind("array-list-ref",[](Runtime&,Environment&,const List& a)->Value {
        arity(a,2);const auto& items=array_list(a[0]);std::lock_guard lock(items.mutex);return items.values[index(a[1],items.values.size(),false)];
    });
    bind("array-list-set!",[](Runtime&,Environment&,const List& a)->Value {
        arity(a,3);validate_collection_data(a[2]);const auto& items=array_list(a[0]);std::lock_guard lock(items.mutex);items.values[index(a[1],items.values.size(),false)]=a[2];return Unit{};
    });
    bind("array-list-add!",[](Runtime&,Environment&,const List& a)->Value {
        arity(a,2);validate_collection_data(a[1]);const auto& items=array_list(a[0]);std::lock_guard lock(items.mutex);capacity(items.values.size()+1);items.values.push_back(a[1]);return Unit{};
    });
    bind("array-list-pop!",[](Runtime&,Environment&,const List& a)->Value {
        arity(a,1);const auto& items=array_list(a[0]);std::lock_guard lock(items.mutex);nonempty(items.values.size());Value result=items.values.back();items.values.pop_back();return result;
    });
    bind("array-list-reserve!",[](Runtime&,Environment&,const List& a)->Value {
        arity(a,2);auto requested=integer(a[1]);if(requested<0||static_cast<std::uint64_t>(requested)>limit)throw Error("invalid array-list capacity");
        const auto& items=array_list(a[0]);std::lock_guard lock(items.mutex);items.values.reserve(static_cast<std::size_t>(requested));return Unit{};
    });
}
void sorted_sets(const Binder& bind){
    const std::string kind="sorted-set";
    common(bind,kind,kind);
    bind("sorted-set",[kind](Runtime&,Environment&,const List& a)->Value{capacity(a.size());Tree t;for(const auto& v:a)t=added(t,v,Nil{});return tree_value(t,kind);});
    bind("list->sorted-set",[kind](Runtime&,Environment&,const List& a)->Value{arity(a,1);Tree t;for(const auto& v:list(a[0]))t=added(t,v,Nil{});return tree_value(t,kind);});
    bind("sorted-set->list",[kind](Runtime&,Environment&,const List& a)->Value{arity(a,1);List result;traverse(tree(a[0],kind),result,"keys");return result;});
    bind("sorted-set-contains?",[kind](Runtime&,Environment&,const List& a)->Value{arity(a,2);key_code(a[1]);return find(tree(a[0],kind),a[1])!=nullptr;});
    bind("sorted-set-add",[kind](Runtime&,Environment&,const List& a)->Value{arity(a,2);return tree_value(added(tree(a[0],kind),a[1],Nil{}),kind);});
    bind("sorted-set-remove",[kind](Runtime&,Environment&,const List& a)->Value{arity(a,2);return tree_value(removed(tree(a[0],kind),a[1]),kind);});
    bind("sorted-set-min",[kind](Runtime&,Environment&,const List& a)->Value{arity(a,1);auto t=tree(a[0],kind);nonempty(tree_size(t));return minimum(t).key;});
    bind("sorted-set-max",[kind](Runtime&,Environment&,const List& a)->Value{arity(a,1);auto t=tree(a[0],kind);nonempty(tree_size(t));while(t->right)t=t->right;return t->key;});
    bind("sorted-set-valid?",[kind](Runtime&,Environment&,const List& a)->Value{arity(a,1);auto& t=tree(a[0],kind);return !red(t)&&verify(t,nullptr,nullptr)>0;});
}
struct HeapEntry{std::int64_t priority;std::uint64_t order;Value value;};
struct Heap{std::vector<HeapEntry> entries;std::uint64_t next=0;std::size_t size()const{return entries.size();}};
bool later(const HeapEntry& a,const HeapEntry& b){return a.priority>b.priority||(a.priority==b.priority&&a.order>b.order);}
void heap_insert(Heap& h,const Value& priority,const Value& value){validate_collection_data(value);capacity(h.size()+1);if(h.next==UINT64_MAX)throw Error("priority-queue insertion counter exhausted");h.entries.push_back({integer(priority),h.next++,value});}
Value heap_pair(const HeapEntry& e){return cons(Value(e.priority),e.value);}
void heaps(const Binder& bind){
    common(bind,"priority-queue","priority-queue");
    bind("priority-queue",[](Runtime&,Environment&,const List& a)->Value{if(a.size()%2)throw Error("priority-queue requires alternating priorities and values");Heap h;for(std::size_t i=0;i<a.size();i+=2)heap_insert(h,a[i],a[i+1]);std::make_heap(h.entries.begin(),h.entries.end(),later);return boxed("priority-queue",std::move(h));});
    bind("priority-queue-push",[](Runtime&,Environment&,const List& a)->Value{arity(a,3);auto h=get<Heap>(a[0],"priority-queue");heap_insert(h,a[1],a[2]);std::push_heap(h.entries.begin(),h.entries.end(),later);return boxed("priority-queue",std::move(h));});
    bind("priority-queue-peek",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);const auto& h=get<Heap>(a[0],"priority-queue");nonempty(h.size());return heap_pair(h.entries.front());});
    bind("priority-queue-pop",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);auto h=get<Heap>(a[0],"priority-queue");nonempty(h.size());std::pop_heap(h.entries.begin(),h.entries.end(),later);h.entries.pop_back();return boxed("priority-queue",std::move(h));});
    bind("priority-queue->list",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);auto h=get<Heap>(a[0],"priority-queue");std::sort(h.entries.begin(),h.entries.end(),[](const auto& x,const auto& y){return later(y,x);});List result;for(const auto& e:h.entries)result.push_back(heap_pair(e));return result;});
}
}
void install_advanced_collections(const Binder& bind){
    synchronization(bind);
    array_lists(bind);
    sequence_api<List>(bind,"vector",true,false,true);
    bind("make-vector",[](Runtime&,Environment&,const List& a)->Value{if(a.size()!=1&&a.size()!=2)throw Error("make-vector requires size and optional fill");auto n=integer(a[0]);if(n<0||n>count(limit))throw Error("invalid vector size");auto fill=a.size()==2?a[1]:Value(Nil{});validate_collection_data(fill);return boxed("vector",List(static_cast<std::size_t>(n),fill));});
    sequence_api<List>(bind,"tuple",false,false,true);
    sequence_api<List>(bind,"array",true,false,true);
    push_back<List>(bind,"array","append");pop_back<List>(bind,"array","pop");
    bind("array-insert",[](Runtime&,Environment&,const List& a)->Value{arity(a,3);validate_collection_data(a[2]);const auto& previous=get<List>(a[0],"array");capacity(previous.size()+1);auto c=previous;auto i=integer(a[1]);auto at=i==count(c.size())?c.size():index(a[1],c.size(),false);c.insert(std::next(c.begin(),at),a[2]);return boxed("array",std::move(c));});
    bind("array-remove",[](Runtime&,Environment&,const List& a)->Value{arity(a,2);auto c=get<List>(a[0],"array");c.erase(std::next(c.begin(),index(a[1],c.size(),false)));return boxed("array",std::move(c));});
    sequence_api<std::deque<Value>>(bind,"deque",true,false,true);
    ends<std::deque<Value>>(bind,"deque","front","back");push_back<std::deque<Value>>(bind,"deque","append");push_front<std::deque<Value>>(bind,"deque","appendleft");pop_back<std::deque<Value>>(bind,"deque","pop");pop_front<std::deque<Value>>(bind,"deque","popleft");
    bind("deque-rotate",[](Runtime&,Environment&,const List& a)->Value{arity(a,2);auto c=get<std::deque<Value>>(a[0],"deque");auto i=integer(a[1]);if(!c.empty()){auto at=index(Value(i),c.size(),true);std::rotate(c.begin(),std::next(c.begin(),c.size()-at),c.end());}return boxed("deque",std::move(c));});
    sequence_api<std::deque<Value>>(bind,"queue",false,false,false);ends<std::deque<Value>>(bind,"queue","peek","");push_back<std::deque<Value>>(bind,"queue","enqueue");pop_front<std::deque<Value>>(bind,"queue","dequeue");
    sequence_api<List>(bind,"stack",false,false,false);ends<List>(bind,"stack","","peek");push_back<List>(bind,"stack","push");pop_back<List>(bind,"stack","pop");
    linked<std::list<Value>>(bind,"doubly-linked-list",false);linked<std::list<Value>>(bind,"circular-list",true);
    bind("circular-list-rotate",[](Runtime&,Environment&,const List& a)->Value{arity(a,2);auto c=get<std::list<Value>>(a[0],"circular-list");auto i=integer(a[1]);if(!c.empty()){auto at=index(Value(i),c.size(),true);c.splice(c.end(),c,c.begin(),std::next(c.begin(),at));}return boxed("circular-list",std::move(c));});
    sets(bind);trees(bind);sorted_sets(bind);heaps(bind);
}
}
