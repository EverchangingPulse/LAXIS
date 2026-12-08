// Verify GitHub panel confirmation flow and drafts with no submitted approval or network; no network or other service calls.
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
    for (const auto* name:{"member?","git-admin-current?","git-valid-sha?","github-current?",
                          "github-api","github-endpoint","github-list","github-json-escape-cp",
                          "github-json-string","github-json-object","github-confirm","github-confirmed",
                          "github-detail-action","github-review-body","github-merge-method","github-issue-comment",
                          "github-menu-action"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "mode") (set github-mode argument) (set github-selected "12") (set github-head "abcd"))
        ((eq? event "action") (github-detail-action argument))
        ((eq? event "review") (github-review-body argument))
        ((eq? event "merge") (github-merge-method argument))
        ((eq? event "comment") (github-issue-comment argument))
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
    (void)run("mode","pulls");
    if (list(run("action","request-changes").at(0)).at(2)!=Value("github-review-body"s))
        throw Error("request-changes did not prepare a review draft");
    const auto empty=run("review","");
    if (empty.at(0)!=Value(Nil{}) || empty.at(1)!=Value(Nil{}))
        throw Error("empty request-changes review offered confirmation");
    const auto review=run("review","please revise");
    const auto draft=list(review.at(1));
    if (list(review.at(0)).at(1)!=Value("github-confirmed"s) || draft.at(0)!=Value("POST"s) ||
        repr(draft.at(2)).find("REQUEST_CHANGES")==std::string::npos ||
        repr(draft.at(2)).find("abcd")==std::string::npos)
        throw Error("review record lost inspected SHA or confirmation");
    const auto cancelled=run("cancel","");
    if (cancelled.at(0)!=Value(Nil{}) || cancelled.at(1)!=Value(Nil{}))
        throw Error("cancellation did not clear pending request");
    if (run("merge","unknown").at(0)!=Value(Nil{}))
        throw Error("unsupported merge method offered confirmation");
    const auto merge=run("merge","squash");
    if (list(merge.at(0)).at(1)!=Value("github-confirmed"s) ||
        repr(merge.at(1)).find("abcd")==std::string::npos)
        throw Error("merge record lost inspected SHA or confirmation");
    (void)run("cancel","");
    (void)run("mode","issues");
    if (list(run("comment","hello").at(0)).at(1)!=Value("github-confirmed"s))
        throw Error("issue comment did not require explicit confirmation");
    (void)run("cancel","");
    (void)run("mode","runs");
    if (list(run("action","cancel-run").at(0)).at(1)!=Value("github-confirmed"s))
        throw Error("workflow cancel did not require confirmation");
    (void)run("stale","");
    if (run("action","rerun").at(0)!=Value(Nil{})) throw Error("stale action offered approval");
    std::cout << "PASS: original GitHub workflows preserve approval, cancel and stale gates\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
