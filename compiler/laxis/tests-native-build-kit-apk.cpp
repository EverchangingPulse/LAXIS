#include "port-files.hpp"
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace lisp;
namespace {
void require(bool ok,const char* message) {
    if (!ok) throw Error(message);
}
constexpr auto query=R"LAXIS((try (apply kit-apk kit-fixture-input)
    (catch error c (list (condition-type c) (ex-message c) (ex-cause c)))))LAXIS";

struct Inputs {
    std::string port="4242";
    Value credential=std::string("test-token");
    Value project=std::string("project");
    Value profile=std::string("Dev");
    std::string status="OK";
    std::string fail;
    bool fail_close=false;
    bool rebound_predicate=false;
};
}

int main(int argc,char** argv) try {
    require(argc==2,"pass the unchanged lib/build-kit.lxs");
    std::ifstream input(argv[1],std::ios::binary);
    require(bool(input),"cannot open the unchanged Build Kit source");
    const auto text=std::string{std::istreambuf_iterator<char>{input},{}};
    const HostLoadSource source{text,"src/lib/build-kit.lxs"};
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected library load");};
    const auto image=laxis::aot::compile_file("<entry>",source,no_deps);

    const std::vector<std::string> complete{"connect","timeout","send","read-line","read-all","close"};
    const auto run=[&](const Inputs& test,bool native) {
        std::istringstream in;
        std::ostringstream out;
        Runtime rt(in,out);
        std::vector<std::string> events;
        const auto token=Value(Symbol{"in-memory-socket"});
        const auto checked=[&](const char* label,const std::string& operation,
                               const List& expected,const Value& result) {
            rt.bind_host(label,native_pair::CheckedHostPrimitive{label,
                [&,operation,expected,result](Runtime&,Environment&,const List& values)->Value {
                    require(values==expected,"Build Kit changed adapter arguments");
                    events.push_back(operation);
                    if (test.fail==operation || (test.fail_close && operation=="close"))
                        throw Error(operation+" failure");
                    return result;
                }});
        };
        checked("tcp-connect","connect",{std::string("127.0.0.1"),std::int64_t(4242)},token);
        checked("tcp-set-timeout","timeout",{token,std::int64_t(120)},true);
        checked("tcp-send","send",{token,std::string("test-token\nproject\npreview\nsrc/main.lxs\nDev\n")},true);
        checked("tcp-read-line","read-line",{token},test.status);
        checked("tcp-read-all","read-all",{token},std::string("in-memory result"));
        checked("socket-close","close",{token},true);
        require(native_pair::canonical_checked_host(NativePairTraceAccess::top_level(rt),"tcp-connect"),
            "test did not install a checked tcp-connect operation");
        if (native) {
            (void)laxis::aot::load_file(rt,"<entry>",source,no_deps,image);
            const auto& root=NativePairTraceAccess::top_level(rt);
            for (const auto* name:{"kit-apk","kit-safe-field?"}) {
                const auto fn=std::get<std::shared_ptr<Function>>(root.get(name).data);
                require(fn->closure && native_pair::canonical_checked_host(*fn->closure,"tcp-connect"),
                    "verified Build Kit scope lost its checked tcp-connect operation");
                require(is_verified_pair_callable(*fn,root),"Build Kit definition did not activate natively");
            }
        } else {
            auto reader=Reader(text,source.origin);
            while (const auto next=reader.next()) (void)rt.eval(*next);
        }
        auto& root=NativePairTraceAccess::top_level(rt);
        root.define("kit-fixture-input",Value(List{Value(test.port),test.credential,test.project,
            Value(std::string("preview")),Value(std::string("src/main.lxs")),test.profile}));
        if (test.rebound_predicate)
            (void)rt.eval(read_one("(defn kit-safe-field? (value) (error \"unchecked predicate ran\"))"));
        return std::pair{rt.eval(read_one(query)),events};
    };
    const auto both=[&](const Inputs& test,const Value& expected,const std::vector<std::string>& events) {
        const auto original=run(test,false);
        const auto compiled=run(test,true);
        if (original!=compiled || compiled.first!=expected || compiled.second!=events) {
            const auto render=[](const auto& observed) {
                std::string result=repr(observed.first);
                for (const auto& event:observed.second) result+=" "+event;
                return result;
            };
            throw Error("Build Kit divergence: interpreter "+render(original)+", native "+render(compiled)+
                ", expected "+render(std::pair{expected,events}));
        }
    };
    both(Inputs{},read_one("(true \"in-memory result\")"),complete);
    auto test=Inputs{};
    test.status="NO";
    both(test,read_one("(false \"in-memory result\")"),complete);
    for (unsigned field=0;field<3;++field) {
        test=Inputs{};
        test.port="("; // would signal a reader error before connecting
        if (field==0) test.credential=Value(std::string("line\nbreak"));
        if (field==1) test.project=Value(std::string("line\rbreak"));
        if (field==2) test.profile=Nil{};
        both(test,read_one("(false \"FAIL Invalid platform request field\")"),{});
    }
    for (std::size_t step=0;step<complete.size();++step) {
        test=Inputs{};
        test.fail=complete.at(step);
        std::vector<std::string> stop(complete.begin(),complete.begin()+step+1);
        if (step!=0 && step+1!=complete.size()) stop.push_back("close");
        const auto original=run(test,false);
        const auto compiled=run(test,true);
        const auto condition=list(compiled.first);
        require(compiled==original && compiled.second==stop && condition.size()==3 &&
            condition[1]==Value(test.fail+" failure") && std::holds_alternative<Nil>(condition[2].data),
            "Build Kit changed body/acquisition/cleanup failure semantics");
    }
    test=Inputs{};
    test.fail="send";
    test.fail_close=true;
    const auto both_fail=run(test,true);
    const auto condition=list(both_fail.first);
    require(both_fail==run(test,false) && both_fail.second==std::vector<std::string>{"connect","timeout","send","close"}
        && condition.size()==3 && condition[1]==Value(std::string("close failure"))
        && std::holds_alternative<Nil>(condition[2].data),"Build Kit changed dual-failure precedence");
    test=Inputs{};
    test.rebound_predicate=true;
    const auto rejected=run(test,true);
    const auto rejected_message=std::get<Text>(list(rejected.first).at(1).data).storage;
    require(rejected.second.empty() && rejected_message->find("kit-safe-field?")!=std::string::npos
        && rejected_message->find("unchecked predicate ran")==std::string::npos,
        "Build Kit used an unverified predicate or reached an effect");
    std::cout << "PASS: exact native Build Kit with in-memory operations, thirteen cases and no sockets\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
