// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-search STUDIO_SOURCE UI_LIBRARY EMPTY_WORKSPACE
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass studio.lxs, ui.lxs and a new disposable workspace directory");
    const auto read_file=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto studio=read_file(argv[1]);
    const auto library=read_file(argv[2]);
    auto source=R"LAXIS(
    (load "src/lib/ui.lxs")
    (def query "")
    (def project "")
    (def project-prefix "")
    (def build-action nil)
    )LAXIS"s;
    for (const auto* name:{"project-files","search-results"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((needle edited))
        (set query needle)
        (search-results)))
    )LAXIS";
    const auto deps=[&](const std::string& path) -> HostLoadSource {
        if (path!="src/lib/ui.lxs") throw Error("unexpected dependency "+path);
        return {library,path};
    };
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[3]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* variant:{"stock","native"}) {
        const auto workspace=root/variant;
        fs::create_directories(workspace/"src/lib");
        fs::create_directories(workspace/"tests");
        std::ofstream(workspace/"src/lib/ui.lxs")<<library;
        std::ofstream(workspace/"src/main.lxs")<<"(print \"needle\")";
        std::ofstream(workspace/"tests/example.lxs")<<"2";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    struct Case { const char *query,*present,*absent; };
    for (const auto& test:{
            Case{"","Enter text to search","src/main.lxs"},
            Case{"needle","src/main.lxs","tests/example.lxs"},
            Case{"not-in-source","scroll","src/main.lxs"}}) {
        const auto old=original.dispatch("search","",test.query);
        const auto now=native.dispatch("search","",test.query);
        const auto text=repr(now);
        if (old!=now || text.find(test.present)==std::string::npos || text.find(test.absent)!=std::string::npos)
            throw Error("search results differ: "+repr(old)+" vs "+text);
    }
    std::cout << "PASS: native original Studio Search preserves blank queries, matches, and no-match models\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
