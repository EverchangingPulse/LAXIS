// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-debug-tail STUDIO_SOURCE EMPTY_WORKSPACE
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
    (def debug-breaks nil)
    (def debug-forms nil)
    (def debug-index 0)
    (def debug-active false)
    (def debug-log "")
    (def debug-timings nil)
    (def debug-paused false)
    )LAXIS"s;
    for (const auto* name:{"member?","debug-start","debug-step","debug-continue"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((data edited))
        (set buffer data)
        (if (eq? event "start")
          (do (set debug-breaks (if (eq? argument "break") (list 2) nil)) (debug-start))
          (debug-continue (eq? event "resume")))
        (list debug-index debug-active debug-paused (length debug-timings))))
    )LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto compare=[&](const std::string& event,const std::string& mode,const std::string& program,
                            std::int64_t index,bool active,bool paused) {
        const auto old=original.dispatch(event,mode,program);
        const auto now=native.dispatch(event,mode,program);
        const Value expected=List{index,active,paused,index};
        if (old!=now || now!=expected)
            throw Error("debug Continue differs: "+repr(old)+" vs "+repr(now)+", expected "+repr(expected));
    };
    compare("start","break","1 2 3",0,true,false);
    compare("continue","","",1,true,true);
    compare("continue","","",1,true,true);
    compare("resume","","",3,false,false);
    compare("start","","1 (error \"stop here\") 3",0,true,false);
    compare("continue","","",2,false,false);
    std::string many;
    for (unsigned i=0;i<2048;++i) many+="1 ";
    compare("start","",many,0,true,false);
    compare("continue","","",2048,false,false);
    std::cout << "PASS: native debugger Continue preserves breakpoints, resume, errors and 2048 tail iterations\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
