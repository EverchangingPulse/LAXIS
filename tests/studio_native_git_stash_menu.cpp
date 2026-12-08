// Stash menus accept only synthetic data and produce inert UI records.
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
    (def git-target "fixture/quoted name")
    (def panel "Console")
    (def bottom-visible false)
    (def git-pending "")
    (def git-report-kind "history")
    (def git-report-items '(prior))
    (def git-conflict-active true)
    (def git-change-view true)
    (def git-output "")
    (def build-action nil)
    (def git-ready false)
    (def git-admin-kind "")
    (def git-admin-root "")
    (def git-admin-source "")
    (def git-admin-target "")
    (def git-admin-command "")
    (def git-admin-choices nil)
    (def git-diff-focused false)
    (def git-stash-entries nil)
    (def git-stash-selected-ref "")
    (def git-stash-selected-sha "")
    (defn git-tab-back () (set git-diff-focused false))
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (def git-deferred nil)
    )LAXIS"s;
    for (const auto* name:{"member?","sequence-all?","min","git-shell-quote","git-shell-run","git-probe",
                          "git-scan","git-discover","git-command-trim-end","git-command-terminate","git-at-root",
                          "git-read","git-stash-ref?","git-stash-entry","git-valid-sha?","git-lines","git-result-lines",
                          "git-capped?","git-shell-ok?","git-admin-begin","git-admin-current?","git-admin-read",
                          "git-stash-reset-state","git-stash-current?","git-stash-menu","git-stash-list-result"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "ready") (set git-ready true)
        (if (eq? event "change-root") (set git-target argument)
          (if (eq? event "open") (git-stash-menu argument) (git-stash-list-result argument))))
      (list build-action git-pending git-stash-entries git-output))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data) {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native Git repository result differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (run("open","stash-show").at(0)!=Value(Nil{}))
        throw Error("unverified repository opened stash selection");
    (void)run("ready","");
    const auto open=run("open","stash-show");
    if (open.at(1)!=Value("advanced-stash-list"s) || list(open.at(0)).at(0)!=Value("git-shell"s))
        throw Error("stash list request differs");
    const auto rows=run("rows","header\nstash@{1} abcdef1234 Notes α\nstash@{x} abcdef invalid\n[exit 0]");
    if (list(rows.at(0)).at(1)!=Value("git-stash-entry-selected"s) || list(rows.at(2)).size()!=1)
        throw Error("stash menu accepted malformed row or lost valid row");
    (void)run("change-root","/other");
    const auto stale=run("rows","header\nstash@{2} abcdef1234 Old result\n[exit 0]");
    if (stale.at(0)!=Value(Nil{}) || stale.at(2)!=rows.at(2))
        throw Error("stale repository result changed selection");
    (void)run("open","stash-show");
    const auto empty=run("rows","header\n[exit 0]");
    if (empty.at(0)!=Value(Nil{}) || empty.at(2)!=Value(Nil{}) ||
        empty.at(3)!=Value("No stashes in this repository."s))
        throw Error("empty stash response was not handled");
    std::cout << "PASS: original Git stash list preserves readiness, stale-root guards and valid choices\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
