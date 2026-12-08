// Compare workflow preserves original state and inert diff requests.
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
    (def project "demo")
    (def git-target "/fixture")
    (def git-ready true)
    (def git-change-view false)
    (def git-files-visible true)
    (def git-patch "")
    (def git-file "")
    (def git-files nil)
    (def pending "")
    (def fixture-tab-count 0)
    (def build-action nil)
    (def git-compare-kind "files")
    (def git-compare-left "")
    (def git-compare-right "")
    (def git-compare-options nil)
    (def git-output "")
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-read (kind command) (set pending kind) (set build-action (list "fixture-read" kind command)))
    (defn git-tab-new () (set fixture-tab-count (+ fixture-tab-count 1)))
    )LAXIS"s;
    for (const auto* name:{"member?","sequence-all?","ps-unique","git-shell-quote","git-lines","git-result-lines",
                          "git-branch-ref?","git-history-choices","git-valid-file?","git-valid-sha?",
                          "git-decode-quoted-path","git-decode-path","git-compare-choice-list","git-compare-pick",
                          "git-compare-valid?","git-compare-select","git-compare-revision-args","git-compare-status-entry",
                          "git-capped?","git-shell-ok?","git-diff-flags","git-compare-menu","git-compare-start","git-compare-refresh","git-compare-path",
                          "git-compare-result","git-compare-command","git-show-commit"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "show") (git-show-commit argument)
        (if (eq? event "path") (git-compare-path argument)
          (if (member? event '("compare-options" "compare-files")) (git-compare-result event argument)
            (git-compare-command event argument))))
      (list pending build-action git-output git-compare-left git-compare-right git-file git-files fixture-tab-count))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data) {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native Git path result differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (list(run("git-compare","").at(1)).at(1)!=Value("git-compare-kind"s))
        throw Error("comparison menu did not offer original choices");
    const auto files=run("git-compare-kind","files");
    if (files.at(0)!=Value("compare-options"s) || files.at(7)!=Value(std::int64_t{1}))
        throw Error("file comparison did not open a tab and request choices");
    (void)run("compare-options","header\nfile α\nfile β\n[exit 0]");
    (void)run("git-compare-before","file α");
    const auto compared=run("git-compare-after","file β");
    if (compared.at(0)!=Value("compare-diff"s) || compared.at(5)!=Value("file β"s) ||
        repr(list(compared.at(1)).at(2)).find("--no-index")==std::string::npos)
        throw Error("file comparison did not preserve the no-index request");
    if (run("path","../outside").at(1)!=Value(Nil{}))
        throw Error("comparison did not reject traversal");
    (void)run("git-compare-kind","branches");
    (void)run("git-compare-before","refs/heads/main");
    const auto revisions=run("git-compare-after","refs/heads/topic");
    if (revisions.at(0)!=Value("compare-files"s) ||
        repr(list(revisions.at(1)).at(2)).find("refs/heads/topic^{commit}")==std::string::npos)
        throw Error("branch comparison did not build verified revision arguments");
    const auto changed=run("compare-files","header\nM\tfile α\n[exit 0]");
    if (list(list(changed.at(6)).at(0)).at(1)!=Value("file α"s))
        throw Error("comparison results lost the changed path");
    if (run("show","not-a-sha").at(1)!=Value(Nil{}) ||
        run("show","abcdef1").at(0)!=Value("display"s))
        throw Error("commit display SHA validation differs");
    std::cout << "PASS: original Git comparison requests, result routing and guards match\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
