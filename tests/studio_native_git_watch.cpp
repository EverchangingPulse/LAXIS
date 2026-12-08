// Git watcher UI compares data only; generated shell records are never executed.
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
    (def dark false)
    (def project "demo")
    (def git-target "/fixture")
    (def git-file "dir/α's.lxs")
    (def git-change-view true)
    (def git-diff-focused true)
    (def git-ready true)
    (def git-auto-refresh true)
    (def git-compare-kind "")
    (def git-watch-notice "")
    (def git-operation-notice "")
    (def git-pending "")
    (def git-diff-tab "tab-1")
    (def git-diff-tabs '(("tab-1" "Current" nil) ("tab-2" "Other" nil)))
    (def refresh-count 0)
    (defn git-panel-body (size) (do unit (list "fixture-body" size)))
    (defn git-changes-menu () (set refresh-count (+ refresh-count 1)))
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
                          "git-at-root","git-valid-file?","git-capped?","git-shell-ok?","git-tab-title",
                          "git-file-fingerprint-command","git-watch-command","git-watch-visible?",
                          "git-watch-row","git-watch-result","git-diff-workspace"})
        source+=read(name);
    source+=R"LAXIS(
    (def git-compare-left "left")
    (def git-compare-right "right")
    )LAXIS";
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (if (eq? event "result") (git-watch-result argument)
        (if (eq? event "busy") (set git-pending argument)
          (if (eq? event "compare") (set git-compare-kind argument)
            (if (eq? event "toggle") (set git-auto-refresh false) unit))))
      (list (git-diff-workspace) refresh-count git-watch-notice))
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
    const auto visible=run("display","");
    const auto model=repr(visible.at(0));
    for (const auto* token:{"shell-watch","Other","fixture-body","hash-object","α"})
        if (model.find(token)==std::string::npos) throw Error("enabled watcher model lost expected content");
    if (run("result","header\n[exit 0]").at(1)!=Value(std::int64_t{1}))
        throw Error("ready watch result did not request one refresh");
    if (run("result","header\n[exit 1]").at(2)!=Value("Auto refresh failed · use Refresh"s))
        throw Error("failed watch did not retain its notice");
    (void)run("busy","pending");
    if (run("result","header\n[exit 0]").at(1)!=Value(std::int64_t{1}))
        throw Error("busy panel accepted a competing watch event");
    const auto compare=repr(run("compare","branches").at(0));
    if (compare.find("shell-watch")!=std::string::npos || compare.find("Read-only comparison")==std::string::npos)
        throw Error("comparison watcher did not remain read-only");
    std::cout << "PASS: original Git watcher and diff workspace preserve UI and refresh gates\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
