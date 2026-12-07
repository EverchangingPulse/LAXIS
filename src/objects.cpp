#include "lisp.hpp"
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"
#include <algorithm>
#include "native-activation.hpp"
#include <unordered_set>
#include <limits>
namespace lisp {
namespace {
void arity(const List& a, std::size_t n) { if (a.size() != n) throw Error("incorrect argument count"); }
template<class T> T get(const Value& v, const char* msg) { if (auto p = std::get_if<T>(&v.data)) return *p; throw Error(msg); }
int distance(const ClassRef& actual, const ClassRef& expected) {
    if (!expected) return std::numeric_limits<int>::max();
    int d = 0;
    for (auto cls = actual; cls; cls = cls->parent, ++d) if (cls == expected) return d;
    return -1;
}
ClassRef actual_class(const Value& value) {
    if (auto obj = std::get_if<ObjectRef>(&value.data)) return (*obj)->type;
    return {};
}
}
Value NativePairTraceAccess::prepare_generic(Runtime& rt,std::int64_t n) {
    if (n<0 || n>32) throw Error("invalid generic arity");
    auto fn=std::make_shared<Function>();
    fn->generic=true;
    fn->generic_arity=static_cast<std::size_t>(n);
    rt.functions_.push_back(fn);
    return fn;
}
Value native_pair::GenericEntry::operator()(Runtime& rt,Environment&,const List& args) const {
    arity(args,1);
    return NativePairTraceAccess::prepare_generic(rt,integer(args[0]));
}
Value native_pair::AddMethodEntry::operator()(Runtime& rt,Environment&,const List& a) const {
        arity(a, 3); auto fn = get<std::shared_ptr<Function>>(a[0], "expected generic function");
        if (!fn->generic) throw Error("expected generic function");
        auto types = list(a[1]); arity(types, fn->generic_arity);
        std::vector<ClassRef> classes;
        for (const auto& t : types) classes.push_back(std::holds_alternative<Nil>(t.data) ? ClassRef{} : get<ClassRef>(t, "expected class or nil"));
        auto impl = get<std::shared_ptr<Function>>(a[2], "expected method function");
        if ((impl->native && !is_verified_pair_callable(*impl,NativePairTraceAccess::top_level(rt))) ||
            impl->generic || impl->params.size() != fn->generic_arity) throw Error("method must be a lambda with matching arity");
        for (auto& method : fn->methods) if (method.types == classes) { method.implementation = impl; return fn; }
        fn->methods.push_back({std::move(classes), impl}); return fn;
}
namespace {
template<class Entry>
bool canonical_object_host(const Environment& env,const char* name) {
    const auto binding=env.get(name);
    const auto* function=std::get_if<std::shared_ptr<Function>>(&binding.data);
    return function && *function && (*function)->native.target<Entry>() && !(*function)->replacement;
}
}
bool native_pair::canonical_generic_binding(const Environment& env) {
    return canonical_object_host<GenericEntry>(env,"generic");
}
bool native_pair::canonical_add_method_binding(const Environment& env) {
    return canonical_object_host<AddMethodEntry>(env,"add-method");
}
std::shared_ptr<Function> resolve_replacement(std::shared_ptr<Function> fn) {
    for(unsigned depth=0;fn->replacement;++depth){if(depth>=128)throw Error("function replacement depth exceeded");fn=fn->replacement;}
    return fn;
}
std::shared_ptr<Function> resolve_generic(const std::shared_ptr<Function>& fn, const List& args) {
    arity(args, fn->generic_arity);
    const Function::Method* best = nullptr;
    std::vector<int> best_ranks;
    for (const auto& method : fn->methods) {
        std::vector<int> ranks;
        for (std::size_t i = 0; i < args.size(); ++i) {
            auto rank = distance(actual_class(args[i]), method.types[i]);
            if (rank < 0) break;
            ranks.push_back(rank);
        }
        if (ranks.size() != args.size()) continue;
        if (!best || ranks < best_ranks) { best = &method; best_ranks = std::move(ranks); }
    }
    if (!best) throw Error("no applicable method");
    return best->implementation;
}
std::shared_ptr<Function> Runtime::dispatch_generic(const std::shared_ptr<Function>& fn,const List& args,Environment& env) {
    return NativePairTraceAccess::dispatch_generic_using(*this,fn,args,[&](const Value& callable,const List& arguments) {
        return invoke(callable,arguments,env);
    });
}
std::shared_ptr<Function> NativePairTraceAccess::dispatch_generic_using(Runtime& rt,
        const std::shared_ptr<Function>& fn,const List& args,const CallPolicy& call) {
    arity(args,fn->generic_arity);
    auto found=rt.global_->bindings.find("%dispatch-policies");
    if(found!=rt.global_->bindings.end())for(const auto& row:list(found->second)) {
        auto entry=list(row);if(get<std::shared_ptr<Function>>(entry[0],"expected generic")==fn) {
            List candidates;
            for(const auto& method:fn->methods) {
                List ranks;bool applicable=true;
                for(std::size_t i=0;i<args.size();++i) {
                    auto rank=distance(actual_class(args[i]),method.types[i]);if(rank<0){applicable=false;break;}ranks.emplace_back(std::int64_t(rank));
                }
                if(applicable)candidates.emplace_back(List{method.implementation,ranks});
            }
            auto selected=call(entry[1],List{args,candidates});
            auto result=get<std::shared_ptr<Function>>(selected,"dispatch policy must select an applicable method");
            for(auto& candidate:candidates)if(get<std::shared_ptr<Function>>(car(candidate),"expected method")==result)return result;
            throw Error("dispatch policy selected an inapplicable method");
        }
    }
    return resolve_generic(fn,args);
}
Value native_pair::ObjectClassEntry::operator()(Runtime&,Environment&,const List& a) const {
    arity(a, 3);
    auto name = symbol(a[0]);
    ClassRef parent;
    if (!std::holds_alternative<Nil>(a[1].data)) parent = get<ClassRef>(a[1], "expected parent class or nil");
    auto slots = parent ? parent->slots : std::vector<std::string>{};
    std::unordered_set<std::string> seen(slots.begin(), slots.end());
    for (const auto& v : list(a[2])) {
        auto key = symbol(v);
        if (!seen.insert(key).second) throw Error("duplicate slot: " + key);
        slots.push_back(key);
    }
    return ClassRef(std::make_shared<Class>(Class{name, parent, std::move(slots)}));
}
Value native_pair::ObjectNewEntry::operator()(Runtime& rt,Environment&,const List& a) const {
    if (a.empty()) throw Error("new requires a class");
    auto type = get<ClassRef>(a[0], "expected class");
    if (a.size() != 1 && a.size() != type->slots.size() + 1) throw Error("incorrect slot initializer count");
    if (rt.objects_.size() >= rt.object_limit_) rt.collect();
    auto obj = std::make_shared<Object>(); obj->type = type;
    for (std::size_t i = 0; i < type->slots.size(); ++i) obj->slots.emplace(type->slots[i], a.size() == 1 ? Value{} : a[i+1]);
    rt.objects_.push_back(obj);
    return obj;
}
Value native_pair::ObjectOfEntry::operator()(Runtime&,Environment&,const List& a) const {
    arity(a,1);
    return get<ObjectRef>(a[0],"expected object")->type;
}
Value native_pair::ObjectInstanceEntry::operator()(Runtime&,Environment&,const List& a) const {
    arity(a,2);
    return distance(actual_class(a[0]),get<ClassRef>(a[1],"expected class"))>=0;
}
struct native_pair::ObjectSlotPolicy {
    static Value resolve(Runtime& rt,ClassRef cls,std::size_t index) {
        auto found=rt.global_->bindings.find("%slot-policies");if(found==rt.global_->bindings.end())return Nil{};
        auto entries=list(found->second);
        for(auto type=cls;type;type=type->parent)for(const auto& entry:entries) {
            auto xs=list(entry);if(get<ClassRef>(xs[0],"expected class")==type && !std::holds_alternative<Nil>(xs[index].data))return xs[index];
        }
        return Nil{};
    }
};
Value native_pair::ObjectRawSlotReadEntry::operator()(Runtime&, Environment&, const List& a) const {
    arity(a, 2); auto obj = get<ObjectRef>(a[0], "expected object"); auto key = symbol(a[1]);
    auto it = obj->slots.find(key); if (it == obj->slots.end()) throw Error("unknown slot: " + key); return it->second;
}
Value native_pair::ObjectRawSlotWriteEntry::operator()(Runtime&, Environment&, const List& a) const {
    arity(a, 3); auto obj = get<ObjectRef>(a[0], "expected object"); auto key = symbol(a[1]);
    auto it = obj->slots.find(key); if (it == obj->slots.end()) throw Error("unknown slot: " + key); return it->second = a[2];
}
Value native_pair::ObjectSlotReadEntry::operator()(Runtime& rt, Environment& env, const List& a) const {
    return NativePairTraceAccess::read_slot_using(rt,a,[&](const Value& callable,const List& arguments) {
        return rt.invoke(callable,arguments,env);
    });
}
Value NativePairTraceAccess::read_slot_using(Runtime& rt,const List& a,const CallPolicy& call) {
    using namespace native_pair;
    arity(a,2);auto obj=get<ObjectRef>(a[0],"expected object");auto key=symbol(a[1]);
    Value raw;
    {
        auto it=obj->slots.find(key);if(it==obj->slots.end())throw Error("unknown slot: "+key);
        raw=it->second;
    }
    auto hook=ObjectSlotPolicy::resolve(rt,obj->type,1);
    Value exposed=std::holds_alternative<Nil>(hook.data) ? raw : call(hook,List{a[0],a[1],raw});
    auto promise=std::get_if<ObjectRef>(&raw.data);
    auto returned=std::get_if<ObjectRef>(&exposed.data);
    bool unchanged=false;
    if (promise && *promise && (*promise)->type==rt.promise_class_ && returned && *returned==*promise) {
        auto current=obj->slots.find(key);
        if (current!=obj->slots.end()) {
            auto stored=std::get_if<ObjectRef>(&current->second.data);
            unchanged=stored && *stored==*promise;
        }
    }
    return unchanged ? call(rt.promise_force_,List{raw}) : exposed;
}
Value native_pair::ObjectSlotWriteEntry::operator()(Runtime& rt, Environment& env, const List& a) const {
    arity(a,3);auto obj=get<ObjectRef>(a[0],"expected object");auto key=symbol(a[1]);
    auto it=obj->slots.find(key);if(it==obj->slots.end())throw Error("unknown slot: "+key);
    auto hook=ObjectSlotPolicy::resolve(rt,obj->type,2);
    auto value=std::holds_alternative<Nil>(hook.data)?a[2]:rt.invoke(hook,List{a[0],a[1],it->second,a[2]},env);
    return obj->slots.at(key)=value;
}
Value native_pair::native_object_call(Runtime& rt,Environment& env,ObjectCall op,const List& args) {
    switch (op) {
        case ObjectCall::Class: return ObjectClassEntry{}(rt,env,args);
        case ObjectCall::New: return ObjectNewEntry{}(rt,env,args);
        case ObjectCall::ClassPredicate: return ClassPredicateEntry{}(rt,env,args);
        case ObjectCall::ObjectPredicate: return ObjectPredicateEntry{}(rt,env,args);
        case ObjectCall::Info: return ObjectInfoEntry{}(rt,env,args);
        case ObjectCall::Of: return ObjectOfEntry{}(rt,env,args);
        case ObjectCall::Instance: return ObjectInstanceEntry{}(rt,env,args);
        case ObjectCall::Slot: return ObjectSlotReadEntry{}(rt,env,args);
        case ObjectCall::RawSlot: return ObjectRawSlotReadEntry{}(rt,env,args);
        case ObjectCall::SetSlot: return ObjectSlotWriteEntry{}(rt,env,args);
        case ObjectCall::RawSetSlot: return ObjectRawSlotWriteEntry{}(rt,env,args);
        case ObjectCall::Identity:
            arity(args,2);
            return identity_equal(args[0],args[1]);
    }
    throw Error("invalid native object operation");
}
Value native_pair::HeapObjectsEntry::operator()(Runtime& rt,Environment&,const List& args) const {
    arity(args,0);
    return static_cast<std::int64_t>(rt.object_count());
}
void Runtime::install_objects(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind) {
    bind("class",native_pair::ObjectClassEntry{});
    bind("new",native_pair::ObjectNewEntry{});
    bind("class-of",native_pair::ObjectOfEntry{});
    bind("instance?",native_pair::ObjectInstanceEntry{});
    bind("raw-slot",native_pair::ObjectRawSlotReadEntry{});
    bind("raw-set-slot",native_pair::ObjectRawSlotWriteEntry{});
    bind("register-slot-policy",native_pair::CheckedHostPrimitive{"register-slot-policy", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a,3);auto cls=get<ClassRef>(a[0],"expected class");
        for(std::size_t i=1;i<3;++i)if(!std::holds_alternative<Nil>(a[i].data))get<std::shared_ptr<Function>>(a[i],"expected policy function or nil");
        auto& table=rt.global_->bindings["%slot-policies"];
        List entries=std::holds_alternative<Unit>(table.data)?List{}:list(table);
        std::erase_if(entries,[&](const Value& row){return get<ClassRef>(car(row),"expected class")==cls;});
        if(!std::holds_alternative<Nil>(a[1].data)||!std::holds_alternative<Nil>(a[2].data))entries.push_back(a);
        table=entries;return true;
    }});
    bind("slot",native_pair::ObjectSlotReadEntry{});
    bind("set-slot",native_pair::ObjectSlotWriteEntry{});
    bind("heap-objects",native_pair::HeapObjectsEntry{});
    bind("generic",native_pair::GenericEntry{});
    bind("register-dispatch-policy",native_pair::CheckedHostPrimitive{"register-dispatch-policy",[](Runtime& rt,Environment&,const List& a)->Value{
        arity(a,2);auto fn=get<std::shared_ptr<Function>>(a[0],"expected generic");if(!fn->generic)throw Error("expected generic");
        if(!std::holds_alternative<Nil>(a[1].data))get<std::shared_ptr<Function>>(a[1],"expected policy function or nil");
        auto& table=rt.global_->bindings["%dispatch-policies"];
        List entries=std::holds_alternative<Unit>(table.data)?List{}:list(table);
        std::erase_if(entries,[&](const Value& row){return get<std::shared_ptr<Function>>(car(row),"expected generic")==fn;});
        if(!std::holds_alternative<Nil>(a[1].data))entries.push_back(a);
        table=entries;return true;
    }});
    bind("add-method",native_pair::AddMethodEntry{});
}
}
