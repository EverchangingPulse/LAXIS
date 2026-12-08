// Check original whole-file revert confirmation with inert action records only.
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
    (def git-patch "")
    (def git-change-view true)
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
    (defn git-file-fingerprint-command (path) (set git-output (text+ "fixture fingerprint " path)) git-output)
    (defn git-at-root (command) (set git-output "fixture root") (text+ "fixture " command))
    (defn git-shell-run (kind command) (set build-action (list "inert" kind command)))
    (defn git-partial-load (value) (set git-output "fixture partial source"))
    (defn git-partial-start (op) (set git-output "fixture start"))
    (defn git-partial-pick-hunk (id) (set git-output "fixture hunk"))
    (defn git-partial-select (id) (set git-output "fixture selection"))
    (defn git-partial-apply () (set git-output "fixture apply"))
    )LAXIS"s;
    for (const auto* name:{"member?","sequence-all?","git-shell-quote","git-valid-file?","git-entry-status",
                          "git-conflict-status?","git-selected-entry","git-partial-ready?","git-partial-refuse",
                          "git-partial-menu","git-partial-reset","git-partial-capture-target","git-partial-target-current?",
                          "git-partial-hash-expression","git-lines","git-result-lines","git-capped?","git-shell-ok?",
                          "git-valid-sha?","git-partial-parse-hash","git-partial-guard","git-revert-file-start",
                          "git-revert-file-confirmation","git-revert-file-apply","git-partial-result","git-partial-command"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "file") (set git-file argument)
        (if (member? event '("partial-source" "partial-whole-source" "file-mutation"))
          (git-partial-result event argument)
          (git-partial-command event argument)))
      (list build-action git-operation-notice git-partial-op git-partial-hash git-output))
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
    if (run("git-revert-file-operation","clean").at(0)!=Value(Nil{}))
        throw Error("tracked file should not offer untracked cleanup");
    const auto request=run("git-revert-file-operation","worktree");
    if (list(request.at(0)).at(1)!=Value("partial-whole-source"s))
        throw Error("revert should start with an inert snapshot request");
    if (run("partial-whole-source","header\n[exit 0]").at(0)!=Value(Nil{}))
        throw Error("missing snapshot hash offered confirmation");
    const std::string hash="0123456789abcdef0123456789abcdef01234567";
    const auto prompt=run("partial-whole-source","header\nLAXIS-PATCH-HASH:"+hash+"\n[exit 0]");
    if (list(prompt.at(0)).at(1)!=Value("git-revert-file-confirm"s) || prompt.at(3)!=Value(hash))
        throw Error("verified snapshot did not lead to an explicit confirmation");
    const auto cancelled=run("git-revert-file-confirm","no");
    if (cancelled.at(0)!=Value(Nil{}) || cancelled.at(2)!=Value(""s) || cancelled.at(3)!=Value(""s))
        throw Error("cancel did not clear the pending revert");
    const auto failure=run("file-mutation","header\n[exit 2]");
    if (failure.at(1)!=Value("Git operation failed. Inspect the error below."s))
        throw Error("mutation result did not preserve original failure message");
    std::cout << "PASS: original Git revert snapshot refusal, confirmation and cancel state match\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
