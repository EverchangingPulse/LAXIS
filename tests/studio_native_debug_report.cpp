// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-debug-report STUDIO_SOURCE EMPTY_WORKSPACE
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <regex>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass studio.lxs and a new disposable workspace directory");
    std::ifstream input(argv[1]);
    if (!input) throw Error("cannot read original Studio");
    const auto studio=std::string(std::istreambuf_iterator<char>{input},{});
    auto source=R"LAXIS(
    (def buffer "")
    (def panel "Console")
    (def debug-watches nil)
    (def debug-breaks nil)
    (def debug-forms nil)
    (def debug-index 0)
    (def debug-active false)
    (def debug-log "")
    (def debug-timings nil)
    (def debug-paused false)
    )LAXIS"s;
    for (const auto* name:{"member?","debug-start","debug-step","debug-break","debug-watch","debug-report","profile-report"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((data edited))
        (set buffer data)
        (if (eq? event "start") (debug-start)
          (if (eq? event "step") (debug-step)
            (if (eq? event "break") (debug-break argument)
              (if (eq? event "watch") (debug-watch argument) unit))))
        (list (debug-report) (profile-report) debug-breaks debug-watches)))
    )LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto compare=[&](const std::string& event,const std::string& arg,const std::string& program,
                            const std::string& expected) {
        const auto old=original.dispatch(event,arg,program);
        const auto now=native.dispatch(event,arg,program);
        const auto normalize=[](const Value& value) {
            return std::regex_replace(repr(value),std::regex("[0-9]+ us"),"<elapsed>");
        };
        const auto normalized=normalize(now);
        if (normalize(old)!=normalized || normalized.find(expected)==std::string::npos)
            throw Error("debug reports differ: "+repr(old)+" vs "+repr(now)+", expected "+expected);
    };
    compare("start","","(def answer 42) answer","Elapsed evaluation time");
    compare("step","","","#1");
    compare("watch","answer","","answer = 42");
    compare("watch","missing","","unbound");
    compare("break","0","","Invalid breakpoint");
    compare("break","2","","Breakpoints: (2)");
    compare("break","2","","Breakpoints: ()");
    std::cout << "PASS: native debug breakpoints, watch queries and normalized reports match the interpreter\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
