// Verify GitHub panel issue and pull request drafts; no confirmation submitted or network.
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
    (def git-admin-kind "github") (def git-admin-command "")
    (def git-admin-source "") (def git-admin-target "") (def git-admin-description "") (def git-admin-choices nil)
    (def github-repository "acme/demo") (def github-mode "pulls") (def github-page 1)
    (def github-request "") (def github-entries nil) (def github-selected "") (def github-head "")
    (def github-draft nil) (def github-confirmation nil) (def fixture-mode "")
    (def github-request-sequence 0) (def github-active-request "")
    (def git-report-kind "") (def git-report-items nil) (def git-conflict-active false)
    (def git-change-view false) (def panel "") (def bottom-visible false)
    (def git-output "") (def build-action nil)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-admin-current?","git-admin-name?","github-current?",
                          "github-api","github-endpoint","github-list","github-json-escape-cp",
                          "github-json-string","github-json-object","github-confirm","github-confirmed",
                          "github-menu-action","github-create-head","github-create-base","github-create-title","github-create-body"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "head") (github-create-head argument))
        ((eq? event "base") (github-create-base argument))
        ((eq? event "title") (github-create-title argument))
        ((eq? event "body") (github-create-body argument))
        ((eq? event "cancel") (github-confirmed "no"))
        ((eq? event "menu") (github-menu-action argument))
        ((eq? event "stale") (set git-admin-root "/different") (set github-confirmation nil)))
      (list build-action github-confirmation git-output github-draft))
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
    if (list(run("menu","create-pr").at(0)).at(2)!=Value("github-create-head"s))
        throw Error("pull request draft did not ask for head");
    if (run("base","main").at(0)!=Value(Nil{}) || run("head","bad ref").at(0)!=Value(Nil{}))
        throw Error("invalid or out-of-order branch opened a prompt");
    if (list(run("head","topic").at(0)).at(2)!=Value("github-create-base"s) ||
        list(run("base","main").at(0)).at(2)!=Value("github-create-title"s))
        throw Error("pull request draft branch order differed");
    if (run("title","").at(0)!=Value(Nil{})) throw Error("empty title accepted");
    if (list(run("title","Example PR").at(0)).at(2)!=Value("github-create-body"s))
        throw Error("title did not open body prompt");
    const auto pr=run("body","example description");
    if (list(pr.at(0)).at(1)!=Value("github-confirmed"s) ||
        list(pr.at(1)).at(1)!=Value("/pulls"s) || repr(pr.at(1)).find("topic")==std::string::npos)
        throw Error("pull request draft lost branch or confirmation");
    if (run("cancel","").at(1)!=Value(Nil{})) throw Error("cancel did not clear pending confirmation");
    if (list(run("menu","create-issue").at(0)).at(2)!=Value("github-create-title"s))
        throw Error("new issue did not prompt for title");
    (void)run("title","Example issue");
    const auto issue=run("body","");
    if (list(issue.at(0)).at(1)!=Value("github-confirmed"s) || list(issue.at(1)).at(1)!=Value("/issues"s))
        throw Error("new issue did not require explicit confirmation");
    (void)run("stale","");
    if (run("body","stale").at(0)!=Value(Nil{})) throw Error("stale draft offered confirmation");
    std::cout << "PASS: original GitHub draft flows preserve ordered validation and confirmation\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
