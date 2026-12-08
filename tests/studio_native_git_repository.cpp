// Git selection constructs and parses records locally; no command is run.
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
    (def parsed nil)
    )LAXIS"s;
    for (const auto* name:{"member?","ps-unique","git-shell-quote","git-lines","git-result-lines",
                          "git-shell-run","git-probe","git-scan","git-discover","git-select-target","git-roots"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "select") (git-select-target argument)
        (if (eq? event "scan") (git-discover (eq? argument "full"))
          (set parsed (git-roots argument))))
      (list build-action git-pending git-conflict-active git-change-view parsed))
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
    for (const auto& target:{""s,"."s,"path with spaces"s,"/fixture/O'Neil"s}) {
        const auto selected=run("select",target);
        const auto action=list(selected.at(0));
        if (action.at(0)!=Value("git-shell"s) || action.at(1)!=Value("demo"s) ||
            selected.at(1)!=Value("selected-repository"s) ||
            selected.at(2)!=Value(false) || selected.at(3)!=Value(true))
            throw Error("repository selection request or UI state differs");
    }
    if (run("scan","full").at(1)!=Value("repositories"s) ||
        run("scan","limited").at(1)!=Value("auto-repository"s))
        throw Error("scan scope request differs");
    const auto roots=run("parse","header\nLAXIS-REPO:/α\nLAXIS-REPO:/α\nLAXIS-REPO:relative\nLAXIS-REPO:/beta\n[exit 0]");
    if (roots.at(4)!=Value(List{"/α"s,"/beta"s}))
        throw Error("repository list did not retain only distinct absolute roots");
    std::cout << "PASS: original Git repository selection and scope actions match local parser results\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
