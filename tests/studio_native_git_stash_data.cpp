// Git parser checks synthetic stash rows and inert diff requests.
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
    (def parsed nil)
    (def git-deferred nil)
    )LAXIS"s;
    for (const auto* name:{"member?","sequence-all?","min","git-shell-quote","git-shell-run","git-probe",
                          "git-scan","git-discover","git-command-trim-end","git-command-terminate",
                          "git-at-root","git-read","git-all-diffs","git-stash-ref?","git-stash-entry","git-valid-sha?"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "diff") (git-all-diffs)
        (set parsed (git-stash-entry argument)))
      (list build-action git-pending parsed))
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
    const auto valid=run("row","stash@{12} 0123456789abCDEF Notes α");
    if (valid.at(2)!=Value(List{"stash@{12}"s,"0123456789abCDEF"s,"stash@{12} · 0123456789ab Notes α"s}))
        throw Error("valid stash row did not retain ref, SHA and label");
    for (const auto* line:{"stash@{} abcdef missing index","stash@{x} abcdef invalid index",
                          "stash@{0} 123 short SHA","stash@{0} abcx invalid SHA","stash@{1} abcdef"}) {
        if (run("row",line).at(2)!=Value(Nil{})) throw Error("malformed stash row was accepted");
    }
    const auto diff=run("diff","");
    const auto action=list(diff.at(0));
    if (diff.at(1)!=Value("display"s) || repr(action.at(2)).find("STAGED DIFF")==std::string::npos ||
        repr(action.at(2)).find("UNSTAGED DIFF")==std::string::npos)
        throw Error("all diff request did not retain both sections");
    std::cout << "PASS: original Git stash parsing and local all-diff request match\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
