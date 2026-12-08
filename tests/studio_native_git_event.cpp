// Verify Git event and action routing with inert test endpoints; no Git, shell or network.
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
    (def git-admin-kind "stash-apply") (def git-history-ref "old")
    (def git-output "") (def git-report-kind "History") (def git-report-items '(1))
    (def git-file "example.lxs") (def git-diff-focused false) (def git-deferred true)
    (defn choose-action (title event choices) (set fixture-count (+ fixture-count 1)) (set build-action (list "choose-action" title event choices)))
    (defn git-admin-action (arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn git-admin-amend (message) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-amend" message)))
    (defn git-admin-branch-action (kind) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-branch-action" kind)))
    (defn git-admin-branch-selected (ref) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-branch-selected" ref)))
    (defn git-admin-commit-sha (sha) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-commit-sha" sha)))
    (defn git-admin-confirmed (answer) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-confirmed" answer)))
    (defn git-admin-integrate-branch (ref) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-integrate-branch" ref)))
    (defn git-admin-integration (kind) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-integration" kind)))
    (defn git-admin-name (name) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-name" name)))
    (defn git-admin-patch-action (kind) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-patch-action" kind)))
    (defn git-admin-patch-path (path) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-patch-path" path)))
    (defn git-admin-read (kind command) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-read" kind command)))
    (defn git-admin-remote-action (kind) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-remote-action" kind)))
    (defn git-admin-remote-selected (name) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-remote-selected" name)))
    (defn git-admin-tag-action (kind) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-tag-action" kind)))
    (defn git-admin-tag-selected (ref) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-tag-selected" ref)))
    (defn git-admin-upstream (ref) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-upstream" ref)))
    (defn git-admin-url (url) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-admin-url" url)))
    (defn git-bisect-action (arg) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-bisect-action" arg)))
    (defn git-bisect-bad-selected (sha) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-bisect-bad-selected" sha)))
    (defn git-bisect-good-selected (sha) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-bisect-good-selected" sha)))
    (defn git-branch-ref? (value) (set fixture-count (+ fixture-count 1)) true)
    (defn git-discover (full) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-discover" full)))
    (defn git-file-write (stage) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-file-write" stage)))
    (defn git-history-browser () (set fixture-count (+ fixture-count 1)) (set build-action (list "git-history-browser")))
    (defn git-history-file (path) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-history-file" path)))
    (defn git-history-filter-select (kind) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-history-filter-select" kind)))
    (defn git-history-filter-value-event (event arg) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-history-filter-value-event" event arg)))
    (defn git-history-page-event (arg) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-history-page-event" arg)))
    (defn git-network (form) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-network" form)))
    (defn git-partial-menu () (set fixture-count (+ fixture-count 1)) (set build-action (list "git-partial-menu")))
    (defn git-read (kind command) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-read" kind command)))
    (defn git-rebase-base-selected (base) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-rebase-base-selected" base)))
    (defn git-rebase-edit (arg) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-rebase-edit" arg)))
    (defn git-rebase-selection (arg) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-rebase-selection" arg)))
    (defn git-report-operation (op) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-report-operation" op)))
    (defn git-report-select (sha) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-report-select" sha)))
    (defn git-revert-file-menu () (set fixture-count (+ fixture-count 1)) (set build-action (list "git-revert-file-menu")))
    (defn git-shell-quote (value) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-shell-quote" value)))
    (defn git-stash-current? () (set fixture-count (+ fixture-count 1)) true)
    (defn git-stash-management () (set fixture-count (+ fixture-count 1)) (set build-action (list "git-stash-management")))
    (defn git-stash-management-action (arg) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-stash-management-action" arg)))
    (defn git-stash-menu (kind) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-stash-menu" kind)))
    (defn git-stash-path-selected (path) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-stash-path-selected" path)))
    (defn git-stash-save-menu () (set fixture-count (+ fixture-count 1)) (set build-action (list "git-stash-save-menu")))
    (defn git-stash-save-message (message) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-stash-save-message" message)))
    (defn git-stash-save-mode (mode) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-stash-save-mode" mode)))
    (defn git-stash-selection (operation ref) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-stash-selection" operation ref)))
    (defn git-submit (form) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-submit" form)))
    (defn git-submodule-action (arg) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-submodule-action" arg)))
    (defn git-submodule-add-path (path) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-submodule-add-path" path)))
    (defn git-submodule-selected (path) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-submodule-selected" path)))
    (defn git-submodule-url (url) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-submodule-url" url)))
    (defn git-tab-back () (set fixture-count (+ fixture-count 1)) (set build-action (list "git-tab-back")))
    (defn git-valid-file? (path) (set fixture-count (+ fixture-count 1)) true)
    (defn git-worktree-action (arg) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-worktree-action" arg)))
    (defn git-worktree-branch (name) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-worktree-branch" name)))
    (defn git-worktree-directory (name) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-worktree-directory" name)))
    (defn git-worktree-selected (path) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-worktree-selected" path)))
    (defn git-write (command) (set fixture-count (+ fixture-count 1)) (set build-action (list "git-write" command)))
    (defn github-event (event arg) (set fixture-count (+ fixture-count 1)) (if (eq? event "github-result") (set build-action (list "github-event" event arg)) unit))
    (defn prompt-action (title hint event initial) (set fixture-count (+ fixture-count 1)) (set build-action (list "prompt-action" title hint event initial)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-advanced-menu","git-admin-event","git-action"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "fixture-action") (git-action argument))
        (true (git-admin-event event argument)))
      (list build-action git-history-ref git-report-kind git-report-items))
    )LAXIS";
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},{});
    std::ifstream event_input(fs::path(argv[1])/"git-admin-event.lxs");
    std::string changed(std::istreambuf_iterator<char>{event_input},{});
    const auto close=changed.find("git-report-close");
    if (close==std::string::npos) throw Error("missing original event definition");
    changed.replace(close,std::string("git-report-close").size(),"git-report-close-changed");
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
    (void)target("github-result","synthetic","github-event");
    (void)target("git-worktree-selected","/fixture","git-worktree-selected");
    (void)target("git-submodule-selected","deps/library","git-submodule-selected");
    (void)target("git-history-filter-value-author","Author","git-history-filter-value-event");
    const auto stash=target("git-stash-entry-selected","stash@{0}","git-stash-selection");
    if (list(stash.at(0)).at(1)!=Value("apply"s)) throw Error("stash route lost its action");
    if (run("git-history-browser-ref","HEAD").at(1)!=Value("HEAD"s))
        throw Error("history branch route lost state");
    const auto closed=run("git-report-close","");
    if (closed.at(2)!=Value(""s) || closed.at(3)!=Value(Nil{}))
        throw Error("close did not clear report state");
    if (run("unregistered-event","").at(0)!=Value(Nil{})) throw Error("unregistered event produced an action");
    (void)target("fixture-action","stage","git-file-write");
    (void)target("fixture-action","advanced","choose-action");
    std::cout << "PASS: original Git event and action routing preserves targets and state boundaries\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
