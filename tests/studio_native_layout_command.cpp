// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-layout-command STUDIO_SOURCE UI_LIBRARY EMPTY_WORKSPACE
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
    (def build-action nil)
    (def status "")
    (def layout-path "ide/layout.lxd")
    (def layout-preview true)
    (def layout-mode-override 'auto)
    (def layout-source-origin "ide/layout.lxd")
    (def layout-default-origin "bundled")
    (def layout-message "Ready")
    (def window-width 800)
    (def window-height 500)
    (defn adaptive-enabled? ()
      (let ((answer false)) (if answer unit unit) answer))
    (defn layout-start ()
      (let ((origin "ide/layout-active.lxd")) (set layout-source-origin origin) unit))
    )LAXIS"s;
    for (const auto* name:{"member?","choose-action","layout-discard","layout-command"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((action event))
        (set build-action nil)
        (layout-command action)
        (list build-action status layout-preview layout-source-origin layout-message)))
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
    struct Case { const char *event,*expected; };
    for (const auto& test:{
            Case{"layout-source-menu","Current: ide/layout.lxd (preview)"},
            Case{"layout-status","window: 800 x 500 dp"},
            Case{"layout-discard","Preview discarded"},
            Case{"layout-source-menu","Current: ide/layout-active.lxd (active)"}}) {
        const auto old=original.dispatch(test.event,"","");
        const auto now=native.dispatch(test.event,"","");
        const auto text=repr(now);
        if (old!=now || text.find(test.expected)==std::string::npos)
            throw Error("layout command differs: "+repr(old)+" vs "+text);
    }
    std::cout << "PASS: native layout dispatcher preserves source menu, status and discard behavior\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
