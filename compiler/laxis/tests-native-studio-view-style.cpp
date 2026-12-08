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
        if (first==std::string::npos || end==std::string::npos) throw Error("missing original view style helper");
        return source.substr(first,end-first)+"\n";
    };
    const auto program=";"+std::string(70000,'x')+"\n"+
        form("(defn layout-section ")+form("(def layout-style-default ")+
        form("(defn layout-style-value ")+form("(defn layout-style-model ")+
        form("(defn layout-palette ")+R"STUDIO(
(defn dispatch (event argument edited)
  unit
  (let ((doc (if (eq? edited "custom") '(layout (styles ((gap 6) (accent 2)))) '(layout))))
    (list (layout-style-model doc) (layout-palette doc (eq? event "dark")))))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    for (const auto* theme:{"dark","light"}) {
        const auto defaults=candidate.dispatch(theme,"","(layout)");
        const auto custom=candidate.dispatch(theme,"","custom");
        if (defaults!=original.dispatch(theme,"","(layout)") ||
            custom!=original.dispatch(theme,"","custom") ||
            list(list(custom).at(0)).size()!=7 || list(list(custom).at(1)).size()!=9 ||
            list(custom).at(1)==list(defaults).at(1))
            throw Error("native view styling did not preserve original theme and accent");
    }
    std::cout << "PASS: exact native Studio view style model, defaults, and both palettes\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
