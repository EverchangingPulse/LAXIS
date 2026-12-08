// Verify response routing and travel confirmation with local data with an inert Git endpoint.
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
    (load "src/lib/sequence.lxs")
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
    (def chat-working false) (def chat-shell true) (def chat-attachment-label "")
    (defn git-read (kind command) (set build-action (list "inert" kind command)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn chat-command (event arg) (set build-action (list "inert chat" event arg)))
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
                          "alien-session-materialize-confirm","alien-session-source-next","alien-session-order","alien-session-next",
                          "alien-session-parse-edit","alien-session-compose","alien-session-materialize","git-lines","git-result-lines",
                          "git-capped?","git-shell-ok?","git-valid-sha?","alien-session-travel","alien-session-result",
                          "alien-session-ai","alien-session-event","alien-studio-command"}) {
        source+=read(fs::path(argv[1])/(std::string(name)+".lxs"));
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "seed") (alien-session-start "workspace" argument "refs/heads/main"))
        ((eq? event "travel-result") (alien-session-result "alien-travel-state" argument))
        ((eq? event "gitdep-result") (alien-session-result "alien-gitdep" argument))
        ((eq? event "workspace-result") (alien-session-result "alien-workspace-state" argument))
        ((eq? event "stale") (set project "different"))
        (true (alien-studio-command event argument)))
      (list build-action git-output alien-session-command alien-session-kind))
    )LAXIS";
    const auto lib=fs::path(argv[1])/"alien-git.lxs";
    const auto alien=read(lib);
    const auto seq=read(fs::path(argv[1])/"sequence.lxs");
    const auto deps=[&](const std::string& path)->HostLoadSource {
        if (path=="src/lib/sequence.lxs") return {seq,path};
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
        fs::copy_file(fs::path(argv[1])/"sequence.lxs",dest/"sequence.lxs");
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data="") {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native Alien session differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (list(run("alien-menu").at(0)).at(1)!=Value("alien-choice"s))
        throw Error("Alien menu did not preserve its event key");
    const auto open=run("alien-undo","workspace");
    if (list(open.at(0)).at(1)!=Value("alien-travel-state"s))
        throw Error("undo did not request a checked travel state");
    const auto invalid=run("travel-result","fixture\nabcg\n[exit 0]");
    if (invalid.at(0)!=Value(Nil{}) || repr(invalid.at(1)).find("Invalid transaction state")==std::string::npos)
        throw Error("invalid travel response did not fail before confirmation");
    (void)run("alien-redo","workspace");
    const auto valid=run("travel-result","fixture\nabcd\nabsent\nbcde\ncdef\nabsent\ndefa\nefab\n[exit 0]");
    if (list(valid.at(0)).at(1)!=Value("alien-confirm"s) ||
        repr(valid.at(0)).find("Redo workspace")==std::string::npos)
        throw Error("valid travel response did not open an explicit confirmation");
    const auto cancelled=run("alien-confirm","no");
    if (cancelled.at(0)!=Value(Nil{}) || cancelled.at(2)!=Value(""s))
        throw Error("cancel did not clear the pending confirmation");
    const auto compose=[&](const std::string& request) {
        (void)run("alien-compose",request);
        const auto snapshot=run("workspace-result","fixture\nabsent\nabsent\nabsent\nabcd\n[exit 0]");
        if (repr(snapshot.at(0)).find("--format=%ct")==std::string::npos)
            throw Error("dependency query did not request the pinned commit timestamp");
        (void)run("gitdep-result","fixture\nabcd\n900\n(depends)\n[exit 0]");
    };
    const auto confirm=[&](const List& result,const std::string& order) {
        const auto action=list(result.at(0));
        if (action.at(0)!=Value(order) || action.at(1)!=Value("alien-confirm"s))
            throw Error("unexpected compose order: "+repr(result.at(0)));
        (void)run("alien-confirm","no");
    };
    compose(R"(("workspace" "main" "newer" "older" "equal"))");
    (void)run("gitdep-result","fixture\nacde\n200\n(depends)\n[exit 0]");
    (void)run("gitdep-result","fixture\nbcde\n100\n(depends)\n[exit 0]");
    confirm(run("gitdep-result","fixture\ncdef\n100\n(depends)\n[exit 0]"),
            "Compose workspace from (\"main\" \"older\" \"equal\" \"newer\")?");
    compose(R"(("workspace" "main" "older" "newer" "child"))");
    (void)run("gitdep-result","fixture\nbcde\n100\n(depends)\n[exit 0]");
    (void)run("gitdep-result","fixture\nacde\n200\n(depends)\n[exit 0]");
    confirm(run("gitdep-result","fixture\ncdef\n50\n(depends \"newer\" \"older\")\n[exit 0]"),
            "Compose workspace from (\"main\" \"newer\" \"older\" \"child\")?");
    compose(R"(("workspace" "main" "other"))");
    const auto bad_time=run("gitdep-result","fixture\nbcde\nnot-a-time\n(depends)\n[exit 0]");
    if (bad_time.at(0)!=Value(Nil{})) throw Error("invalid timestamp reached confirmation");
    (void)run("seed","compose");
    (void)run("stale");
    const auto stale=run("gitdep-result","fixture\nabcd\n(depends)\n[exit 0]");
    if (stale.at(0)!=Value(Nil{}) || repr(stale.at(1)).find("operation discarded")==std::string::npos)
        throw Error("stale dependency response was not discarded");
    std::cout << "PASS: original Alien result and event routes preserve validation and travel confirmation\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
