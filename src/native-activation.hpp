#pragma once
#include "lisp.hpp"
namespace lisp {
struct HostLoadSource {
    std::string bytes;
    std::string origin;
};
struct HostLoadEntry {
    Function::Native ordinary;
    std::function<HostLoadSource(const std::string&)> resolve_source;
    Value operator()(Runtime& runtime,Environment& env,const List& args) const {
        return ordinary(runtime,env,args);
    }
};
bool checked_native_module_path(std::string_view name);
#ifdef LAXIS_PORT_AOT
bool is_verified_studio_bootstrap(const Function&,const Environment&);
#endif
bool is_verified_wiki_loader(const Function&,const Environment&);
std::optional<List> checked_native_module_request(const Value&);
List bundle_checked_native_module(List,std::optional<std::string_view> source_override={});
bool checked_native_load_name(std::string_view name);
std::optional<List> checked_native_load_calls(const Value&);
Value load_checked_native_source(Runtime&,const Value&);
inline bool is_sequence_map_leaf_site(const Function& fn,const Value& site) {
    if (fn.debug_name!="parallel-map-part" || fn.params!=std::vector<std::string>{"f","xs","count","workers"} ||
        fn.body.size()!=1) return false;
    static const auto original=read_one("(if (if (< count 128) true (< workers 2)) (map f xs) (let ((half (/ count 2)) (left-workers (/ workers 2))) (let-values (((left right) (parallel (parallel-map-part f (take half xs) half left-workers) (parallel-map-part f (drop half xs) (- count half) (- workers left-workers))))) (append left right))))");
    static const auto map=read_one("(map f xs)");
    return fn.body.front()==original && site==map;
}
inline bool is_sequence_lazy_promise_site(const Function& fn,const Value& site) {
    if (fn.debug_name!="lazy-list" || fn.params!=std::vector<std::string>{"thunk"} || fn.body.size()!=1) return false;
    static const auto original=read_one("(new %lazy-list-class (make-promise thunk))");
    static const auto promise=read_one("(make-promise thunk)");
    return fn.body.front()==original && site==promise;
}
bool is_verified_pair_callable(const Function&,const Environment&) noexcept;
bool is_verified_nullary_pair_leaf_callable(const Function&,const Environment&) noexcept;
bool is_verified_untyped_pair_callable(const Function&,const Environment&,unsigned arity) noexcept;
bool is_verified_untyped_pair_rank_below(const Function&,const Environment&,unsigned arity,unsigned ceiling) noexcept;
bool is_verified_untyped_pair_initializer_callable(const Function&,const Environment&,unsigned arity) noexcept;
bool is_verified_untyped_unary_pair_callable(const Function&,const Environment&) noexcept;
void install_pair_compiler(Runtime& rt);
void require_pair_compiler_context(const Runtime& rt);
Value load_pair_compiler_artifact(Runtime& rt,const std::string& bytes,std::string_view source_name={});
std::string compile_pair_file_source(const Runtime& rt,const std::string& source);
}
