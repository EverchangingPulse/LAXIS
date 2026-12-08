// Verify history and session invariants with an inert Git endpoint.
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
    (def alien-session-kind "")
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
                          "alien-session-start","alien-session-fail","alien-session-read","alien-session-confirm"}) {
        source+=read(fs::path(argv[1])/(std::string(name)+".lxs"));
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "save") (alien-studio-save argument))
        ((eq? event "start") (alien-session-start "example" "compose" "base"))
        ((eq? event "read") (alien-session-read "snapshot" argument))
        ((eq? event "confirm") (alien-session-confirm "Review" argument))
        ((eq? event "stale") (set project "different"))
        ((eq? event "ref") (set git-output (alien-studio-history-ref? argument))))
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
    if (run("ref","refs/alien/history/demo").at(1)!=Value(true) ||
        run("ref","refs/heads/main").at(1)!=Value(false))
        throw Error("history reference was not restricted to its namespace");
    const auto invalid=run("save","(history ((A f nil (MISSING) (absent) (present 1))))");
    if (invalid.at(0)!=Value(Nil{}) || repr(invalid.at(1)).find("Invalid history")==std::string::npos)
        throw Error("invalid history produced a write record");
    const auto saved=run("save","(history ((A f nil nil (absent) (present (defn f () 1)))))");
    if (list(saved.at(0)).at(1)!=Value("display"s) ||
        repr(saved.at(0)).find("refs/alien/history/")==std::string::npos)
        throw Error("valid history did not produce the inert original record");
    (void)run("start");
    if (list(run("read","test fixture only").at(0)).at(1)!=Value("snapshot"s))
        throw Error("current session failed to route read");
    const auto confirmation=run("confirm","untouched");
    if (list(confirmation.at(0)).at(1)!=Value("alien-confirm"s) || confirmation.at(2)!=Value("untouched"s))
        throw Error("local workspace action did not remain behind confirmation");
    (void)run("stale");
    const auto stale=run("read","test fixture only");
    if (stale.at(0)!=Value(Nil{}) || stale.at(2)!=Value(""s) || stale.at(3)!=Value(""s))
        throw Error("stale session did not clear pending state");
    std::cout << "PASS: original Alien history and session guards preserve validation and stale refusal\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
