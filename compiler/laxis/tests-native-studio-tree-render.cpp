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
        if (first==std::string::npos || end==std::string::npos) throw Error("missing original tree render dependency");
        return studio.substr(first,end-first)+"\n";
    };
    std::string program=";"+std::string(70000,'x')+"\n(load \"src/lib/ui.lxs\")\n";
    for (const std::string_view name:{
            "(def sidebar ", "(def bottom-visible ", "(def layout-current ", "(defn member? ",
            "(defn layout-section ", "(defn layout-resize ", "(defn adaptive-condition ",
            "(defn layout-render ", "(defn layout-render-section "}) program+=form(name);
    program+=R"STUDIO(
(defn dispatch (event argument edited)
  (set sidebar (if (eq? edited "hidden") "Hidden" "Files"))
  (set layout-current '(layout
    (root (col 1 (when sidebar (label -28 "heading" "Open files"))
      (row -38 (label 1 "status" "Ready") (button -48 "panel" "Open" "files" ""))))
    (compact (scroll 1 (label -28 "status" "Compact")))))
  (if (eq? event "compact") (layout-render-section 'compact -60) (layout-render-section 'root -60)))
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
    for (const auto* key:{"root","compact"}) {
        for (const auto* visible:{"shown","hidden"}) {
            const auto actual=candidate.dispatch(key,"",visible);
            const auto expected=original.dispatch(key,"",visible);
            const auto children=list(list(actual).at(6));
            const auto expected_count=std::string_view(key)=="compact" ||
                std::string_view(visible)=="hidden" ? 1u : 2u;
            if (actual!=expected || children.size()!=expected_count ||
                lisp::integer(list(actual).at(1))!=-60)
                throw Error("exact native tree rendering changed child order, conditional omission or size");
        }
    }
    std::cout << "PASS: exact native Studio layout section and recursive tree rendering (4 cases)\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
