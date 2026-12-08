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
        if (first==std::string::npos || end==std::string::npos) throw Error("missing original destination button dependency");
        return studio.substr(first,end-first)+"\n";
    };
    std::string program=";"+std::string(70000,'x')+"\n(load \"src/lib/ui.lxs\")\n";
    for (const std::string_view name:{
            "(def active ", "(def tabs ", "(def sidebar ", "(def panel ", "(def project ",
            "(def bottom-visible ", "(def layout-current ", "(def adaptive-destinations ",
            "(def adaptive-destination ", "(defn member? ", "(defn layout-section ",
            "(defn layout-resize ", "(defn layout-render ", "(defn layout-render-section ",
            "(defn layout-legacy-part ", "(defn layout-fragment? ", "(defn layout-fragment-role ",
            "(defn adaptive-destination-selected? ", "(defn tab-style ", "(defn tab-button ",
            "(defn nav ", "(defn panel-tab ", "(defn adaptive-button ",
            "(defn adaptive-destination-button ", "(defn adaptive-toolbar ", "(defn adaptive-navigation "})
        program+=form(name);
    program+=R"STUDIO(
(defn dispatch (event argument edited)
  (set tabs (list active "src/other.lxs"))
  (set adaptive-destination argument)
  (set layout-current (if (eq? edited "custom") '(layout
    (toolbar (row -48 (label 1 "heading" "Custom toolbar")))
    (rail (col -56 (label -28 "heading" "Custom rail")))) '(layout)))
  (let ((rail? (eq? event "rail")))
    (list (adaptive-toolbar -48) (adaptive-navigation -56 rail?)
      (adaptive-destination-button -56 argument rail?)
      (layout-render '(file-tabs -100 horizontal -42)) (nav "Files") (panel-tab "Console")
      (layout-fragment? 'toolbar))))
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
    for (const auto* rail:{"nav","rail"}) {
        for (const auto* focus:{"Files","Console"}) {
            for (const auto* custom:{"default","custom"}) {
                const auto actual=candidate.dispatch(rail,focus,custom);
                const auto expected=original.dispatch(rail,focus,custom);
                if (actual!=expected || list(actual).size()!=7 ||
                    list(list(list(actual).at(3)).at(6)).size()!=2 ||
                    list(actual).at(6)!=Value(std::string_view(custom)=="custom"))
                    throw Error("exact native Studio destinations, toolbar, tabs or rail diverged");
            }
        }
    }
    std::cout << "PASS: exact native Studio toolbar, destinations, rail and file tabs (8 cases)\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
