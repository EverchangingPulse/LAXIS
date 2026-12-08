// Verify Git history filtering and reports from local input, without executing Git or shell.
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
    (load "src/lib/math.lxs")
    (def git-ready true) (def git-target "/fixture") (def git-admin-root "/fixture")
    (def git-admin-kind "") (def git-admin-command "")
    (def git-admin-source "") (def git-admin-target "") (def git-admin-description "") (def git-admin-choices nil)
    (def git-output "") (def build-action nil)
    (def git-history-mode "history") (def git-history-page 0) (def git-history-more false)
    (def git-history-ref "all") (def git-history-filter "") (def git-history-filter-value "")
    (def git-report-items nil) (def git-report-kind "History")
    (def git-compare-kind "") (def git-compare-left "") (def fixture-switches 0)
    (defn git-tab-new () (set fixture-switches (+ fixture-switches 1)))
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    (defn git-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-valid-file?","git-valid-sha?","git-lines","git-result-lines",
                          "git-admin-begin","git-admin-current?","git-admin-confirm","git-admin-clean-guard",
                          "git-admin-commit-sha","git-show-commit","git-compare-start","git-report-commit",
                          "git-history-page-size","git-history-page-options","git-history-browser-command",
                          "git-history-file-command","git-reflog-command","git-history-load-page","git-history-browser",
                          "git-history-search","git-history-filter-select","git-history-filter-value-event","git-history-file",
                          "git-report-entries","git-report-page-step","git-report-page-result","git-reflog-browser",
                          "git-report-select","git-report-operation","git-admin-divergence"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "search") (git-history-search))
        ((eq? event "filter") (git-history-filter-select argument))
        ((eq? event "git-history-filter-value-author") (git-history-filter-value-event event argument))
        ((eq? event "file") (git-history-file argument))
        ((eq? event "reflog") (git-reflog-browser))
        ((eq? event "divergence") (git-admin-divergence))
        ((eq? event "rows") (git-report-page-result argument))
        ((eq? event "select") (git-report-select argument))
        ((eq? event "operation") (git-report-operation argument)))
      (list build-action git-history-more git-report-items git-output))
    )LAXIS";
    const auto lib=fs::path(argv[1])/"sequence.lxs";
    std::ifstream seq(lib);
    if (!seq) throw Error("cannot read original Sequence module");
    const std::string sequence(std::istreambuf_iterator<char>{seq},{});
    std::ifstream math_input(fs::path(argv[1])/"math.lxs");
    if (!math_input) throw Error("cannot read original Math module");
    const std::string math(std::istreambuf_iterator<char>{math_input},{});
    const auto deps=[&](const std::string& path)->HostLoadSource {
        if (path=="src/lib/math.lxs") return {math,path};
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
        fs::copy_file(fs::path(argv[1])/"math.lxs",dest/"math.lxs");
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data="") {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native admin UI differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (list(run("search","").at(0)).at(1)!=Value("git-history-filter"s))
        throw Error("history search menu differs");
    if (list(run("filter","author").at(0)).at(2)!=Value("git-history-filter-value-author"s) ||
        repr(run("git-history-filter-value-author","Author α").at(0)).find("Author α")==std::string::npos)
        throw Error("author filter failed to populate request model");
    if (run("file","../outside").at(0)!=Value(Nil{}) ||
        repr(run("file","file.lxs").at(0)).find("--follow")==std::string::npos)
        throw Error("file filtering failed path validation");
    if (list(run("reflog","").at(0)).at(1)!=Value("reflog-browser"s) ||
        list(run("divergence","").at(0)).at(1)!=Value("divergence-browser"s))
        throw Error("reflog/divergence did not route to original records");
    std::string rows="fixture\nGraph label\n";
    for (int i=0;i<51;++i)
        rows+="LAXIS-COMMIT:abcd"+std::to_string(i)+" row\n";
    rows+="[exit 0]";
    const auto parsed=run("rows",rows);
    if (parsed.at(1)!=Value(true) || list(parsed.at(2)).size()!=51 ||
        list(list(parsed.at(2)).at(1)).at(1)!=Value("abcd0"s))
        throw Error("history pages did not preserve graph label and exact commit count");
    if (run("select","aaaa").at(0)!=Value(Nil{}) ||
        list(run("select","abcd0").at(0)).at(1)!=Value("git-report-operation"s))
        throw Error("report accepted wrong commit selection");
    if (list(run("operation","show").at(0)).at(1)!=Value("display"s))
        throw Error("selected commit did not produce inert inspection command");
    std::cout << "PASS: original Git history reports preserve filtering, pagination and selected commit gates\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
