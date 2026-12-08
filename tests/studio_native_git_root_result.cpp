// Git repository results use local data and inert action records.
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
    (def git-deferred nil)
    (def git-file "previous")
    (def git-files nil)
    (def git-patch "")
    (def git-diff-tab "")
    (def git-diff-tabs nil)
    (def git-diff-focused false)
    (def git-target-path "ide/fixture-git-target.lxd")
    (def reset-count 0)
    (defn git-editor-reset () (set reset-count (+ reset-count 1)))
    (defn git-admin-reset () (set reset-count (+ reset-count 1)))
    (defn git-tabs-clear () (set reset-count (+ reset-count 1)))
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    )LAXIS"s;
    for (const auto* name:{"member?","ps-unique","git-shell-quote","git-shell-run","git-probe",
                          "git-scan","git-discover","git-command-trim-end","git-command-terminate",
                          "git-at-root","git-status-command","git-read","git-lines","git-result-lines",
                          "git-capped?","git-shell-ok?","git-roots","git-accept-root",
                          "git-repository-choices","git-repository-result"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (git-repository-result event argument)
      (list build-action git-target git-ready reset-count git-output))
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
    const auto choices=run("selected-repository","header\nLAXIS-REPO:/a\nLAXIS-REPO:/b\n[exit 0]");
    if (choices.at(2)!=Value(false) || list(choices.at(0)).at(1)!=Value("git-repo-choice"s))
        throw Error("ambiguous roots did not request selection");
    const auto invalid=run("selected-repository","header\nLAXIS-REPO:/bad\n[exit 2]");
    if (invalid.at(2)!=Value(false) || repr(invalid.at(4)).find("No repository resolved.")==std::string::npos)
        throw Error("failed result activated a repository");
    const auto accepted=run("selected-repository","header\nLAXIS-REPO:/fixture α\n[exit 0]");
    if (accepted.at(1)!=Value("/fixture α"s) || accepted.at(2)!=Value(true) ||
        accepted.at(3)!=Value(std::int64_t{3}) || list(accepted.at(0)).at(0)!=Value("git-shell"s))
        throw Error("unique verified root was not activated");
    for (const auto* side:{"stock","native"}) {
        std::ifstream file(root/side/"ide/fixture-git-target.lxd");
        const std::string bytes(std::istreambuf_iterator<char>{file},{});
        if (!file || bytes!="/fixture α") throw Error("selected root was not persisted exactly");
    }
    const auto unchanged=run("selected-repository","header\nLAXIS-REPO:/fixture α\n[exit 0]");
    if (unchanged.at(3)!=Value(std::int64_t{3})) throw Error("unchanged root reset editor state");
    std::cout << "PASS: original Git repository results preserve ambiguity, failure, root changes and persisted bytes\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
