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
        if (first==std::string::npos || end==std::string::npos) throw Error("missing original panel controls dependency");
        return studio.substr(first,end-first)+"\n";
    };
    std::string program=";"+std::string(70000,'x')+"\n(load \"src/lib/ui.lxs\")\n";
    for (const std::string_view name:{
            "(def panel ", "(def output ", "(def problems ", "(def test-output ", "(def build-report ",
            "(def chat-state ", "(def chat-model ", "(def chat-focused ", "(def chat-shell ",
            "(def storage-state ", "(def terminal-output ", "(def git-output ", "(def changes-output ",
            "(def alien-session-conflict ", "(def project ", "(def project-prefix ", "(def builtins ",
            "(def layout-current ", "(defn member? ", "(defn project-files ", "(defn project-symbols ",
            "(defn chat-text ", "(defn chat-controls ", "(defn terminal-controls ",
            "(defn git-controls ", "(defn panel-text ", "(defn layout-render-section "})
        program+=form(name);
    program+=R"STUDIO(
(defn dispatch (event argument edited)
  (set panel event)
  (set alien-session-conflict (if (eq? edited "selected") "conflict" ""))
  (set chat-model (if (eq? edited "selected") "Test model" ""))
  (set chat-focused (eq? edited "selected"))
  (set chat-shell (eq? edited "selected"))
  (set layout-current '(layout))
  (list (panel-text) (layout-render-section 'chat -90)
      (terminal-controls -80) (git-controls -80)))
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
        std::ofstream(root/branch/"src/main.lxs")<<"(defn panel-symbol-example () 42)\n";
    }
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    for (const auto* panel:{"Console","Terminal","Git","Changes","Build","Problems","Tests","ChatGPT","Symbols"}) {
        for (const auto* console:{"default","selected"}) {
            const auto actual=candidate.dispatch(panel,"",console);
            const auto expected=original.dispatch(panel,"",console);
            const auto items=list(actual);
            if (actual!=expected || items.size()!=4 ||
                lisp::integer(list(items.at(1)).at(1))!=-90 ||
                lisp::repr(items.at(2)).find("Shell command")==std::string::npos ||
                (lisp::repr(items.at(3)).find("Ask ChatGPT")!=std::string::npos)!=
                    (std::string_view(console)=="selected") ||
                (std::string_view(panel)=="Symbols" &&
                    lisp::repr(items.at(0)).find("panel-symbol-example")==std::string::npos))
                throw Error("exact native Studio panel or controls changed");
        }
    }
    std::cout << "PASS: exact native Studio panels, Chat fallback, Terminal and Git controls (18 cases)\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
