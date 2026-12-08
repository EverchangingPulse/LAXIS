// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-file-group STUDIO_SOURCE UI_LIBRARY EMPTY_WORKSPACE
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
    (def active "src/main.lxs")
    (def project "")
    (def project-prefix "")
    (def build-action nil)
    )LAXIS"s;
    for (const auto* name:{"project-files","project-path","file-button","file-group"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((prefix argument))
        (set active edited)
        (file-group event prefix)))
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
        std::ofstream(workspace/"src/main.lxs")<<"1";
        std::ofstream(workspace/"tests/example.lxs")<<"2";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    struct Case { const char *title,*prefix,*active,*present,*absent; };
    for (const auto& test:{
            Case{"Sources","src/","src/main.lxs","selected","tests/example.lxs"},
            Case{"Tests","tests/","src/main.lxs","tests/example.lxs","src/main.lxs"},
            Case{"Missing","missing/","src/main.lxs","()","Missing"}}) {
        const auto old=original.dispatch(test.title,test.prefix,test.active);
        const auto now=native.dispatch(test.title,test.prefix,test.active);
        const auto text=repr(now);
        if (old!=now || text.find(test.present)==std::string::npos || text.find(test.absent)!=std::string::npos)
            throw Error("file group differs: "+repr(old)+" vs "+text);
    }
    std::cout << "PASS: native file grouping preserves prefix filtering, headings, selection and empty results\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
