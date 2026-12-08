// Verify Git admin result and menu routing from local input, without executing Git or shell.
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
    (def git-ready true) (def git-target "/fixture") (def git-admin-root "/fixture")
    (def git-admin-kind "") (def git-admin-command "")
    (def git-admin-source "") (def git-admin-target "") (def git-admin-description "") (def git-admin-choices nil)
    (def git-output "") (def build-action nil)
    (def git-history-mode "history") (def git-history-page 0) (def git-history-more false)
    (def git-history-ref "all") (def git-history-filter "") (def git-history-filter-value "")
    (def git-report-items nil) (def git-report-kind "History")
    (def git-file "example.lxs")
    (def fixture-switches 0)
    (defn github-open () (set fixture-switches (+ fixture-switches 1)) (set build-action "github"))
    (defn git-worktree-menu () (set fixture-switches (+ fixture-switches 1)) (set build-action "worktree"))
    (defn git-submodule-menu () (set fixture-switches (+ fixture-switches 1)) (set build-action "submodule"))
    (defn git-bisect-open () (set fixture-switches (+ fixture-switches 1)) (set build-action "bisect"))
    (defn git-admin-branch-menu () (set fixture-switches (+ fixture-switches 1)) (set build-action "branches"))
    (defn git-admin-remote-menu () (set fixture-switches (+ fixture-switches 1)) (set build-action "remotes"))
    (defn git-admin-tag-menu () (set fixture-switches (+ fixture-switches 1)) (set build-action "tags"))
    (defn git-admin-integration-menu () (set fixture-switches (+ fixture-switches 1)) (set build-action "integration"))
    (defn git-admin-patch-menu () (set fixture-switches (+ fixture-switches 1)) (set build-action "patch"))
    (defn git-history-browser () (set fixture-switches (+ fixture-switches 1)) (set build-action "history"))
    (defn git-history-search () (set fixture-switches (+ fixture-switches 1)) (set build-action "search"))
    (defn git-admin-divergence () (set fixture-switches (+ fixture-switches 1)) (set build-action "divergence"))
    (defn git-reflog-browser () (set fixture-switches (+ fixture-switches 1)) (set build-action "reflog"))
    (defn git-conflict-menu () (set fixture-switches (+ fixture-switches 1)) (set build-action "conflict"))
    (defn git-admin-ignore (path) (set fixture-switches (+ fixture-switches 1)) (set build-action path))
    (defn git-report-page-result (value) (set fixture-switches (+ fixture-switches 1)) (set git-report-items (list value)))
    (defn git-report-entries (value) (set fixture-switches (+ fixture-switches 1)) (list value))
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    (defn git-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-lines","git-result-lines","git-capped?","git-shell-ok?",
                          "git-admin-begin","git-admin-name?","git-branch-ref?","git-history-choices",
                          "git-admin-short-ref","git-admin-ref-list","git-admin-result","git-admin-action","git-actions"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "menu") (git-actions))
        ((eq? event "action") (git-admin-action argument))
        ((eq? event "merge") (set git-admin-kind "merge") (git-admin-result "admin-branches" argument))
        ((eq? event "local") (set git-admin-kind "rename") (git-admin-result "admin-branches" argument))
        ((eq? event "remotes") (git-admin-result "admin-remotes" argument))
        ((eq? event "tags") (git-admin-result "admin-tags" argument))
        ((eq? event "history") (git-admin-result "history-browser" argument)))
      (list build-action git-admin-root git-report-kind git-report-items))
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
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data="") {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native admin UI differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (list(run("menu","").at(0)).at(1)!=Value("git-action-selected"s) ||
        run("action","worktree-management").at(0)!=Value("worktree"s) ||
        run("action","unknown").at(0)!=Value(Nil{}))
        throw Error("Git action menu did not route exact actions");
    const auto branches="fixture\nrefs/heads/topic\nrefs/remotes/origin/other\n[exit 0]"s;
    const auto local=list(run("local",branches).at(0));
    const auto merge=list(run("merge",branches).at(0));
    if (local.at(1)!=Value("git-admin-branch-selected"s) || list(local.at(2)).size()!=1 ||
        merge.at(1)!=Value("git-admin-integrate-branch"s) || list(merge.at(2)).size()!=2)
        throw Error("branch routes did not preserve local/integration selection rules");
    const auto remotes=list(run("remotes","fixture\norigin\nbad name\n[exit 0]").at(0));
    if (remotes.at(1)!=Value("git-admin-remote-selected"s) || list(remotes.at(2)).size()!=1)
        throw Error("remote selector included invalid output");
    if (run("tags","fixture\nrefs/tags/demo\n[exit 1]").at(0)!=Value(Nil{}))
        throw Error("failed tag response produced choices");
    const auto history=run("history","fixture\n[exit 0]");
    if (repr(history.at(2)).find("Commit history")==std::string::npos ||
        list(history.at(3)).size()!=1)
        throw Error("history result did not route to paging");
    std::cout << "PASS: original Git admin menus and result routes preserve selection guards\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
