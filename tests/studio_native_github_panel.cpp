// Verify GitHub panel origin parsing and local request models; no network or other service calls.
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
    (def github-repository "") (def github-mode "pulls") (def github-page 1)
    (def github-request "") (def github-entries nil) (def github-selected "") (def github-head "")
    (def github-draft nil) (def github-confirmation nil)
    (def github-request-sequence 0) (def github-active-request "")
    (def git-report-kind "") (def git-report-items nil) (def git-conflict-active false)
    (def git-change-view false) (def panel "") (def bottom-visible false)
    (def git-output "") (def build-action nil)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-lines","git-result-lines","git-capped?","git-shell-ok?",
                          "git-admin-begin","git-admin-current?","git-admin-name?","github-reset",
                          "github-repo-component?","github-origin-repository","github-current?","github-open",
                          "github-origin-result","github-menu","github-api","github-endpoint","github-list",
                          "github-positive-id?"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "open") (github-open))
        ((eq? event "origin") (github-origin-result argument))
        ((eq? event "list") (set github-mode argument) (github-list))
        ((eq? event "stale") (set git-admin-root "/different")))
      (list build-action github-repository github-active-request git-output))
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
    const auto resolve=[&](const std::string& remote) {
        return run("origin","fixture\n"+remote+"\n[exit 0]");
    };
    if (list(run("open").at(0)).at(1)!=Value("github-origin"s))
        throw Error("opening GitHub did not request origin inspection");
    for (const auto* bad:{"http://github.com/acme/demo","https://user@github.com/acme/demo",
                         "https://github.com/acme//demo","https://github.com/acme/../demo",
                         "https://github.com/acme/demo/","https://github.com/acme/demo?q=test",
                         "https://github.com/acme/demo\nhttps://github.com/acme/other"}) {
        const auto rejected=resolve(bad);
        if (rejected.at(0)!=Value(Nil{}) || rejected.at(1)!=Value(""s))
            throw Error("unqualified origin was accepted");
    }
    const auto good=resolve("https://github.com/acme/demo.git");
    if (good.at(1)!=Value("acme/demo"s) || list(good.at(0)).at(1)!=Value("github-menu-action"s))
        throw Error("valid origin did not produce GitHub panel");
    const auto pulls=run("list","pulls");
    const auto runs=run("list","runs");
    const auto actions=list(pulls.at(0));
    const auto run_actions=list(runs.at(0));
    if (actions.at(0)!=Value("github-api"s) || actions.at(1)!=Value("GET"s) ||
        actions.at(2)!=Value("/repos/acme/demo/pulls?per_page=20&page=1&state=open"s) ||
        run_actions.at(2)!=Value("/repos/acme/demo/actions/runs?per_page=20&page=1"s) ||
        pulls.at(2)==runs.at(2))
        throw Error("local request data or request sequence differed");
    (void)run("stale");
    if (run("list","pulls").at(0)!=Value(Nil{})) throw Error("stale repository generated request data");
    std::cout << "PASS: original GitHub panel validates origin and locally models request sequence\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
