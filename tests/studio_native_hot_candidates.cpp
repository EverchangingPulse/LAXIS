#include "native-pair-trace.hpp"
#include "port-files.hpp"
#include <iostream>
#include <sstream>

int main() try {
    using namespace lisp;
    using namespace std::string_literals;
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    auto& env=NativePairTraceAccess::top_level(runtime);
    const auto no_deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const HostLoadSource original{R"LAXIS(
        (defn live-a ((x :i64)) :i64 (+ x 1))
        (defn live-b ((x :i64)) :i64 (+ x 2))
        (defn unchanged ((x :i64)) :i64 (+ x 3))
    )LAXIS","ide/native-hot-fixture.lxs"};
    const auto image=laxis::aot::compile_file("<entry>",original,no_deps);
    laxis::aot::load_file(runtime,"<entry>",original,no_deps,image);
    const auto call=[&](const Value& value,const List& input) {
        const auto fn=resolve_replacement(std::get<std::shared_ptr<Function>>(value.data));
        if (!fn || !fn->native) throw Error("non-native function called");
        return NativePairTraceAccess::invoke_native_terminal(runtime,env,Symbol{fn->debug_name},*fn,input);
    };
    const auto prepare=[&](const std::string& source) {
        return laxis::aot::prepare_live_functions(runtime,{source,original.origin});
    };
    const auto a=env.get("live-a"), b=env.get("live-b"), stable=env.get("unchanged");
    const auto reload=env.get("reload-functions"), rollback=env.get("rollback-functions");
    const auto verify=[&](std::int64_t first,std::int64_t second) {
        const auto x=List{std::int64_t{40}};
        if (call(a,x)!=Value(first) || call(b,x)!=Value(second) || call(stable,x)!=Value(std::int64_t{43}) ||
            env.get("live-a")!=a || env.get("live-b")!=b || env.get("unchanged")!=stable)
            throw Error("unexpected function output or binding identity");
    };
    const auto one="(defn live-a ((x :i64)) :i64 (+ x 10))"s;
    const auto staged=prepare(one);
    verify(41,42);
    const auto receipt=call(reload,{Value(staged)});
    verify(50,42);
    bool rejected=false;
    try { (void)prepare(one+"\n(defn live-b ((x :i64) (y :i64)) :i64 (+ x y))"); }
    catch (const Error& e) { rejected=std::string(e.what()).find("signature")!=std::string::npos; }
    if (!rejected) throw Error("incompatible group candidate was accepted");
    verify(50,42);
    const auto both=prepare(one+"\n(defn live-b ((x :i64)) :i64 (+ x 20))");
    verify(50,42);
    const auto group=call(reload,{Value(both)});
    verify(50,60);
    if (call(rollback,{group})!=Value(true)) throw Error("group rollback failed");
    verify(50,42);
    if (call(rollback,{receipt})!=Value(true)) throw Error("single rollback failed");
    verify(41,42);
    std::cout << "PASS: independently compiled native functions and groups stage without mutation and replace atomically\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
