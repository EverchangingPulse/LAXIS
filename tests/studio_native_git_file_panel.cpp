// Git file panel compares UI data only, no Git command or device.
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
    (def git-file "staged.lxs")
    (def git-files '(("M  staged.lxs" "staged.lxs") (" M unstaged.lxs" "unstaged.lxs")
                     ("?? new.lxs" "new.lxs") ("UU conflict.lxs" "conflict.lxs")))
    (def git-files-visible true)
    (def git-change-view true)
    (def git-conflict-active false)
    (def git-report-kind "")
    (def git-file-filter "all")
    (def git-diff-mode "staged")
    (def git-diff-style "split")
    (def git-compare-kind "")
    (def git-compare-left "left")
    (def git-compare-right "right")
    (def git-output "No changes")
    (defn git-console (size role text) (do unit (list "console" size role text "" "" nil)))
    (defn git-report-view (size) (do unit (list "fixture-report" size "" "" "" "" nil)))
    (defn git-conflict-view (size) (do unit (list "fixture-conflict" size "" "" "" "" nil)))
    (defn git-diff-view () (do unit (list "fixture-diff" 1 "" "" "" "" nil)))
    (defn git-file-diff-title () (do unit (text+ git-file " fixture")))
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
    for (const auto* name:{"member?","git-file-list","git-mode-button","git-panel-body","git-entry-status",
                          "git-conflict-status?","git-entry-matches-filter?","git-filtered-files","git-filter-controls"})
        source+=read(name);
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set git-file-filter argument)
      (set git-conflict-active (eq? event "conflict"))
      (set git-report-kind (if (eq? event "report") "Report" ""))
      (set git-compare-kind (if (eq? event "compare") "branches" ""))
      (list (git-filtered-files) (git-panel-body 1)))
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
    for (const auto& [filter,path]:{std::pair{"staged"s,"staged.lxs"s},std::pair{"unstaged"s,"unstaged.lxs"s},
                                   std::pair{"untracked"s,"new.lxs"s},std::pair{"conflicted"s,"conflict.lxs"s}}) {
        const auto result=run("files",filter);
        const auto entries=list(result.at(0));
        if (entries.size()!=1 || list(entries.at(0)).at(1)!=Value(path) ||
            repr(result.at(1)).find("fixture-diff")==std::string::npos)
            throw Error("filtered file panel data differs");
    }
    const auto compare=run("compare","staged");
    if (list(compare.at(0)).size()!=4 || repr(compare.at(1)).find("left → right")==std::string::npos)
        throw Error("comparison should retain all paths and title");
    if (repr(run("report","all").at(1)).find("fixture-report")==std::string::npos ||
        repr(run("conflict","all").at(1)).find("fixture-conflict")==std::string::npos)
        throw Error("specialized Git panel routing differs");
    std::cout << "PASS: original Git file panel preserves filters, comparison paths, and panel routing\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
