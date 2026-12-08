#include "ide_host.hpp"
#include "port-files.hpp"
#include <algorithm>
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
        if (first==std::string::npos || end==std::string::npos) throw Error("missing original editor node dependency");
        return studio.substr(first,end-first)+"\n";
    };
    std::string program=";"+std::string(70000,'x')+"\n(load \"src/lib/ui.lxs\")\n";
    for (const std::string_view name:{
            "(def active ", "(def buffer ", "(def project ", "(def project-prefix ", "(def builtins ",
            "(def git-ready ", "(def git-auto-refresh ", "(def git-diff-focused ",
            "(def git-conflict-active ", "(def chat-focused ", "(def git-editor-enabled ",
            "(def git-editor-blame-enabled ", "(def git-editor-mapped ", "(def git-editor-active ",
            "(def git-editor-buffer ", "(def git-editor-markers ", "(def git-editor-blame ",
            "(def git-editor-notice ", "(defn project-files ", "(defn project-symbols ",
            "(defn git-editor-valid-snapshot? ", "(defn git-editor-watch-enabled? ",
            "(defn git-editor-watch-label ", "(defn git-editor-node "}) program+=form(name);
    program+=R"STUDIO(
(defn dispatch (event argument edited)
  (set buffer edited)
  (set git-ready (not (eq? event "plain")))
  (set git-auto-refresh false)
  (set git-editor-mapped true)
  (set git-editor-active active)
  (set git-editor-buffer (if (eq? event "stale") "mismatched" edited))
  (set git-editor-blame-enabled true)
  (set git-editor-markers "+1")
  (set git-editor-blame "example change")
  (list (git-editor-node 3) (git-editor-valid-snapshot?) (git-editor-watch-enabled?) (project-symbols)))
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
        fs::create_directories(root/branch/"build-cache");
        std::ofstream(root/branch/"build-cache"/"generated.lxs")<<"(def not-a-project-symbol 3)";
        std::ofstream(root/branch/"src/main.lxs")<<"(defn editor-source-symbol () 42)\n";
        std::ofstream(root/branch/"src/incomplete.lxs")<<"(def before-malformed-symbol 7)\n(if invalid";
    }
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    for (const auto* mode:{"plain","annotated","stale"}) {
        const auto actual=candidate.dispatch(mode,"","example source");
        const auto expected=original.dispatch(mode,"","example source");
        const auto view=list(actual).at(0);
        const auto names=list(list(actual).at(3));
        if (actual!=expected ||
            (lisp::repr(view).find("+1")!=std::string::npos)!=(std::string_view(mode)=="annotated") ||
            std::find(names.begin(),names.end(),Value(std::string("editor-source-symbol")))==names.end() ||
            std::find(names.begin(),names.end(),Value(std::string("before-malformed-symbol")))==names.end() ||
            std::find(names.begin(),names.end(),Value(std::string("not-a-project-symbol")))!=names.end())
            throw Error("exact native Studio editor/project symbol behavior differs");
    }
    std::cout << "PASS: exact native plain, annotated and stale editor with real project symbol parsing\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
