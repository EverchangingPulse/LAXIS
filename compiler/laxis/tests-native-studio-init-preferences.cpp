#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, sequence.lxs, and a new scratch directory");
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    const auto read=[](const char* path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot open original LAXIS source");
        return std::string{std::istreambuf_iterator<char>{input},{}};
    };
    const auto studio=read(argv[1]);
    const auto sequence=read(argv[2]);
    const auto exact=[](const std::string& input,std::string_view begin,std::string_view end) {
        const auto first=input.find(begin);
        const auto last=input.find(end,first);
        if (first==std::string::npos || last==std::string::npos) throw Error("missing original Studio init helper");
        return input.substr(first,last-first);
    };
    const auto form=[&](std::string_view begin) {return exact(studio,begin,"\n(def")+"\n";};
    const auto program=";"+std::string(70000,'x')+"\n"+
        exact(sequence,"(defn sequence-all? ","(defn enumerate-step ")+
        form("(defn member? ")+form("(defn lxd-read ")+form("(defn layout-size? ")+
        form("(def adaptive-keys ")+form("(def layout-mode-override ")+
        form("(def layout-panel-sizes-path ")+form("(def layout-preferences-path ")+
        form("(def layout-accessory-enabled ")+form("(def layout-panel-sizes ")+
        form("(def window-width ")+form("(def window-height ")+
        form("(defn layout-panel-record? ")+form("(defn layout-load-preferences ")+
        form("(defn layout-save-preferences ")+form("(defn layout-variant-keys ")+
        form("(defn %adaptive-set-dimensions ")+form("(defn adaptive-enabled? ")+R"STUDIO(
(def ide-initialized true)
(def layout-current '(layout (compact ()) (wide ()) (expanded ())))
(defn dispatch (event argument edited)
  (if (eq? event "preferences") (layout-load-preferences)
      (if (eq? event "save") (layout-save-preferences)
          (%adaptive-set-dimensions (at (host-layout-read argument) 1))))
  (list layout-mode-override layout-accessory-enabled layout-panel-sizes
        window-width window-height (adaptive-enabled?)))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    for (const auto* branch:{"legacy","native"}) {
        const auto path=root/branch/"ide";
        fs::create_directories(path);
        std::ofstream(path/"layout-preferences.lxd")
            << "(lxd (kind layout-preferences) (name \"layout-preferences\") (payload (wide false)))";
        std::ofstream(path/"panel-sizes.lxd")
            << "(lxd (kind panel-sizes) (name \"panel-sizes\") "
               "(payload ((wide \"sidebar\" -240 320) (compact \"sidebar\" -240 320) (wide \"tool\" 1 30))))";
    }
    const auto dispatch=[&](const std::string& event,const std::string& argument) {
        const auto expected=original.dispatch(event,argument,"");
        const auto actual=candidate.dispatch(event,argument,"");
        if (actual!=expected) throw Error("native Studio init prerequisite differs for "+event);
        return list(actual);
    };
    const auto preferences=dispatch("preferences","");
    if (preferences[0]!=Value(Symbol{"wide"}) || preferences[1]!=Value(false) ||
        list(preferences[2]).size()!=1 || preferences[5]!=Value(true))
        throw Error("original preferences were not applied");
    const auto wide=dispatch("window","(832 560)");
    const auto invalid=dispatch("window","(0 1)");
    if (wide!=invalid || wide[3]!=Value(std::int64_t(832)) || wide[4]!=Value(std::int64_t(560)))
        throw Error("invalid dimensions were accepted or valid dimensions were not applied");
    (void)dispatch("save","");
    const auto saved=root/"native"/"ide/layout-preferences.lxd";
    std::ifstream data(saved,std::ios::binary);
    if (!data || std::string(std::istreambuf_iterator<char>{data},{})!=
        "(lxd (kind layout-preferences) (name \"layout-preferences\") (payload (wide false)))\n")
        throw Error("original preference write did not retain the exact envelope");
    std::cout << "PASS: original Studio native preference and dimension prerequisites\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
