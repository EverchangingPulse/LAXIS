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
        if (first==std::string::npos || end==std::string::npos) throw Error("missing original layout leaf");
        return source.substr(first,end-first)+"\n";
    };
    std::string program=";"+std::string(70000,'x')+"\n";
    for (const std::string_view name:{
            "(def panel ", "(def sidebar ", "(def bottom-visible ", "(def adaptive-destination ",
            "(def layout-current ", "(defn layout-section ", "(defn member? ",
            "(defn layout-resize ", "(defn layout-sidebar-key ", "(defn layout-controls-key ",
            "(defn layout-fragment? ", "(defn adaptive-destination-selected? "}) program+=form(name);
    program+=R"STUDIO(
(defn dispatch (event argument edited)
  (set sidebar event)
  (set panel argument)
  (set adaptive-destination edited)
  (set layout-current '(layout (toolbar (row -48))))
  (append (list (layout-sidebar-key) (layout-controls-key) (layout-resize '(row -48) -36))
      (list (layout-fragment? 'toolbar) (layout-fragment? 'missing)
          (adaptive-destination-selected? "Files" true) (adaptive-destination-selected? "Editor" false))))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    for (const auto* sidebar:{"Search","Settings","Build","Files"}) {
        for (const auto* panel:{"Console","ChatGPT","Debug","Tests","Preview"}) {
            const auto expected=original.dispatch(sidebar,panel,"Editor");
            const auto actual=candidate.dispatch(sidebar,panel,"Editor");
            if (actual!=expected || list(actual).size()!=7 ||
                lisp::repr(list(actual).at(2))!="(row -36)" ||
                list(actual).at(3)!=Value(true) || list(actual).at(4)!=Value(false))
                throw Error("native layout leaf diverged");
        }
    }
    std::cout << "PASS: exact native Studio layout resize, keys, fragment presence and destination selection (20 cases)\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
