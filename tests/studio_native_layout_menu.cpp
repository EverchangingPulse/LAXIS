// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-layout-menu STUDIO_SOURCE UI_LIBRARY EMPTY_WORKSPACE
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
    for (const auto* name:{"choose-action","layout-mode-menu","layout-menu"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((mode event))
        (set build-action nil)
        (if (eq? mode "mode") (layout-mode-menu) (layout-menu))
        build-action))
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
    struct Case { const char *event,*title,*key,*option; };
    for (const auto& test:{
            Case{"mode","Layout mode","layout-mode-choice","Automatic"},
            Case{"layout","IDE layout","file-command","Visual layout designer"}}) {
        const auto old=original.dispatch(test.event,"","");
        const auto now=native.dispatch(test.event,"","");
        const auto text=repr(now);
        if (old!=now || text.find(test.title)==std::string::npos ||
            text.find(test.key)==std::string::npos || text.find(test.option)==std::string::npos)
            throw Error("layout menu differs: "+repr(old)+" vs "+text);
    }
    std::cout << "PASS: native original layout menus preserve chooser text, events and option order\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
