// Git result handling compares synthetic output and inert request records.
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
    (def git-files nil)
    (def git-file "")
    (def git-patch "")
    (def fixture-forwarded 0)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn git-repository-result (kind value) (set git-output "fixture repository"))
    (defn git-file-diff (path) (set build-action (list "fixture-diff" path)))
    (defn git-changes-menu () (set build-action (list "fixture-changes")))
    (defn git-stash-list-result (value) (set git-output "fixture stash"))
    (defn alien-session-result (kind value) (set fixture-forwarded (+ fixture-forwarded 1)))
    (defn git-compare-result (kind value) (set fixture-forwarded (+ fixture-forwarded 1)))
    (defn git-partial-result (kind value) (set fixture-forwarded (+ fixture-forwarded 1)))
    (defn git-admin-result (kind value) (set fixture-forwarded (+ fixture-forwarded 1)))
    (defn git-worktree-result (kind value) (set fixture-forwarded (+ fixture-forwarded 1)))
    (defn git-conflict-result (kind value) (set fixture-forwarded (+ fixture-forwarded 1)))
    (defn git-rebase-plan-result (value) (set fixture-forwarded (+ fixture-forwarded 1)))
    (defn git-bisect-state-result (value) (set fixture-forwarded (+ fixture-forwarded 1)))
    (defn git-submodule-result (value) (set fixture-forwarded (+ fixture-forwarded 1)))
    (defn github-origin-result (value) (set fixture-forwarded (+ fixture-forwarded 1)))
    (defn git-editor-watch-result (value) (set fixture-forwarded (+ fixture-forwarded 1)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-lines","git-result-lines","git-branch-ref?","git-history-choices",
                          "git-capped?","git-shell-ok?","git-valid-file?","git-decode-quoted-path","git-decode-path",
                          "git-change-entry","git-change-choices","git-patch-lines-step","git-patch-lines",
                          "git-submit","git-network","git-result"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "ready") (set git-ready true)
        (if (eq? event "network") (git-network argument)
          (do (set git-pending event) (git-result argument))))
      (list build-action git-pending git-files git-patch git-output fixture-forwarded))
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
    if (run("network","fixture").at(0)!=Value(Nil{}))
        throw Error("unverified repository produced a remote operation");
    (void)run("ready","");
    const auto request=run("network","fixture");
    if (list(request.at(0)).at(0)!=Value("git-run"s) || request.at(1)!=Value(""s))
        throw Error("verified operation did not preserve original action record");
    const auto files=run("changed-files","header\n M src/α.lxs\n[exit 0]");
    if (list(list(files.at(2)).at(0)).at(1)!=Value("src/α.lxs"s) || files.at(5)!=Value(std::int64_t{5}))
        throw Error("valid status did not populate Git changes");
    const auto capped=run("file-diff","header\n[output capped]\n[exit 0]");
    if (capped.at(3)!=Value(""s) || repr(capped.at(4)).find("incomplete output")==std::string::npos)
        throw Error("incomplete diff was not rejected");
    if (run("advanced-stash-list","local").at(4)!=Value("fixture stash"s))
        throw Error("stash list result went to the wrong handler");
    std::cout << "PASS: original Git result dispatcher preserves readiness, status parsing and incomplete diff rejection\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
