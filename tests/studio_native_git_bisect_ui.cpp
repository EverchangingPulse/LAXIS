// Verify bisect UI and guarded confirmation records; no mutation or command execution.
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
    (def git-bisect-head "") (def git-bisect-branch "")
    (def git-bisect-fingerprint "") (def git-bisect-good "")
    (def git-output "") (def build-action nil)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-lines","git-result-lines","git-capped?","git-shell-ok?",
                          "git-admin-begin","git-admin-current?","git-admin-confirm",
                          "git-admin-clean-guard","git-sequencer-idle-guard","git-valid-sha?","git-rebase-marker",
                          "git-bisect-reset-state","git-bisect-current?","git-bisect-state-command","git-bisect-open",
                          "git-bisect-state-result","git-bisect-active?","git-bisect-active-guard","git-bisect-action",
                          "git-bisect-good-selected","git-bisect-bad-selected"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "open") (git-bisect-open))
        ((eq? event "state") (git-bisect-state-result argument))
        ((eq? event "action") (git-bisect-action argument))
        ((eq? event "good") (git-bisect-good-selected argument))
        ((eq? event "bad") (git-bisect-bad-selected argument))
        ((eq? event "stale") (set git-admin-root "/different") (set git-admin-command "")))
      (list build-action git-admin-command git-output git-bisect-head))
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
    if (list(run("open").at(0)).at(1)!=Value("bisect-state"s))
        throw Error("opening bisect didn't request state");
    const auto start=run("state","fixture\nLAXIS-HEAD:abcdefabcdef\nLAXIS-BRANCH:refs/heads/topic\n[exit 0]");
    if (list(start.at(0)).at(1)!=Value("git-bisect-action"s) ||
        list(run("action","start").at(0)).at(2)!=Value("git-bisect-good"s))
        throw Error("inactive bisect didn't show the setup prompt");
    if (run("good","invalid").at(0)!=Value(Nil{})) throw Error("invalid good SHA accepted");
    if (list(run("good","abcd").at(0)).at(2)!=Value("git-bisect-bad"s))
        throw Error("good SHA didn't request bad SHA");
    const auto confirm=run("bad","ef01");
    if (list(confirm.at(0)).at(1)!=Value("git-admin-confirm"s) ||
        repr(confirm.at(1)).find("refs/heads/topic")==std::string::npos)
        throw Error("missing bisect start confirmation or checkout guard");
    const auto active=run("state","fixture\nLAXIS-HEAD:abcdefabcdef\nLAXIS-BISECT:aaaaeeee\n[exit 0]");
    if (list(active.at(0)).at(1)!=Value("git-bisect-action"s) ||
        repr(active.at(0)).find("Skip untestable commit")==std::string::npos)
        throw Error("active bisect didn't show available actions");
    const auto skip=run("action","skip");
    if (list(skip.at(0)).at(1)!=Value("git-admin-confirm"s) ||
        repr(skip.at(1)).find("Bisect state changed")==std::string::npos)
        throw Error("active bisect action did not guard inspected state");
    (void)run("stale");
    if (run("action","reset").at(0)!=Value(Nil{}))
        throw Error("stale bisect would have offered confirmation");
    std::cout << "PASS: original Git bisect UI preserves guarded setup, active actions and stale refusal\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
