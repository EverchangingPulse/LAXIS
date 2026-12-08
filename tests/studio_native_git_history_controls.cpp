// Git history and changes create inert action records.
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
    (def project "demo")
    (def git-target "fixture/quoted name")
    (def panel "Console")
    (def bottom-visible false)
    (def git-pending "")
    (def git-report-kind "history")
    (def git-report-items '(prior))
    (def git-conflict-active true)
    (def git-change-view true)
    (def git-output "")
    (def build-action nil)
    (def git-ready true)
    (def git-compare-kind "old")
    (def git-files-visible false)
    (def git-deferred nil)
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-shell-run","git-probe","git-scan",
                          "git-discover","git-command-trim-end","git-command-terminate","git-at-root",
                          "git-read","git-branch-ref?","git-history","git-history-menu","git-changes-menu"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "history-menu") (git-history-menu)
        (if (eq? event "changes-menu") (git-changes-menu) (git-history argument)))
      (list build-action git-pending git-output git-compare-kind git-change-view git-files-visible))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data) {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native Git repository result differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto invalid=run("history","refs/tags/example");
    if (invalid.at(0)!=Value(Nil{}) || invalid.at(2)!=Value("Invalid Git branch selection."s))
        throw Error("non-branch history selection produced an action");
    const auto all=run("history","all");
    if (all.at(1)!=Value("display"s) || repr(list(all.at(0)).at(2)).find("--all --")==std::string::npos)
        throw Error("all-branches graph action differs");
    const auto selected=run("history","refs/heads/topic");
    if (selected.at(1)!=Value("display"s) ||
        repr(list(selected.at(0)).at(2)).find("'refs/heads/topic' --")==std::string::npos)
        throw Error("branch history action differs");
    if (run("history-menu","").at(1)!=Value("history-refs"s))
        throw Error("history menu did not request branch choices");
    const auto changes=run("changes-menu","");
    if (changes.at(1)!=Value("changed-files"s) || changes.at(3)!=Value(""s) ||
        changes.at(4)!=Value(true) || changes.at(5)!=Value(true))
        throw Error("changes menu did not reset compare state and expose files");
    std::cout << "PASS: original Git history and changes menus match validation and inert requests\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
