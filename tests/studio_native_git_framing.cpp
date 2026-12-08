// Git framing creates inert action records only; no command is run.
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
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-shell-run","git-probe","git-scan",
                          "git-discover","git-command-trim-end","git-command-terminate","git-at-root",
                          "git-status-command","git-read","git-write"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "ready") (set git-ready true)
        (if (eq? event "read") (git-read "history" argument) (git-write argument)))
      (list build-action git-pending git-deferred git-output (git-command-terminate argument)))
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
    auto result=run("write","local fixture");
    if (result.at(0)!=Value(Nil{}) || result.at(3)!=Value("Select and verify a repository before modifying it."s))
        throw Error("unverified repository did not gate write");
    result=run("read","local fixture");
    if (result.at(1)!=Value("auto-repository"s) ||
        result.at(2)!=Value(List{"history"s,"local fixture"s}))
        throw Error("unverified repository did not defer read");
    (void)run("ready","");
    const auto read=run("read","local fixture;  \t\n");
    if (read.at(1)!=Value("history"s) || read.at(4)!=Value("local fixture;"s))
        throw Error("verified read or terminator differs");
    const auto write=run("write","local fixture");
    const auto data=list(write.at(0));
    if (write.at(1)!=Value("display"s) || data.at(0)!=Value("git-shell"s) ||
        repr(data.at(2)).find("Repository root changed.")==std::string::npos ||
        repr(data.at(2)).find("local fixture && git -c color.ui=false status")==std::string::npos)
        throw Error("write action lost root check or status refresh");
    std::cout << "PASS: original Git framing preserves guards, deferred reads and action data\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
