// Verify worktree UI and guarded confirmation records; no mutation or command execution.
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
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    (defn git-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-lines","git-result-lines","git-capped?","git-shell-ok?",
                          "git-admin-begin","git-admin-current?","git-admin-confirm","git-sequencer-idle-guard",
                          "git-valid-sha?","git-rebase-marker","git-admin-name?","git-decode-quoted-path","git-decode-path",
                          "git-dependency-begin","git-dependency-current?","git-worktree-menu","git-worktree-action",
                          "git-worktree-path","git-worktree-list-result","git-worktree-result","git-worktree-directory?",
                          "git-worktree-directory","git-worktree-branch","git-worktree-guard","git-worktree-selected"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "menu") (git-worktree-menu))
        ((eq? event "action") (git-worktree-action argument))
        ((eq? event "base") (git-worktree-result "worktree-create-base" argument))
        ((eq? event "list") (git-worktree-result "worktree-list" argument))
        ((eq? event "directory") (git-worktree-directory argument))
        ((eq? event "branch") (git-worktree-branch argument))
        ((eq? event "selected") (git-worktree-selected argument)))
      (list build-action git-admin-command git-output git-admin-choices))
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
    if (list(run("menu").at(0)).at(1)!=Value("git-worktree-action"s))
        throw Error("worktree menu did not preserve event key");
    if (list(run("action","create").at(0)).at(1)!=Value("worktree-create-base"s))
        throw Error("worktree creation didn't request base SHA");
    if (list(run("base","fixture\nabcd\n[exit 0]").at(0)).at(2)!=Value("git-worktree-directory"s))
        throw Error("base SHA did not open directory prompt");
    for (const auto* bad:{"..",".git","a/b","bad path"})
        if (run("directory",bad).at(0)!=Value(Nil{})) throw Error("invalid directory accepted");
    if (list(run("directory","sibling").at(0)).at(2)!=Value("git-worktree-branch"s))
        throw Error("valid sibling name did not request branch");
    const auto create=run("branch","topic");
    if (list(create.at(0)).at(1)!=Value("git-admin-confirm"s) ||
        repr(create.at(0)).find("Existing paths are not overwritten")==std::string::npos)
        throw Error("worktree creation did not stay behind explicit confirmation");
    (void)run("action","remove");
    const auto listing=run("list","fixture\nLAXIS-WORKTREES:abcd\nworktree /fixture\nworktree /sibling\nworktree relative\n[exit 0]");
    const auto paths=list(listing.at(3));
    if (paths.size()!=1 || paths.at(0)!=Value("/sibling"s))
        throw Error("worktree parsing retained current or invalid path");
    if (run("selected","/unlisted").at(0)!=Value(Nil{})) throw Error("unlisted worktree accepted");
    const auto remove=run("selected","/sibling");
    if (list(remove.at(0)).at(1)!=Value("git-admin-confirm"s) ||
        repr(remove.at(1)).find("Worktree list changed")==std::string::npos)
        throw Error("worktree removal lacks confirmed snapshot guard");
    std::cout << "PASS: original Git worktree UI preserves path guards and confirmation records\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
