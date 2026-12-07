#include "lisp.hpp"
#include "native-pair-bindings.hpp"
#include <chrono>
namespace lisp {
void Runtime::install_device(const std::function<std::shared_ptr<Function>(const std::string&,Function::Native)>& bind){
    auto check=[](Runtime& rt){if(rt.isolated_||rt.module_syntax_phase_||!rt.transformer_contexts_.empty())throw Error("device access unavailable during isolated or compile-time execution");};
    bind("device-capabilities",native_pair::CheckedHostPrimitive{"device-capabilities",[check](Runtime& rt,Environment& env,const List& a)->Value{
        if(!a.empty())throw Error("device-capabilities requires no arguments");
        check(rt);
        List capabilities{Value(List{std::string("time"),std::string("available"),std::string("Unix epoch milliseconds")})};
        if(rt.device_provider_){auto platform=list(rt.device_provider_(rt,env,List{std::string("capabilities")}));capabilities.insert(capabilities.end(),platform.begin(),platform.end());}
        return capabilities;
    }});
    bind("device-call",native_pair::CheckedHostPrimitive{"device-call",[check](Runtime& rt,Environment& env,const List& a)->Value{
        check(rt);
        if(a.empty()||!std::holds_alternative<Text>(a[0].data))throw Error("device-call requires an operation name (text)");
        auto op=*std::get<Text>(a[0].data).storage;
        if(op=="time"){
            if(a.size()!=1)throw Error("time requires no arguments");
            return static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
        }
        if(op=="capabilities")throw Error("use device-capabilities for discovery");
        if(!rt.device_provider_)throw Error("device operation unavailable on this host: "+op);
        return rt.device_provider_(rt,env,a);
    }});
}
}
