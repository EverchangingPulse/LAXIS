// Verify selectors and read-only snapshot requests, never executing Git.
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
    (def git-ready true)
    (def git-file "α.lxs")
    (def git-files '((" M α.lxs" "α.lxs") ("UU conflict.lxs" "conflict.lxs")))
    (def git-target "/fixture")
    (def git-diff-tab "tab-1")
    (def git-compare-kind "")
    (def git-operation-notice "")
    (def git-output "")
    (def git-partial-op "")
    (def git-partial-path "")
    (def git-partial-root "")
    (def git-partial-tab "")
    (def git-partial-hash "")
    (def git-partial-header nil)
    (def git-partial-hunks nil)
    (def git-partial-hunk nil)
    (def git-partial-selected "")
    (def git-partial-whole-command "")
    (def build-action nil)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn git-read (kind command) (set build-action (list "fixture-read" kind command)))
    (defn git-revert-file-menu () (set build-action (list "fixture-revert-menu")))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-valid-file?","git-entry-status","git-conflict-status?",
                          "git-selected-entry","git-partial-ready?","git-partial-refuse","git-partial-menu",
                          "git-partial-reset","git-partial-capture-target","git-partial-target-current?",
                          "git-partial-flags","git-partial-diff-command","git-partial-hash-expression",
                          "git-partial-snapshot-command","git-partial-start"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "menu") (git-partial-menu)
        (if (eq? event "start") (git-partial-start argument)
          (if (eq? event "file") (set git-file argument)
            (if (eq? event "compare") (set git-compare-kind argument) unit))))
      (list build-action git-operation-notice (git-partial-target-current?) git-partial-path git-partial-op))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data="") {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native partial Git target differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (list(run("menu").at(0)).at(1)!=Value("git-partial-operation"s))
        throw Error("partial menu did not offer operations for a working-tree file");
    for (const auto& operation:{"stage","unstage","revert"}) {
        const auto selected=run("start",operation);
        const auto request=list(selected.at(0));
        if (request.at(1)!=Value("partial-source"s) ||
            repr(request.at(2)).find("LAXIS-PATCH-HASH:")==std::string::npos ||
            selected.at(2)!=Value(true) || selected.at(3)!=Value("α.lxs"s) ||
            selected.at(4)!=Value(std::string(operation)))
            throw Error("partial snapshot or captured target differs");
    }
    if (run("file","conflict.lxs").at(2)!=Value(false) ||
        run("start","stage").at(0)!=Value(Nil{}))
        throw Error("conflicted selection accepted a partial operation");
    (void)run("file","α.lxs");
    (void)run("compare","branches");
    if (run("menu").at(0)!=Value(Nil{}))
        throw Error("read-only comparison accepted a partial operation");
    std::cout << "PASS: original Git partial target guards and local read-only snapshot requests match\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
