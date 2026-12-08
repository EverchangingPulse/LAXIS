// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-debug STUDIO_SOURCE EMPTY_WORKSPACE
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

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
    (def debug-forms nil)
    (def debug-index 0)
    (def debug-active false)
    (def debug-log "")
    (def debug-timings nil)
    (def debug-paused false)
    )LAXIS"s;
    for (const auto* name:{"debug-start","debug-step"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((data edited))
        (set buffer data)
        (if (eq? event "start") (debug-start) (debug-step))
        (list panel debug-index debug-active debug-log (length debug-timings))))
    )LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    struct Case { const char *event,*source,*log; std::int64_t index; bool active; };
    for (const auto& test:{
            Case{"start","(def debug-value 40) (+ debug-value 2) (error \"expected debug failure\")","New isolated debug session",0,true},
            Case{"step","","debug-value",1,true},
            Case{"step","","42",2,true},
            Case{"step","","expected debug failure",3,false},
            Case{"step","","expected debug failure",3,false},
            Case{"start","","New isolated debug session",0,false},
            Case{"start","(","unclosed list",0,false}}) {
        const auto old=original.dispatch(test.event,"",test.source);
        const auto now=native.dispatch(test.event,"",test.source);
        const auto fields=list(now);
        if (old!=now || fields.size()!=5 || fields[0]!=Value("Debug"s) ||
            fields[1]!=Value(test.index) || fields[2]!=Value(test.active) || fields[4]!=Value(test.index) ||
            repr(fields[3]).find(test.log)==std::string::npos)
            throw Error("debug result differs: "+repr(old)+" vs "+repr(now)+", expected "+test.log);
    }
    std::cout << "PASS: exact native Studio debugger preserves isolated start, stepping, error and empty source handling\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
