// Git editor controls use non-executing records and synthetic buffer state.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original definition directory and a new test workspace");
    auto source=R"LAXIS(
    (def active "src/demo.lxs")
    (def project "demo")
    (def buffer "ready")
    (def git-target "/fixture")
    (def git-ready true)
    (def git-editor-enabled true)
    (def git-editor-blame-enabled false)
    (def git-auto-refresh true)
    (def git-diff-focused false)
    (def git-conflict-active false)
    (def chat-focused false)
    (def git-pending "")
    (def build-action nil)
    (def status "")
    (def git-editor-notice "")
    (def git-editor-prefix "")
    (def git-editor-mapped true)
    (def git-editor-status nil)
    (def git-editor-markers "1:A")
    (def git-editor-blame "prior")
    (def git-editor-active "src/demo.lxs")
    (def git-editor-buffer "ready")
    (defn project-symbols () (set status status) (list "fixture-symbol"))
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    )LAXIS"s;
    const auto read=[&](const std::string& name){
        std::ifstream input(fs::path(argv[1])/(name+".lxs"));
        if (!input) throw Error("cannot read original definition "+name);
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto ui=read("ui-original");
    const auto group_end=ui.find("(defn label ");
    if (group_end==std::string::npos) throw Error("missing original UI container macro group");
    source+=ui.substr(0,group_end);
    source+=read("label")+read("button");
    for (const auto* name:{"member?","git-shell-quote","git-command-trim-end","git-command-terminate",
                          "git-at-root","git-editor-reset","git-editor-watch-enabled?","git-editor-watch-command",
                          "git-editor-menu","git-editor-event","git-editor-watch-label","git-editor-valid-snapshot?",
                          "git-editor-node"})
        source+=read(name);
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "chat") (set chat-focused true) (git-editor-event event argument))
      (list (git-editor-node 1) build-action git-editor-enabled git-editor-blame-enabled git-pending status))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& mode,const std::string& data) {
        const auto old=original.dispatch(mode,data,""), now=native.dispatch(mode,data,"");
        if (old!=now) throw Error("native Git render differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto menu=run("git-editor-menu","");
    if (list(menu.at(1)).at(1)!=Value("git-editor-option"s) ||
        repr(menu.at(0)).find("1:A")==std::string::npos)
        throw Error("editor annotation controls or initial marker missing");
    const auto blame=run("git-editor-blame-toggle","");
    if (blame.at(3)!=Value(true) || repr(blame.at(0)).find("1:A")!=std::string::npos)
        throw Error("blame toggle reused stale markers");
    const auto refresh=run("git-editor-option","refresh");
    if (refresh.at(4)!=Value("editor-annotations"s) ||
        list(refresh.at(1)).at(0)!=Value("git-shell"s))
        throw Error("refresh did not produce the inert original action");
    (void)run("chat","");
    if (run("git-editor-option","refresh").at(1)!=Value(Nil{}))
        throw Error("focused chat did not block editor refresh");
    const auto disabled=run("git-editor-option","toggle");
    if (disabled.at(2)!=Value(false) || repr(disabled.at(0)).find("shell-watch")!=std::string::npos)
        throw Error("disabled annotations retained watcher");
    std::cout << "PASS: original Git editor controls preserve menus, toggle state and refresh gating\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
