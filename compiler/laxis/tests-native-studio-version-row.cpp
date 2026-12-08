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
        if (first==std::string::npos || end==std::string::npos) throw Error("missing original version-row dependency");
        return studio.substr(first,end-first)+"\n";
    };
    const auto program=";"+std::string(70000,'x')+"\n(load \"src/lib/ui.lxs\")\n"+
        form("(defn member? ")+form("(defn layout-variant-keys ")+form("(def adaptive-keys ")+
        form("(defn adaptive-enabled? ")+form("(defn adaptive-variant ")+form("(defn ide-version-row ")+
        form("(def ide-release ")+form("(def runtime-identity ")+form("(def layout-mode-override ")+
        form("(def window-width ")+form("(def window-height ")+R"STUDIO(
(def ide-initialized true)
(def layout-current '(layout (compact ()) (wide ()) (expanded ())))
(defn dispatch (event argument edited)
  (if (eq? event "legacy") (set layout-mode-override 'legacy)
      (do (set window-width (at (host-layout-read argument) 1)) (set window-height 560)))
  (ide-version-row))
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
    for (const auto& test:{std::pair{"window","430"},std::pair{"window","750"},
                           std::pair{"window","1030"},std::pair{"legacy",""}}) {
        const auto interpreted=original.dispatch(test.first,test.second,"");
        const auto compiled=candidate.dispatch(test.first,test.second,"");
        if (compiled!=interpreted || list(compiled).at(0)!=Value(std::string("row")) ||
            list(list(compiled).at(6)).size()!=4)
            throw Error("original native Studio version row differs");
    }
    std::cout << "PASS: original version row agrees in compact, wide, expanded and legacy modes\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
