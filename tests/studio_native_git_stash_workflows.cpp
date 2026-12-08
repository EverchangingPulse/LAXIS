// Stash workflows compare guarded inert actions, never executing them.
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
    (def git-ready true)
    (def git-file "tracked.lxs")
    (def git-admin-description "")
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
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (def git-deferred nil)
    )LAXIS"s;
    for (const auto* name:{"member?","sequence-all?","min","git-shell-quote","git-shell-run","git-probe",
                          "git-scan","git-discover","git-command-trim-end","git-command-terminate","git-at-root",
                          "git-read","git-stash-ref?","git-stash-entry","git-valid-sha?","git-valid-file?","git-lines",
                          "git-result-lines","git-capped?","git-shell-ok?","git-admin-begin","git-admin-current?",
                          "git-admin-read","git-stash-reset-state","git-stash-current?","git-stash-menu",
                          "git-stash-list-result","git-admin-confirm","git-admin-clean-guard","git-sequencer-idle-guard",
                          "git-stash-guard","git-stash-selection","git-stash-path-selected","git-stash-save-menu",
                          "git-stash-save-mode","git-stash-save-message","git-stash-management-action"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "rows") (git-stash-list-result argument)
        (if (eq? event "menu") (git-stash-management-action argument)
          (if (eq? event "path") (git-stash-path-selected argument)
            (if (eq? event "save-mode") (git-stash-save-mode argument)
              (if (eq? event "save-message") (git-stash-save-message argument)
                (git-stash-selection event argument))))))
      (list build-action git-admin-kind git-admin-command git-stash-selected-ref git-output))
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
    const std::string rows="header\nstash@{1} abcdef1234 Notes α\n[exit 0]";
    (void)run("menu","stash-pop");
    (void)run("rows",rows);
    if (run("pop","stash@{9}").at(0)!=Value(Nil{}))
        throw Error("expired stash did not fail closed");
    const auto pop=run("pop","stash@{1}");
    if (list(pop.at(0)).at(1)!=Value("git-admin-confirm"s) ||
        repr(pop.at(2)).find("Stash list changed.")==std::string::npos ||
        pop.at(3)!=Value("stash@{1}"s))
        throw Error("stash pop did not preserve confirmation with identity guard");
    (void)run("menu","stash-file");
    (void)run("rows",rows);
    if (list(run("file","stash@{1}").at(0)).at(2)!=Value("git-stash-path"s) ||
        run("path","../outside").at(0)!=Value(Nil{}) ||
        list(run("path","tracked.lxs").at(0)).at(1)!=Value("git-admin-confirm"s))
        throw Error("tracked stash path handling differs");
    (void)run("menu","stash-save");
    if (list(run("save-mode","staged").at(0)).at(2)!=Value("git-stash-save-message"s))
        throw Error("stash naming prompt differs");
    const auto save=run("save-message","Notes α");
    if (list(save.at(0)).at(1)!=Value("git-admin-confirm"s) ||
        repr(save.at(2)).find("--staged")==std::string::npos)
        throw Error("saving a stash did not remain gated by confirmation");
    std::cout << "PASS: original Git stash workflows preserve confirmation, tracked-path and identity gates\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
