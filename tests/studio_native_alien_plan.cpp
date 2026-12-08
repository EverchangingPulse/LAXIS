// Verify workspace plan validation and dependency requests with an inert Git endpoint.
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
    (load "src/lib/alien-git.lxs")
    (def git-ready true) (def git-target "/fixture") (def project "example")
    (def git-diff-focused false) (def chat-focused true) (def panel "") (def bottom-visible false)
    (def adaptive-prefer "") (def adaptive-destination "") (def git-conflict-active true)
    (def git-change-view true) (def git-report-kind "History") (def git-output "") (def build-action nil)
    (def alien-session-root "") (def alien-session-project "") (def alien-session-name "")
    (def alien-session-base "") (def alien-session-command "") (def alien-session-conflict "")
    (def alien-session-queue nil) (def alien-session-graph nil) (def alien-session-reading "")
    (def alien-session-kind "") (def alien-session-base-oid "abcd") (def alien-session-expected "")
    (def alien-session-position "") (def alien-session-tip "") (def alien-session-edits nil)
    (def alien-session-edit-ids nil) (def alien-session-paths nil) (def alien-session-file-path "")
    (def alien-session-selected nil) (def alien-session-files nil) (def alien-session-projected nil)
    (defn git-tab-back () (set git-diff-focused false) (set git-change-view false))
    (defn git-shell-run (kind command) (set build-action (list "inert" kind command)))
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    )LAXIS"s;
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read original source "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    for (const auto* name:{"git-shell-quote","git-command-trim-end","git-command-terminate","git-at-root",
                          "alien-studio-history-command","alien-studio-history-ref?","alien-studio-focus",
                          "alien-studio-output","alien-studio-save","alien-session-valid?","alien-session-reset",
                          "alien-session-start","alien-session-fail","alien-session-read","alien-session-confirm",
                          "member?","alien-session-workspace-query","alien-session-source-leases",
                          "alien-session-materialize-confirm","alien-session-source-next","alien-session-next",
                          "alien-session-parse-edit","alien-session-compose","alien-session-materialize"}) {
        source+=read(fs::path(argv[1])/(std::string(name)+".lxs"));
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "compose") (alien-session-compose (list "workspace" "main" argument)))
        ((eq? event "bad-compose") (alien-session-compose (list "workspace" "main" 42)))
        ((eq? event "next") (alien-session-next))
        ((eq? event "leases") (set build-action (alien-session-source-leases)))
        ((eq? event "source") (set alien-session-paths (list argument)) (alien-session-source-next))
        ((eq? event "bad-materialize") (alien-session-materialize (list "workspace" "main" 42 nil)))
        ((eq? event "stale") (set project "different")))
      (list build-action git-output alien-session-command alien-session-kind))
    )LAXIS";
    const auto lib=fs::path(argv[1])/"alien-git.lxs";
    const auto alien=read(lib);
    const auto deps=[&](const std::string& path)->HostLoadSource {
        if (path!="src/lib/alien-git.lxs") throw Error("unexpected dependency "+path);
        return {alien,path};
    };
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* side:{"stock","native"}) {
        const auto dest=root/side/"src/lib";
        fs::create_directories(dest);
        fs::copy_file(lib,dest/"alien-git.lxs");
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data="") {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native Alien session differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (run("bad-compose").at(0)!=Value(Nil{}))
        throw Error("invalid composition reached the workspace endpoint");
    const auto compose=run("compose","feature");
    if (list(compose.at(0)).at(1)!=Value("alien-workspace-state"s) ||
        repr(compose.at(0)).find("refs/heads/main")==std::string::npos)
        throw Error("composition did not request the expected base");
    const auto leases=list(run("leases").at(0));
    if (leases.size()!=1 || list(leases.at(0)).at(0)!=Value("main"s))
        throw Error("source lease did not preserve the checked base");
    const auto dependency=run("next");
    if (list(dependency.at(0)).at(1)!=Value("alien-gitdep"s))
        throw Error("composition did not request a dependency snapshot");
    const auto source_file=run("source","src/file.lxs");
    if (list(source_file.at(0)).at(1)!=Value("alien-source-file"s) ||
        repr(source_file.at(0)).find("src/file.lxs")==std::string::npos)
        throw Error("source plan lost the exact path");
    if (run("bad-materialize").at(0)!=Value(Nil{}))
        throw Error("invalid edits reached the workspace endpoint");
    (void)run("stale");
    if (run("source","src/file.lxs").at(0)!=Value(Nil{}))
        throw Error("stale workspace sent a source request");
    std::cout << "PASS: original Alien workspace planning preserves input gates and inert requests\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
