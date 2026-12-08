// Verify original conflict resolver result/view with inert stage requests.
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
    (def git-admin-root "")
    (def git-admin-kind "")
    (def git-target "/fixture")
    (def build-action nil)
    (def fixture-start 0)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn git-admin-begin (kind) (set git-admin-kind kind) (set git-admin-root git-target))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    const auto read_ui=[&](const std::string& name){
        std::ifstream input(fs::path(argv[1])/(name+".lxs"));
        if (!input) throw Error("cannot read original UI definition "+name);
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto ui=read_ui("ui-original");
    const auto group_end=ui.find("(defn label ");
    if (group_end==std::string::npos) throw Error("missing original UI container macro group");
    source+=ui.substr(0,group_end)+read_ui("label")+read_ui("button");
    for (const auto* name:{"member?","git-shell-quote","git-valid-file?","git-valid-sha?","git-lines","git-result-lines",
                          "git-capped?","git-shell-ok?","git-decode-quoted-path","git-decode-path","git-change-entry",
                          "git-change-choices","git-entry-status","git-conflict-status?","git-partial-parse-hash",
                          "git-partial-snapshot-command","git-partial-hash-expression","git-admin-current?",
                          "git-conflict-reset","git-conflict-menu","git-conflict-choices","git-conflict-fingerprint",
                          "git-conflict-snapshot","git-conflict-stage-number","git-conflict-stage-line?",
                          "git-conflict-current?","git-conflict-load-stage","git-shell-body",
                          "git-conflict-result","git-conflict-console","git-conflict-side","git-conflict-view",
                          "git-conflict-snapshot-result","git-conflict-load-worktree"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "mode") (set git-conflict-view-mode argument)
        (if (eq? event "seed")
          (do (set git-conflict-path "file α") (set git-conflict-stages '("1" "2" "3")))
          (git-conflict-result event argument)))
      (list build-action git-conflict-active (git-conflict-view 1)))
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
    (void)run("seed","");
    for (const auto& [event,expected]:{
        std::pair{"conflict-base"s,"conflict-ours"s},std::pair{"conflict-ours"s,"conflict-theirs"s},
        std::pair{"conflict-theirs"s,"conflict-worktree"s}}) {
        const auto stage=run(event,"header\n"+event+" text α\n[exit 0]");
        if (list(stage.at(0)).at(1)!=Value(expected) || stage.at(1)!=Value(false))
            throw Error("conflict stage pipeline request differs");
    }
    const auto result=run("conflict-worktree","header\nworking text α\n[exit 0]");
    const auto sides=repr(result.at(2));
    if (result.at(1)!=Value(true) || sides.find("conflict-ours text α")==std::string::npos ||
        sides.find("conflict-theirs text α")==std::string::npos || sides.find("Resolve: file α")==std::string::npos)
        throw Error("conflict side-by-side view lost recovered stage text");
    if (repr(run("mode","base").at(2)).find("conflict-base text α")==std::string::npos ||
        repr(run("mode","result").at(2)).find("working text α")==std::string::npos)
        throw Error("conflict base/worktree view lost its stage");
    std::cout << "PASS: original Git conflict resolver preserves stage routing and view data\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
