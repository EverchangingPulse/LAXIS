// Verify submodule controls and confirmation records; no network, Git or shell execution.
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
    (def git-admin-kind "") (def git-admin-command "") (def git-admin-choices nil)
    (def git-admin-source "") (def git-admin-target "") (def git-admin-description "")
    (def git-output "") (def build-action nil)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-lines","git-result-lines","git-capped?","git-shell-ok?",
                          "git-admin-begin","git-admin-current?","git-admin-confirm","git-sequencer-idle-guard",
                          "git-valid-file?","git-valid-sha?","git-admin-url?","git-decode-quoted-path","git-decode-path",
                          "git-dependency-begin","git-dependency-current?","git-submodule-path?","git-submodule-entry",
                          "git-submodule-action","git-submodule-result","git-submodule-config-guard","git-submodule-network-prefix",
                          "git-admin-parent-guard","git-submodule-guard","git-submodule-idle-guard","git-submodule-backup-guard",
                          "git-submodule-clean-guard","git-submodule-command","git-submodule-selected","git-submodule-url",
                          "git-submodule-add-path"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "action") (git-submodule-action argument))
        ((eq? event "result") (git-submodule-result argument))
        ((eq? event "selected") (git-submodule-selected argument))
        ((eq? event "url") (git-submodule-url argument))
        ((eq? event "path") (git-submodule-add-path argument))
        ((eq? event "stale") (set git-admin-root "/different") (set git-admin-command "")))
      (list build-action git-admin-kind git-output git-admin-command))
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
    const auto entries="fixture\n160000 abcd 0\tdeps/library\n[exit 0]"s;
    for (const auto* action:{"update","sync","deinit"}) {
        (void)run("action",action);
        (void)run("result",entries);
        if (run("selected","deps/unknown").at(0)!=Value(Nil{}))
            throw Error("unlisted dependency offered confirmation");
        const auto selected=run("selected","deps/library");
        const auto inert=repr(selected.at(3));
        if (list(selected.at(0)).at(1)!=Value("git-admin-confirm"s) ||
            inert.find("Submodule path or index changed")==std::string::npos)
            throw Error("dependency action lacked snapshot check or confirmation");
        if (std::string_view(action)=="update" &&
            (inert.find("GIT_ALLOW_PROTOCOL=https")==std::string::npos ||
             inert.find("laxis/recovery-")==std::string::npos))
            throw Error("update lacked HTTPS restriction or recovery branch");
    }
    (void)run("action","add");
    if (run("url","https://user@example.invalid/repo").at(0)!=Value(Nil{}))
        throw Error("URL with credentials offered a destination prompt");
    if (list(run("url","https://example.invalid/repo").at(0)).at(2)!=Value("git-submodule-add-path"s))
        throw Error("valid HTTPS URL did not ask for repository-relative path");
    if (run("path","../escape").at(0)!=Value(Nil{})) throw Error("outside path offered confirmation");
    if (list(run("path","deps/new").at(0)).at(1)!=Value("git-admin-confirm"s))
        throw Error("add submodule did not stay behind confirmation");
    (void)run("stale");
    if (run("path","deps/new").at(0)!=Value(Nil{})) throw Error("stale operation offered confirmation");
    std::cout << "PASS: original Git submodule controls preserve policy guards and confirmation records\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
