// Verify Git integration and patch confirmation records, without executing Git or shell.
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
    (def git-rebase-base "") (def git-rebase-head "") (def git-rebase-branch "")
    (def git-rebase-rows nil) (def git-rebase-selected -1)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-branch-ref?","git-valid-file?","git-valid-sha?",
                          "git-admin-begin","git-admin-current?","git-admin-confirm","git-admin-clean-guard",
                          "git-rebase-reset","git-rebase-start","git-admin-branch-list","git-admin-parent-guard",
                          "git-admin-integration-menu","git-admin-integration","git-admin-integrate-branch",
                          "git-admin-commit-sha","git-admin-amend","git-admin-patch-menu","git-admin-patch-action",
                          "git-admin-patch-path","git-admin-ignore"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "menu") (git-admin-integration-menu))
        ((eq? event "integration") (git-admin-integration argument))
        ((eq? event "branch") (git-admin-integrate-branch argument))
        ((eq? event "sha") (git-admin-commit-sha argument))
        ((eq? event "amend") (git-admin-amend argument))
        ((eq? event "patch-menu") (git-admin-patch-menu))
        ((eq? event "patch") (git-admin-patch-action argument))
        ((eq? event "path") (git-admin-patch-path argument))
        ((eq? event "ignore") (git-admin-ignore argument))
        ((eq? event "stale") (set git-admin-root "/different") (set git-admin-command "")))
      (list build-action git-admin-command git-output git-admin-kind))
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
    const auto confirm=[&](const std::string& event,const std::string& input,const std::string& required) {
        const auto result=run(event,input);
        if (list(result.at(0)).at(1)!=Value("git-admin-confirm"s) ||
            repr(result.at(1)).find(required)==std::string::npos)
            throw Error("missing checked confirmation for "+event);
    };
    if (list(run("menu","").at(0)).at(1)!=Value("git-admin-integration"s))
        throw Error("integration menu did not publish its event key");
    if (list(run("integration","merge").at(0)).at(1)!=Value("admin-branches"s))
        throw Error("merge did not request branch selection");
    if (run("branch","unsafe").at(0)!=Value(Nil{})) throw Error("wrong branch was accepted");
    confirm("branch","refs/heads/topic","merge --no-edit");
    confirm("integration","rebase-abort","rebase --abort");
    (void)run("integration","cherry-pick");
    if (run("sha","no sha").at(0)!=Value(Nil{})) throw Error("invalid commit was accepted");
    confirm("sha","abcd","cherry-pick");
    (void)run("integration","amend");
    if (run("amend","").at(0)!=Value(Nil{})) throw Error("empty amendment was accepted");
    confirm("amend","new message","commit --amend");
    if (list(run("patch-menu","").at(0)).at(1)!=Value("git-admin-patch-action"s))
        throw Error("patch menu did not publish its event key");
    (void)run("patch","import-patch");
    if (run("path","../escape.patch").at(0)!=Value(Nil{}))
        throw Error("out-of-tree patch was accepted");
    confirm("path","safe.patch","git apply --check");
    (void)run("patch","export-index");
    confirm("path","safe.patch","set -C");
    if (run("ignore","bad*").at(0)!=Value(Nil{})) throw Error("ignore operation accepted glob wildcard");
    confirm("ignore","safe.lxs","--others --exclude-standard");
    (void)run("stale","");
    if (run("path","safe.patch").at(0)!=Value(Nil{})) throw Error("stale patch offered confirmation");
    std::cout << "PASS: original Git integration and patch controls preserve validation and confirmation\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
