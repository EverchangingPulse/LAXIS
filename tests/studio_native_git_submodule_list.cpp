// Verify submodule parsing and list UI; no network, Git or shell execution.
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
    (def git-ready true) (def git-target "/fixture") (def git-admin-root "/fixture")
    (def git-admin-kind "") (def git-admin-command "")
    (def git-admin-source "") (def git-admin-target "") (def git-admin-description "") (def git-admin-choices nil)
    (def git-output "") (def build-action nil)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-lines","git-result-lines","git-capped?","git-shell-ok?",
                          "git-admin-begin","git-admin-current?","git-valid-file?","git-valid-sha?",
                          "git-decode-quoted-path","git-decode-path","git-dependency-begin","git-dependency-current?",
                          "git-submodule-menu","git-submodule-path?","git-submodule-entry","git-submodule-action",
                          "git-submodule-result"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "menu") (git-submodule-menu))
        ((eq? event "action") (git-submodule-action argument))
        ((eq? event "result") (git-submodule-result argument))
        ((eq? event "stale") (set git-admin-root "/different")))
      (list build-action git-admin-kind git-output git-admin-choices))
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
        if (old!=now) throw Error("native admin UI differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (list(run("menu").at(0)).at(1)!=Value("git-submodule-action"s))
        throw Error("submodule menu did not preserve event key");
    if (list(run("action","add").at(0)).at(2)!=Value("git-submodule-url"s))
        throw Error("add submodule didn't request an HTTPS URL");
    if (list(run("action","sync").at(0)).at(1)!=Value("submodule-list"s))
        throw Error("sync didn't request discovered entries");
    const auto entries="fixture\n160000 abcd 0\tdeps/library\n"s
        +"160000 ef01 1\tdeps/unmerged\n100644 abcd 0\tordinary.lxs\n"
        +"160000 ef01 0\t../escape\n160000 abcd 0\t.git/internal\n160000 xyza 0\tdeps/bad-hash\n[exit 0]";
    const auto result=run("result",entries);
    const auto rows=list(result.at(3));
    if (list(result.at(0)).at(1)!=Value("git-submodule-selected"s) || rows.size()!=1 ||
        list(rows.at(0)).at(0)!=Value("deps/library"s) || list(rows.at(0)).at(1)!=Value("abcd"s))
        throw Error("submodule picker included invalid index entries");
    if (run("result","fixture\n160000 abcd 0\tdeps/library\n[exit 1]").at(0)!=Value(Nil{}))
        throw Error("failed index read offered choices");
    (void)run("stale");
    if (run("result",entries).at(0)!=Value(Nil{})) throw Error("stale index result offered choices");
    std::cout << "PASS: original Git submodule list preserves parsed entries and guarded UI\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
