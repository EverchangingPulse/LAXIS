// Git diff UI produces inert records; no shell or Git command is run.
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
    (def git-diff-mode "staged")
    (def git-compare-kind "")
    (def git-file "")
    (def git-patch "")
    (defn git-compare-path (path) (set git-output (text+ "comparison: " path)))
    (def git-deferred nil)
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-shell-run","git-probe","git-scan",
                          "git-discover","git-command-trim-end","git-command-terminate","git-at-root",
                          "git-read","git-valid-file?","git-diff-flags","git-index-diff","git-working-diff",
                          "git-combined-diff","git-diff-command","git-file-diff"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "mode") (set git-diff-mode argument)
        (if (eq? event "compare") (set git-compare-kind argument) (git-file-diff argument)))
      (list build-action git-file git-output git-change-view))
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
    const auto invalid=run("path","../outside");
    if (invalid.at(0)!=Value(Nil{}) || invalid.at(2)!=Value("Use a repository-relative file path."s))
        throw Error("unsafe diff path was accepted");
    const auto staged=run("path","dir/α's.lxs");
    if (staged.at(1)!=Value("dir/α's.lxs"s) ||
        repr(list(staged.at(0)).at(2)).find(" --cached -- ")==std::string::npos)
        throw Error("staged diff request differs");
    (void)run("mode","unstaged");
    const auto unstaged=run("path","file with spaces");
    if (repr(list(unstaged.at(0)).at(2)).find("--no-index")==std::string::npos ||
        repr(list(unstaged.at(0)).at(2)).find(" --cached -- ")!=std::string::npos)
        throw Error("unstaged or untracked diff request differs");
    (void)run("mode","combined");
    if (repr(list(run("path","sample.lxs").at(0)).at(2)).find(" HEAD -- ")==std::string::npos)
        throw Error("combined diff omitted HEAD route");
    (void)run("compare","branches");
    if (run("path","example.lxs").at(2)!=Value("comparison: example.lxs"s))
        throw Error("compare mode did not delegate to original comparison entry");
    std::cout << "PASS: original Git diff requests preserve modes, path validation and compare dispatch\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
