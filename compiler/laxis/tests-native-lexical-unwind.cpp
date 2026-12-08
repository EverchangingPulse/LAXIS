#include "artifact.hpp"
#include "laxis-port-compiler.hpp"
#include "module-set.hpp"
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"

#include <algorithm>
#include <array>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
void require(bool ok,const char* message) {
    if (!ok) throw lisp::Error(message);
}
constexpr auto fixture=R"LAXIS((defn lexical-unwind-probe (service)
    (let ((callback (fn (x) (+ x 2))))
        (let ((local (callback 40)))
            (unwind-protect (service "body" local)
                (service "cleanup" local))))))LAXIS";
constexpr auto invoke=R"LAXIS((try (lexical-unwind-probe platform-call)
    (catch error c (list (condition-type c) (ex-message c) (ex-cause c)))))LAXIS";
}

int main() try {
    using namespace lisp;
    using namespace laxis::native;
    std::istringstream compiler_input;
    std::ostringstream compiler_output;
    Runtime compiler(compiler_input,compiler_output);
    std::vector<std::string_view> units;
    for (const auto& unit:laxis_port_compiled_units) units.push_back(unit.bytes);
    laxis::aot::install_native_bootstrap(compiler,units);
    auto& env=NativePairTraceAccess::top_level(compiler);
    const auto call=[&](const std::string& name,const List& args) {
        const auto fn=std::get<std::shared_ptr<Function>>(env.get(name).data);
        require(is_verified_pair_callable(*fn,env),"emitter call was not a prepared native member");
        const auto site=read_one("("+name+")");
        return NativePairTraceAccess::invoke_native_multicall(compiler,env,{&site,1},*fn,args);
    };
    const auto source=list(read_one(fixture));
    const auto native=call("arm64-scoped-unwind-program",{Value(List{source.at(3)}),source.at(2),Nil{}});
    const auto bytes=call("arm64-artifact",{Value(std::string(fixture)),native,Value(true)});
    std::string encoded;
    for (const auto& byte:list(bytes)) encoded.push_back(static_cast<char>(integer(byte)));
    const auto reference=make_pair_artifact(fixture);
    require(encoded.size()==reference.size() &&
        std::equal(reference.begin(),reference.end(),reinterpret_cast<const unsigned char*>(encoded.data())),
        "lexical unwind artifact disagrees with the independent verifier");
    const auto proof=verify_pair_artifact(reference);
    require(proof.program.outlined_offsets.size()==1 && proof.program.shared_finally.has_value(),
        "expected the earlier owned callback and one shared cleanup region");
    const auto finalized=*proof.program.shared_finally;
    require(proof.program.outlined_offsets.front()<finalized.body_offset &&
        finalized.body_offset<finalized.cleanup_offset && finalized.cleanup_offset<proof.program.words.size() &&
        finalized.second_body_offset==0 && finalized.second_cleanup_offset==0,
        "callback/body/cleanup offsets were not in verified order");

    const auto rejects=[&](const char* body,std::string_view expected) {
        try {
            (void)call("arm64-scoped-unwind-program",{read_one(body),read_one("(service)"),Nil{}});
        } catch (const std::exception& failure) {
            require(std::string_view(failure.what()).find(expected)!=std::string_view::npos,
                    "unwind rejected for an unexpected reason");
            return;
        }
        throw Error("unwind emitter accepted unsupported protected nesting");
    };
    rejects("((unwind-protect (unwind-protect 1 unit) unit))","Unsupported native scoped operator: unwind-protect");
    rejects("((unwind-protect 1 unit) (unwind-protect 2 unit))","Expected one lexical unwind region");

    const auto run=[&](bool compiled,bool fail_body,bool fail_cleanup) {
        std::istringstream input;
        std::ostringstream output;
        Runtime rt(input,output);
        std::vector<std::string> events;
        rt.bind_host("platform-call",native_pair::CheckedHostPrimitive{"platform-call",
            [&](Runtime&,Environment&,const List& args)->Value {
                require(args.size()==2 && args[1]==Value(std::int64_t(42)),
                    "lexical binding was not shared with the protected section");
                if (args[0]==Value(std::string("body"))) {
                    events.emplace_back("body");
                    if (fail_body) throw Error("body failure");
                    return args[1];
                }
                require(args[0]==Value(std::string("cleanup")),"unexpected protected operation");
                events.emplace_back("cleanup");
                if (fail_cleanup) throw Error("cleanup failure");
                return std::int64_t(99);
            }});
        if (compiled) {
            (void)load_pair_compiler_artifact(rt,encoded);
            const auto& root=NativePairTraceAccess::top_level(rt);
            const auto fn=std::get<std::shared_ptr<Function>>(root.get("lexical-unwind-probe").data);
            require(is_verified_pair_callable(*fn,root),"cleanup fixture did not activate natively");
        } else (void)rt.eval(read_one(fixture));
        const auto result=rt.eval(read_one(invoke));
        require(events==std::vector<std::string>{"body","cleanup"},"cleanup did not run exactly once after body");
        if (!fail_body && !fail_cleanup) require(result==Value(std::int64_t(42)),"cleanup replaced successful body value");
        else {
            const auto failure=list(result);
            require(failure.size()==3 && failure[1]==Value(std::string(fail_cleanup ? "cleanup failure" : "body failure"))
                && std::holds_alternative<Nil>(failure[2].data),"protected failure precedence or cause changed");
        }
        return result;
    };
    for (const bool body:{false,true}) for (const bool cleanup:{false,true})
        require(run(true,body,cleanup)==run(false,body,cleanup),"native cleanup differs from interpreter");
    std::cout << "PASS: one lexical native unwind region, owned callback before cleanup, and four reference outcomes\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
