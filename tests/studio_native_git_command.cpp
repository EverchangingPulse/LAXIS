// Verify top-level Git routing with inert test endpoints; no Git, shell or network.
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
    (def fixture-count 0) (def build-action nil)
    (def panel "") (def bottom-visible false) (def changes-output "") (def git-ready true)
    (def git-target "/fixture") (def git-file "example.lxs") (def git-files nil) (def git-patch "")
    (def git-change-view false) (def git-deferred true) (def git-target-path "ide/fixture-git-target.lxd")
    (def git-output "") (def git-auto-refresh false) (def git-watch-notice "")
    (def git-diff-focused false) (def git-file-filter "all") (def git-files-visible true)
    (def git-diff-style "unified") (def git-compare-kind "") (def git-diff-mode "combined")
    (defn alien-studio-command (event arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn git-action (arg) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-action" arg)))
    (defn git-actions () (set fixture-count (+ fixture-count 1)) (set build-action (list "git-actions")))
    (defn git-admin-action (arg) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-action" arg)))
    (defn git-admin-event (event arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn git-admin-reset () (set fixture-count (+ fixture-count 1)) unit)
    (defn git-advanced-menu () (set fixture-count (+ fixture-count 1)) (set build-action (list "git-advanced-menu")))
    (defn git-changes-menu () (set fixture-count (+ fixture-count 1)) (set build-action (list "git-changes-menu")))
    (defn git-compare-command (event arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn git-conflict-event (event arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn git-discover (full) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-discover" full)))
    (defn git-editor-event (event arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn git-editor-reset () (set fixture-count (+ fixture-count 1)) unit)
    (defn git-editor-watch-result (value) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-editor-watch-result" value)))
    (defn git-file-diff (path) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-file-diff" path)))
    (defn git-history (ref) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-history" ref)))
    (defn git-history-menu () (set fixture-count (+ fixture-count 1)) (set build-action (list "git-history-menu")))
    (defn git-partial-command (event arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn git-read (kind command) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-read" kind command)))
    (defn git-result (value) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-result" value)))
    (defn git-select-target (target) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-select-target" target)))
    (defn git-show-commit (sha) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-show-commit" sha)))
    (defn git-stash-selection (operation ref) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-stash-selection" operation ref)))
    (defn git-status-command () (set fixture-count (+ fixture-count 1)) "fixture status")
    (defn git-submit (form) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-submit" form)))
    (defn git-tab-command (event arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn git-tab-new () (set fixture-count (+ fixture-count 1)) unit)
    (defn git-tabs-clear () (set fixture-count (+ fixture-count 1)) unit)
    (defn git-watch-result (value) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-watch-result" value)))
    (defn git-write (command) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-write" command)))
    (defn prompt-action (title hint event initial) (set fixture-count (+ fixture-count 1)) (set build-action (list "prompt-action" title hint event initial)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-command"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (git-command event argument)
      (list build-action panel git-file-filter git-diff-style))
    )LAXIS";
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},{});
    std::ifstream event_input(fs::path(argv[1])/"git-command.lxs");
    std::string changed(std::istreambuf_iterator<char>{event_input},{});
    const auto close=changed.find("git-auto-toggle");
    if (close==std::string::npos) throw Error("missing original event definition");
    changed.replace(close,std::string("git-auto-toggle").size(),"git-auto-toggle-changed");
    bool refused=false;
    try { (void)laxis::aot::compile_file("<entry>",{changed,"ide/studio.lxs"},{}); }
    catch (const Error& e) { refused=std::string(e.what()).find("requires a named definition")!=std::string::npos; }
    if (!refused) throw Error("altered oversized event definition was not refused");

    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    fs::create_directories(root/"stock");
    fs::create_directories(root/"native");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data="") {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native admin UI differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto target=[&](const std::string& event,const std::string& argument,const std::string& expected) {
        const auto result=run(event,argument);
        if (list(result.at(0)).at(0)!=Value(expected)) throw Error("wrong route for "+event);
        return result;
    };
    const auto visible=target("show-git","","git-read");
    if (visible.at(1)!=Value("Git"s) || list(visible.at(0)).at(2)!=Value("fixture status"s))
        throw Error("show Git did not preserve the status request");
    if (run("show-diffs","").at(1)!=Value("Changes"s))
        throw Error("show changes did not select the Changes panel");
    if (run("git-file-filter","staged").at(2)!=Value("staged"s) ||
        run("git-file-filter","invalid").at(2)!=Value("staged"s))
        throw Error("file filter accepted an unknown mode");
    if (run("git-diff-style","split").at(3)!=Value("split"s) ||
        run("git-diff-style","invalid").at(3)!=Value("split"s))
        throw Error("diff style accepted an unknown mode");
    (void)target("git-repo-choice","manual","prompt-action");
    (void)target("git-watch-result","fixture","git-editor-watch-result");
    (void)target("git-result","fixture","git-result");
    if (run("git-stage-all-confirm","no").at(0)!=Value(Nil{}))
        throw Error("cancelled staging produced a write");
    (void)target("git-choice","clone","prompt-action");
    if (run("event-not-registered","").at(0)!=Value(Nil{}))
        throw Error("unregistered event produced an action");
    std::cout << "PASS: original Git dispatcher preserves UI routing, filter validation and cancellation\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
