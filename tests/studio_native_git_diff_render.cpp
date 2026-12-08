// Git rendering compares UI data only, no Git command or device.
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
    (def git-patch "")
    (def git-file "example.lxs")
    (def dark false)
    (def git-diff-style "unified")
    (def git-diff-mode "combined")
    (def git-compare-kind "")
    (def git-compare-left "left")
    (def git-compare-right "right")
    (def git-output "No changes")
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
    source+=read("label");
    for (const auto* name:{"member?","git-lines","git-result-lines","git-patch-lines-step","git-patch-lines",
                          "git-line-sign?","git-pair-lines","git-align-lines","git-join-lines","git-diff-palette",
                          "git-console","git-diff-console","git-split-view","git-diff-view","git-file-diff-title"})
        source+=read(name);
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set git-patch argument)
      (set dark (eq? event "split"))
      (set git-diff-style event)
      (list (git-diff-view) (git-file-diff-title)))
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
        return repr(now);
    };
    const std::string fixture="header\n@@ -1 +1 @@\n-α\n+β\n[exit 0]";
    const auto unified=run("unified",fixture);
    for (const auto* s:{"-α","+β","example.lxs  +1  -1","#166534"})
        if (unified.find(s)==std::string::npos)
            throw Error("unified diff model lost expected content");
    const auto split=run("split",fixture);
    for (const auto* s:{"Before · HEAD","After · working tree","paired-code","#86EFAC","-α","+β"})
        if (split.find(s)==std::string::npos) throw Error("split diff model lost expected content");
    if (run("unified","").find("No changes")==std::string::npos)
        throw Error("empty diff did not keep Git status");
    std::cout << "PASS: original Git unified and split views preserve lines, palette, and titles\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
