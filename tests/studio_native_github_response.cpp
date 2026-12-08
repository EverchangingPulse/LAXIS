// Verify GitHub panel routing and rendering local HTTP response strings; no commands or network; no network or other service calls.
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
    (def github-draft nil) (def github-confirmation nil)
    (def github-request-sequence 0) (def github-active-request "")
    (def git-report-kind "") (def git-report-items nil) (def git-conflict-active false)
    (def git-change-view false) (def panel "") (def bottom-visible false)
    (def git-output "") (def build-action nil)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-admin-current?","git-admin-name?","git-valid-sha?","github-current?",
                          "github-menu","github-api","github-endpoint","github-list","github-positive-id?",
                          "github-json-char","github-json-space","github-json-string-read","github-json-number-read",
                          "github-json-literal","github-json-field-read","github-json-collection","github-json-value",
                          "github-json-parse","github-json-tag?","github-json-field","github-json-items",
                          "github-json-escape-cp","github-json-string","github-json-object",
                          "github-object-id","github-text","github-limit","github-entry","github-list-result",
                          "github-select-entry","github-detail-result","github-confirm","github-confirmed",
                          "github-detail-action","github-review-body","github-merge-method","github-issue-comment",
                          "github-menu-action","github-create-head","github-create-base","github-create-title",
                          "github-create-body","github-report-line","github-report","github-http-result",
                          "github-routed-result","github-event"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "seed")
          (set github-request argument) (set github-active-request "42") (set git-output "waiting"))
        ((eq? event "stale") (set git-admin-root "/different"))
        (true (github-event event argument)))
      (list build-action github-active-request git-output github-entries))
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
    (void)run("seed","files");
    const auto unrelated=run("github-result","41\n200\n[]");
    if (unrelated.at(1)!=Value("42"s) || unrelated.at(2)!=Value("waiting"s))
        throw Error("unrelated response consumed the active request");
    const auto files=run("github-result","42\n200\n[ {\"status\":\"added\",\"filename\":\"a.lxs\"} ]");
    if (files.at(1)!=Value(""s) || repr(files.at(2)).find("added a.lxs")==std::string::npos)
        throw Error("file response did not display the matching request");
    if (run("github-result","42\n403\nignored").at(2)!=files.at(2))
        throw Error("duplicate response changed completed result");
    (void)run("seed","checks");
    const auto checks=run("github-result","42\n200\n{\"check_runs\":[{\"name\":\"CI\",\"status\":\"completed\",\"conclusion\":\"success\"}]}");
    if (repr(checks.at(2)).find("CI · completed success")==std::string::npos)
        throw Error("check response rendering lost result");
    (void)run("seed","jobs");
    const auto failure=run("github-result","42\n403\nforbidden");
    if (repr(failure.at(2)).find("GitHub HTTP 403")==std::string::npos ||
        repr(failure.at(2)).find("forbidden")==std::string::npos)
        throw Error("non-success status was not shown as failure");
    (void)run("seed","list");
    const auto malformed=run("github-result","42\n2X0\nnot JSON");
    if (repr(malformed.at(2)).find("not JSON")==std::string::npos)
        throw Error("non-numeric status did not preserve diagnostic");
    (void)run("seed","files");
    (void)run("stale","");
    if (run("github-result","42\n200\n[]").at(2)!=Value("waiting"s))
        throw Error("stale repository received a response");
    std::cout << "PASS: original GitHub response routing preserves identity, stale guards and HTTP reports\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
