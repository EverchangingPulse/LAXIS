#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, ui.lxs, and a new scratch directory");
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    const auto read=[](const char* path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot open original LAXIS source");
        return std::string{std::istreambuf_iterator<char>{input},{}};
    };
    const auto studio=read(argv[1]);
    const auto ui=read(argv[2]);
    const auto form=[&](std::string_view begin) {
        const auto first=studio.find(begin);
        const auto end=studio.find("\n(def",first);
        if (first==std::string::npos || end==std::string::npos) throw Error("missing original layout part dependency");
        return studio.substr(first,end-first)+"\n";
    };
    std::string program=";"+std::string(70000,'x')+"\n(load \"src/lib/ui.lxs\")\n";
    for (const std::string_view name:{
            "(def sidebar ", "(def panel ", "(def bottom-visible ", "(def project ",
            "(def layout-current ", "(def adaptive-destination ", "(def adaptive-prefer ",
            "(def window-width ", "(def window-height ", "(def layout-panel-sizes ",
            "(def ide-initialized ", "(def layout-mode-override ", "(def adaptive-keys ",
            "(defn member? ", "(defn layout-section ", "(defn layout-resize ", "(defn layout-render ",
            "(defn layout-render-section ", "(defn layout-legacy-part ", "(defn layout-fragment? ",
            "(defn layout-controls-key ", "(defn layout-sidebar-key ", "(defn layout-variant-keys ",
            "(defn adaptive-enabled? ", "(defn adaptive-variant ", "(defn adaptive-compact? ",
            "(defn layout-panel-record-match? ", "(defn layout-panel-preference ", "(defn layout-panel-size ",
            "(defn adaptive-tool-button ", "(defn adaptive-tool-group ", "(defn adaptive-tools ",
            "(defn adaptive-sidebar ", "(defn adaptive-tool ", "(defn adaptive-chat ",
            "(defn adaptive-editor ", "(defn adaptive-workspace ", "(defn layout-part "})
        program+=form(name);
    program+=R"STUDIO(
(defn dispatch (event argument edited)
  (if (eq? event "expanded") (set window-width 1100)
    (if (eq? event "compact") (set window-width 500) (set window-width 0)))
  (set window-height 620)
  (set panel "Preview")
  (set sidebar argument)
  (set adaptive-prefer "sidebar")
  (set adaptive-destination edited)
  (set ide-initialized true)
  (set layout-current '(layout (compact ()) (wide ()) (expanded ())
    (editor-workspace (row 1 (label -28 "heading" "Custom editor")))
    (search (row 1 (label -28 "heading" "Search")))
    (other (row 1 (label -28 "heading" "Controls")))))
  (list (layout-part -36 'adaptive-sidebar) (layout-part -72 'adaptive-tool)
      (layout-part 1 'adaptive-workspace) (layout-render '(part -36 lisp-keys))
      (layout-part 1 'title)))
)STUDIO";
    const auto resolve=[&](const std::string& path) -> HostLoadSource {
        if (path!="src/lib/ui.lxs") throw Error("unexpected library");
        return {ui,path};
    };
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},resolve);
    for (const auto* branch:{"legacy","native"}) {
        const auto directory=root/branch/"src/lib";
        fs::create_directories(directory);
        std::ofstream(directory/"ui.lxs")<<ui;
    }
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    for (const auto* viewport:{"expanded","compact","zero"}) {
        for (const auto* sidebar:{"Search","Tools"}) {
            for (const auto* destination:{"Editor","Files"}) {
                const auto actual=candidate.dispatch(viewport,sidebar,destination);
                const auto expected=original.dispatch(viewport,sidebar,destination);
                if (actual!=expected || list(actual).size()!=5 ||
                    (list(actual).at(3)==Value(Nil{}))!=(std::string_view(viewport)=="zero"))
                    throw Error("exact native Studio layout part changed an active destination");
            }
        }
    }
    std::cout << "PASS: exact native Studio layout-part sidebar, tools, workspace, keys and legacy fallback (12 cases)\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
