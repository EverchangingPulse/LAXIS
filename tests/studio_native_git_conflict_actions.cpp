// Conflict actions verify confirmation records; no changes, commands or approvals.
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
    (def git-conflict-active false)
    (def git-conflict-path "")
    (def git-conflict-hash "")
    (def git-conflict-base "")
    (def git-conflict-ours "")
    (def git-conflict-theirs "")
    (def git-conflict-worktree "")
    (def git-conflict-view-mode "sides")
    (def git-conflict-stages nil)
    (def git-output "")
    (def git-ready true)
    (def git-admin-root "/fixture")
    (def git-admin-command "")
    (def git-admin-description "")
    (def git-admin-kind "")
    (def git-target "/fixture")
    (def build-action nil)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn git-admin-begin (kind) (set git-admin-kind kind) (set git-admin-root git-target))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-valid-file?","git-partial-snapshot-command",
                          "git-partial-hash-expression","git-admin-current?","git-admin-confirm","git-conflict-reset",
                          "git-conflict-fingerprint","git-conflict-snapshot","git-conflict-current?",
                          "git-conflict-guard","git-conflict-resolve","git-conflict-manual","git-conflict-event"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "seed")
        (do (set git-conflict-path "file α") (set git-conflict-hash "abcdef1234")
          (set git-conflict-stages '("1" "2" "3")) (set git-conflict-worktree "original text"))
        (git-conflict-event event argument))
      (list build-action git-admin-command git-output git-conflict-view-mode git-conflict-path))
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
    if (run("git-conflict-resolve","ours").at(0)!=Value(Nil{}))
        throw Error("expired conflict offered confirmation");
    (void)run("seed","");
    const auto prompt=run("git-conflict-edit","");
    if (list(prompt.at(0)).at(0)!=Value("prompt-multiline"s) ||
        list(prompt.at(0)).at(4)!=Value("original text"s))
        throw Error("edit did not keep original result text");
    const auto ours=run("git-conflict-resolve","ours");
    if (list(ours.at(0)).at(1)!=Value("git-admin-confirm"s) ||
        repr(ours.at(1)).find("Conflict changed since inspection.")==std::string::npos)
        throw Error("accept ours did not require a checked confirmation");
    const auto manual=run("git-conflict-edit-value","Edited α");
    if (list(manual.at(0)).at(1)!=Value("git-admin-confirm"s) ||
        repr(manual.at(1)).find("Edited α")==std::string::npos)
        throw Error("manual edit did not remain behind confirmation");
    if (run("git-conflict-edit-value","bad\rline").at(0)!=Value(Nil{}))
        throw Error("unsupported edit offered a mutation confirmation");
    if (run("git-conflict-view-mode","base").at(3)!=Value("base"s) ||
        run("git-conflict-close","").at(4)!=Value(""s))
        throw Error("resolver navigation reset differs");
    std::cout << "PASS: original Git conflict resolution preserves confirmation and stale/edit safeguards\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
