// Editor annotations require a current local buffer and original Git guards.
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
    (load "src/lib/sequence.lxs")
    (def active "src/demo.lxs")
    (def buffer "")
    (def git-editor-enabled true)
    (def git-editor-blame-enabled true)
    (def git-auto-refresh true)
    (def git-ready true)
    (def git-diff-focused false)
    (def git-conflict-active false)
    (def chat-focused false)
    (def git-editor-prefix "")
    (def git-editor-mapped false)
    (def git-editor-status nil)
    (def git-editor-active "")
    (def git-editor-buffer "")
    (def git-editor-markers "")
    (def git-editor-blame "")
    (def git-editor-notice "")
    )LAXIS"s;
    for (const auto* name:{"member?","min","max","git-lines","git-result-lines","git-join-lines","ag-next-token",
                          "ag-tail","ag-skip-space","ag-trim-start","ag-split-first","git-editor-first-prefixed",
                          "git-editor-section","git-editor-section-lines","git-editor-number","git-editor-range",
                          "git-editor-hunk-mark","git-editor-marker-text","git-capped?","git-shell-ok?","git-valid-sha?",
                          "git-valid-file?","git-decode-quoted-path","git-decode-path","git-change-entry","git-entry-status",
                          "git-editor-reset","git-editor-watch-enabled?","git-editor-blame-entry","git-editor-blame-step",
                          "git-editor-watch-result","git-explorer-indicator"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set buffer edited)
      (set chat-focused (eq? event "chat"))
      (git-editor-watch-result argument)
      (list git-editor-active git-editor-markers git-editor-blame git-editor-notice (git-explorer-indicator active)))
    )LAXIS";
    const auto lib=fs::path(argv[1])/"sequence.lxs";
    std::ifstream seq(lib);
    if (!seq) throw Error("cannot read original Sequence module");
    const std::string sequence(std::istreambuf_iterator<char>{seq},{});
    const auto deps=[&](const std::string& path)->HostLoadSource {
        if (path!="src/lib/sequence.lxs") throw Error("unexpected dependency "+path);
        return {sequence,path};
    };
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* side:{"stock","native"}) {
        const auto dest=root/side/"src/lib";
        fs::create_directories(dest);
        fs::copy_file(lib,dest/"sequence.lxs");
        std::ofstream(root/side/"src/demo.lxs")<<"1\n2\n3";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data,const std::string& buffer) {
        const auto old=original.dispatch(event,data,buffer), now=native.dispatch(event,data,buffer);
        if (old!=now) throw Error("native Git editor annotations differ: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const std::string watch="header\nLAXIS-EDITOR-PREFIX:src/\nLAXIS-EDITOR-ACTIVE:src/demo.lxs\n"
        "LAXIS-EDITOR-STATUS\n M demo.lxs\nLAXIS-EDITOR-HUNKS\n@@ -1,0 +1 @@\nLAXIS-EDITOR-BLAME\n"
        "abcdef0123456789 1 1 1\nauthor Δ\n[exit 0]";
    const auto current=run("watch",watch,"1\n2\n3");
    if (current.at(0)!=Value("src/demo.lxs"s) || current.at(1)!=Value("1:A\n"s) ||
        current.at(2)!=Value("1\tabcdef012345 · Δ\n"s) || current.at(4)!=Value("[ M] "s))
        throw Error("editor did not receive expected original markers and blame");
    const auto stale=run("watch",watch,"unsaved");
    if (stale.at(0)!=Value(""s) || stale.at(1)!=Value(""s) || stale.at(2)!=Value(""s))
        throw Error("unsaved buffer reused stale editor annotations");
    if (run("chat",watch,"1\n2\n3").at(1)!=Value(""s))
        throw Error("focused chat did not gate the annotation response");
    const auto outside=run("watch","header\nLAXIS-EDITOR-OUTSIDE\n[exit 0]","1\n2\n3");
    if (outside.at(3)!=Value("External checkout · no workspace annotations"s) || outside.at(4)!=Value(""s))
        throw Error("external checkout did not clear the editor view");
    std::cout << "PASS: original Git editor watcher preserves fresh annotations and suppresses stale results\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
