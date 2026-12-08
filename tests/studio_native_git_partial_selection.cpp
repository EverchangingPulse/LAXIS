// Git partial selection uses synthetic patch data and never applies it.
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
    (def git-partial-op "revert")
    (def git-partial-hash "0123456789abcdef0123456789abcdef01234567")
    (def git-partial-header '("diff --git a/file b/file" "--- a/file" "+++ b/file"))
    (def git-partial-hunks '(("@@ -1 +1 @@" "-α" "+β")))
    (def git-partial-hunk nil)
    (def git-partial-selected "")
    (def git-file "file")
    (def git-operation-notice "")
    (def git-output "")
    (def build-action nil)
    (def fixture-current true)
    (def fixture-checks 0)
    (defn git-partial-target-current? ()
      (set fixture-checks (+ fixture-checks 1))
      fixture-current)
    (def fixture-effects 0)
    (defn git-partial-diff-command ()
      (set fixture-effects (+ fixture-effects 1)) "fixture snapshot command")
    (defn git-at-root (command)
      (set fixture-effects (+ fixture-effects 1)) (text+ "fixture root: " command))
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn git-shell-run (kind command) (set build-action (list "fixture-action" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-join-lines","git-partial-changed-line?",
                          "git-partial-hash-expression","git-partial-find-number","git-partial-pick-hunk",
                          "git-partial-transform-line","git-partial-line-header","git-partial-build-patch",
                          "git-partial-select","git-partial-guard","git-partial-apply"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "mode") (set git-partial-op argument)
        (if (eq? event "pick") (git-partial-pick-hunk argument)
          (if (eq? event "stale") (set fixture-current false) (git-partial-select argument))))
      (list build-action git-operation-notice git-partial-selected git-output))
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
        if (old!=now) throw Error("native partial Git target differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto pick=run("pick","0");
    if (list(pick.at(0)).at(1)!=Value("git-partial-line-selected"s) ||
        list(list(pick.at(0)).at(2)).size()!=3)
        throw Error("hunk did not offer full and individual changed-line choices");
    const auto revert=run("select","1");
    if (list(revert.at(0)).at(1)!=Value("git-partial-confirm"s) ||
        revert.at(2)!=Value("diff --git a/file b/file\n--- a/file\n+++ b/file\n@@ -1 +1 @@\n α\n+β\n"s))
        throw Error("line revert lost original patch selection or confirmation");
    (void)run("mode","stage");
    const auto stage=run("select","hunk");
    const auto action=list(stage.at(0));
    if (action.at(0)!=Value("fixture-action"s) || action.at(1)!=Value("file-mutation"s) ||
        repr(action.at(2)).find("Changes no longer match")==std::string::npos ||
        repr(action.at(2)).find("--check -")==std::string::npos)
        throw Error("stage record lost original snapshot and validation gates");
    (void)run("stale");
    if (run("select","hunk").at(0)!=Value(Nil{}))
        throw Error("stale selection issued a mutation record");
    std::cout << "PASS: original Git partial selection preserves patch text, confirmation and snapshot guards\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
