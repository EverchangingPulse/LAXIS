// Verify GitHub panel entry list and detail models from local JSON; no network or other service calls.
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
    for (const auto* name:{"member?","git-admin-current?","github-current?","github-menu",
                          "github-api","github-endpoint","github-list","github-positive-id?",
                          "github-json-char","github-json-space","github-json-string-read","github-json-number-read",
                          "github-json-literal","github-json-field-read","github-json-collection","github-json-value",
                          "github-json-parse","github-json-tag?","github-json-field","github-json-items",
                          "github-object-id","github-text","github-limit","github-entry","github-list-result",
                          "github-select-entry","github-detail-result"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "mode") (set github-mode argument) (set github-page 1))
        ((eq? event "entries") (github-list-result (github-json-parse argument)))
        ((eq? event "select") (github-select-entry argument))
        ((eq? event "detail") (github-detail-result (github-json-parse argument)))
        ((eq? event "limit") (set git-output (github-limit argument 2))))
      (list build-action github-selected github-head git-output))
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
    (void)run("mode","issues");
    const auto list_model=run("entries",R"JSON([{"number":12,"title":"Bug"},{"number":13,"title":"Pull","pull_request":{}},{"number":0,"title":"Invalid"}])JSON");
    const auto selector=list(list_model.at(0));
    const auto options=list(selector.at(2));
    if (selector.at(1)!=Value("github-selected"s) || options.size()!=2 ||
        list(options.at(0)).at(1)!=Value("12"s) || list(options.at(1)).at(1)!=Value("!menu"s))
        throw Error("issue options retained pull request or invalid number");
    if (run("select","13").at(0)!=Value(Nil{})) throw Error("unlisted entry produced request data");
    const auto issue=run("select","12");
    if (list(issue.at(0)).at(2)!=Value("/repos/acme/demo/issues/12"s))
        throw Error("known entry did not produce detail request data");
    (void)run("mode","pulls");
    (void)run("entries",R"JSON([{"number":7,"title":"Change"}])JSON");
    (void)run("select","7");
    const auto detail=run("detail",R"JSON({"title":"Change","state":"open","body":"body","head":{"sha":"abcd","ref":"topic"},"base":{"ref":"main"}})JSON");
    if (detail.at(2)!=Value("abcd"s) || list(detail.at(0)).at(1)!=Value("github-detail-action"s) ||
        repr(detail.at(3)).find("topic → main")==std::string::npos)
        throw Error("pull request details lost inspected head or displayed refs");
    if (run("limit","αβγ").at(3)!=Value("αβ…"s)) throw Error("title limit split Unicode text");
    std::string full="[";
    for (int i=1;i<=20;++i) {
        if (i>1) full+=',';
        full+="{\"number\":"+std::to_string(i)+",\"title\":\"item\"}";
    }
    full+=']';
    if (repr(run("entries",full).at(0)).find("!next")==std::string::npos)
        throw Error("full result page omitted next-page choice");
    if (repr(run("select","!next").at(0)).find("page=2")==std::string::npos)
        throw Error("next-page choice did not update local request data");
    std::cout << "PASS: original GitHub entries preserve filtering, navigation and detail display\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
