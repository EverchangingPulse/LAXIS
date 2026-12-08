#include "port-files.hpp"
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"

#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
void require(bool condition,const char* message) {
    if (!condition) throw std::runtime_error(message);
}
}

int main() try {
    using namespace lisp;
    const HostLoadSource source{"(defn bridge-run (f x) unit (funcall f x))\n","service.lxs"};
    const auto no_deps=[](const std::string&) -> HostLoadSource {
        throw Error("unexpected service dependency");
    };
    const auto image=laxis::aot::compile_file("<entry>",source,no_deps);

    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    unsigned calls=0;
    runtime.bind_host("platform-call",native_pair::CheckedHostPrimitive{"platform-call",
        [&](Runtime&,Environment&,const List& args)->Value {
            require(args.size()==1 && args[0]==Value(std::int64_t(42)),"gateway input changed");
            ++calls;
            return args[0];
        }});
    (void)laxis::aot::load_file(runtime,"<entry>",source,no_deps,image);
    auto& root=NativePairTraceAccess::top_level(runtime);
    const auto definition=std::get<std::shared_ptr<Function>>(root.get("bridge-run").data);
    require(is_verified_pair_callable(*definition,root),"service did not activate natively");
    const auto gateway=root.get("platform-call");
    const auto call=read_one("(bridge-run platform-call 42)");
    const auto native_call=[&](const Value& function) {
        return NativePairTraceAccess::invoke_native_multicall(runtime,root,{&call,1},*definition,
            {function,Value(std::int64_t(42))});
    };
    require(native_call(gateway)==Value(std::int64_t(42)) && calls==1,"native service missed the host gateway");

    runtime.bind_host("platform-call",[&](Runtime&,Environment&,const List&)->Value {
        ++calls;
        return Nil{};
    });
    for (const auto& candidate:{gateway,root.get("platform-call")}) {
        bool denied=false;
        try { (void)native_call(candidate); }
        catch (const std::exception& e) {
            denied=std::string_view(e.what()).find("verified native callable")!=std::string_view::npos;
        }
        require(denied && calls==1,"a replaced or noncanonical gateway ran");
    }
    std::cout << "PASS: native service calls the canonical gateway and rejects rebinding\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
