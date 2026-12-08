#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and a new scratch directory");
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    std::ifstream input(argv[1],std::ios::binary);
    if (!input) throw Error("cannot open original Studio source");
    const std::string source{std::istreambuf_iterator<char>{input},{}};
    const auto form=[&](std::string_view begin) {
        const auto first=source.find(begin);
        const auto end=source.find("\n(def",first);
        if (first==std::string::npos || end==std::string::npos) throw Error("missing original docking helper");
        return source.substr(first,end-first)+"\n";
    };
    std::string program=";"+std::string(70000,'x')+"\n";
    for (const std::string_view name:{
            "(def panel ", "(def sidebar ", "(def bottom-visible ", "(def adaptive-keys ",
            "(def layout-mode-override ", "(def window-width ", "(def window-height ",
            "(def adaptive-prefer ", "(def adaptive-chat-pinned ", "(def layout-panel-sizes ",
            "(def ide-initialized ", "(def layout-current ", "(defn layout-variant-keys ", "(defn adaptive-enabled? ",
            "(defn member? ", "(defn adaptive-variant ", "(defn adaptive-compact? ", "(defn adaptive-bottom? ", "(defn adaptive-right? ",
            "(defn adaptive-chat? ", "(defn layout-panel-record-match? ",
            "(defn layout-panel-preference ", "(defn layout-panel-size ",
            "(defn adaptive-side-width ", "(defn adaptive-tool-width ", "(defn adaptive-both-fit? ",
            "(defn adaptive-sidebar? ", "(defn adaptive-dock-tool? ", "(defn adaptive-dock-chat? ",
            "(defn adaptive-condition "}) program+=form(name);
    program+=R"STUDIO(
(defn dispatch (event argument edited)
  (if (eq? event "expanded") (set window-width 1100)
    (if (eq? event "narrow") (set window-width 880) (set window-width 500)))
  (set window-height 600)
  (set ide-initialized true)
  (set layout-current '(layout (compact ()) (wide ()) (expanded ())))
  (set sidebar (if (eq? argument "Hidden") "Hidden" "Files"))
  (set panel edited)
  (set adaptive-chat-pinned true)
  (set layout-panel-sizes '((expanded "sidebar" -220 650) (expanded "tool" -300 550)))
  (append
      (list (adaptive-condition 'sidebar) (adaptive-condition 'bottom)
          (adaptive-condition 'dock-sidebar) (adaptive-condition 'dock-right))
      (append (list (adaptive-condition 'dock-bottom) (adaptive-condition 'dock-chat))
          (list (adaptive-condition 'unknown) (adaptive-side-width) (adaptive-tool-width)
                (adaptive-compact?)))))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    for (const auto* display:{"expanded","narrow","compact"}) {
        for (const auto* sidebar:{"Hidden","Files"}) {
            for (const auto* panel:{"Console","Layout","ChatGPT"}) {
                const auto expected=original.dispatch(display,sidebar,panel);
                const auto actual=candidate.dispatch(display,sidebar,panel);
                if (actual!=expected || list(actual).size()!=10 || list(actual).at(6)!=Value(false) ||
                    list(actual).at(9)!=Value(std::string_view(display)=="compact"))
                    throw Error("native docking condition or panel size diverged");
            }
        }
    }
    std::cout << "PASS: exact native Studio docking, side selection and saved panel dimensions (18 cases)\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
