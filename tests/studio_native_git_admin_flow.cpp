// Verify inert branch prompts and cancellation/stale handling; never confirm a live mutation.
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
    (def git-admin-kind "interactive-rebase") (def git-admin-command "inert")
    (def git-admin-source "") (def git-admin-target "") (def git-admin-description "") (def git-admin-choices nil)
    (def git-rebase-rows '(("pick" "0123" "first") ("edit" "4567" "second")))
    (def git-output "") (def build-action nil)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-branch-ref?","git-admin-begin",
                          "git-admin-current?","git-admin-confirm","git-rebase-current?","git-rebase-plan-menu",
                          "git-admin-confirmed","git-admin-name?","git-admin-short-ref",
                          "git-admin-branch-list","git-admin-branch-menu","git-admin-branch-action",
                          "git-admin-branch-selected","git-admin-upstream"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "cancel-rebase") (git-admin-confirmed "no"))
        ((eq? event "stale") (set git-admin-root "/different") (set git-admin-command "inert") (git-admin-confirmed "yes"))
        ((eq? event "name") (set git-output (git-admin-name? argument)))
        ((eq? event "branches") (git-admin-branch-menu))
        ((eq? event "branch-action") (git-admin-branch-action argument))
        ((eq? event "branch-selected") (git-admin-branch-selected argument))
        ((eq? event "upstream") (git-admin-upstream argument)))
      (list build-action git-admin-command git-admin-source git-output))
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
    const auto cancelled=run("cancel-rebase");
    if (list(cancelled.at(0)).at(1)!=Value("git-rebase-selection"s) ||
        cancelled.at(1)!=Value(""s) ||
        repr(cancelled.at(0)).find("Cancel plan")==std::string::npos)
        throw Error("rebase cancellation did not return to plan");
    for (const auto* bad:{"","-bad","bad space","badα"}) {
        if (run("name",bad).at(3)!=Value(false)) throw Error("invalid name was accepted");
    }
    if (run("name","repair/with.test-2").at(3)!=Value(true)) throw Error("valid name was rejected");
    if (list(run("branches").at(0)).at(1)!=Value("git-admin-branch-action"s))
        throw Error("branch menu did not preserve event key");
    if (list(run("branch-action","rename").at(0)).at(1)!=Value("admin-branches"s))
        throw Error("rename did not request branch selection");
    if (list(run("branch-selected","refs/heads/topic").at(0)).at(3)!=Value("topic"s))
        throw Error("rename did not populate original branch name");
    if (run("branch-selected","refs/remotes/origin/topic").at(0)!=Value(Nil{}))
        throw Error("unexpected remote branch was accepted as local");
    if (list(run("branch-action","recover").at(0)).at(2)!=Value("git-admin-commit-sha"s))
        throw Error("recover did not request a SHA");
    const auto stale=run("stale");
    if (stale.at(0)!=Value(Nil{}) || stale.at(3)!=Value("Operation expired. Reopen the menu."s))
        throw Error("stale confirmation was not refused");
    std::cout << "PASS: original Git admin branch selection and rebase cancellation preserve guarded UI\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
