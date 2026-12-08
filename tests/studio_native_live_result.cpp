// Isolated parity for original Studio live-source guards and failure result.
#include "native-pair-trace.hpp"
#include "port-files.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    if (argc!=4) throw Error("pass original result, failure and revision predicate");
    const auto read=[](const char* path) {
        std::ifstream input(path);
        if (!input) throw Error(std::string("cannot read original source ")+path);
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto source=R"LAXIS(
    (def build-action '(fixture-pending))
    (def status "")
    (defn view ()
      (if (null? build-action) unit unit)
      (list status build-action))
    )LAXIS"s+read(argv[1])+"\n"+read(argv[2])+"\n"+read(argv[3]);
    const auto no_deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    std::istringstream input, source_reader(source);
    std::ostringstream output;
    Runtime original(input,output), compiled(input,output);
    auto& native=NativePairTraceAccess::top_level(compiled);
    Reader reader(source_reader,"ide/studio.lxs");
    while (auto form=reader.next()) original.eval(*form);
    const auto image=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    laxis::aot::load_file(compiled,"<entry>",{source,"ide/studio.lxs"},no_deps,image);
    const auto call=[&](const std::string& name,const Value& argument) {
        const auto fn=std::get<std::shared_ptr<Function>>(native.get(name).data);
        if (!fn || !fn->native) throw Error(name+" did not enter the native backend");
        const auto expected=original.eval(List{Symbol{name},argument});
        const auto actual=fn->native(compiled,native,{argument});
        if (expected!=actual) throw Error(name+" differs from the original");
        return actual;
    };
    const auto fail="FAIL fixture retained the current view"s;
    if (call("ide-live-failure",fail)!=Value(List{fail,Nil{},fail}))
        throw Error("failure result lost its view, status, or final detail");
    const auto chat="(def ide-chat-controls-revision 3)"s;
    const auto git="(def ide-git-panel-revision 13)"s;
    const auto recovery="(def ide-recovery-revision 11)"s;
    for (const auto& source:{""s,chat,chat+git,git+recovery}) {
        if (call("ide-live-chat-current?",source)!=Value(false))
            throw Error("incomplete revision markers were accepted");
    }
    if (call("ide-live-chat-current?",chat+"\n"+git+"\n"+recovery)!=Value(true))
        throw Error("complete revision markers were rejected");
    std::cout << "PASS: native original live-source guard and failure model match the legacy reference\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
